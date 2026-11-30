// hmm.cpp - 0.0.6 (owner: Claude). HoyoModManagerGo parity (SilvVF/HoyoModManagerGo, MIT): space saver, exclusions, playlists,
// alternative textures, community hash table, remote-control HTTP server + phone web app. Companion apps / elevated shortcut / launch
// guard from GameBanana tools 15208 (GIMI Launcher+, KawaiiBiscuit), 16627 (QuickModStarter, reynal.ivan) and 19615 (Run 3dmigoto and
// Genshin in one click, usio0) - used with the authors' permission (confirmed by the project owner 29/11/2026).
// See docs/SPEC_0.0.6.md. Win32 + Winsock only, Windows 7 SP1+.
#include <winsock2.h>
#include <ws2tcpip.h>
#include "core.h"
#include <memory>   // 0.0.8 (Claude): std::make_shared — MSVC pulled it in transitively, MinGW does not
#include "ui.h"
#include "json.h"
#include <shlobj.h>
#include <shellapi.h>
#include <tlhelp32.h>
#include <wincrypt.h>
#include <algorithm>
#include <atomic>
#include <mutex>
#include <set>
#include <thread>
#include "../third_party/miniz/miniz.h"

#ifdef _MSC_VER
#pragma comment(lib, "ws2_32.lib")
#endif

namespace yomi {

// ---------------------------------------------------------------- small helpers
static std::wstring Lower(std::wstring s) { for (auto& c : s) c = (wchar_t)towlower(c); return s; }

static void ListFilesRec(const std::wstring& root, const std::wstring& rel, std::vector<std::wstring>& files,
                         std::vector<std::wstring>* dirs = nullptr) {
    WIN32_FIND_DATAW fd;
    std::wstring base = rel.empty() ? root : JoinPath(root, rel);
    HANDLE h = FindFirstFileW(JoinPath(base, L"*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        std::wstring n = fd.cFileName;
        if (n == L"." || n == L"..") continue;
        std::wstring r = rel.empty() ? n : rel + L"\\" + n;
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) continue;   // never follow junctions
            if (dirs) dirs->push_back(r);
            ListFilesRec(root, r, files, dirs);
        } else files.push_back(r);
    } while (FindNextFileW(h, &fd));
    FindClose(h);
}

static std::string JsonEsc(const std::wstring& w) {
    std::string s = WToUtf8(w), o;
    for (unsigned char c : s) {
        switch (c) {
        case '"': o += "\\\""; break;
        case '\\': o += "\\\\"; break;
        case '\n': o += "\\n"; break;
        case '\r': o += "\\r"; break;
        case '\t': o += "\\t"; break;
        default:
            if (c < 0x20) { char b[8]; snprintf(b, sizeof b, "\\u%04x", c); o += b; }
            else o += (char)c;
        }
    }
    return o;
}

static bool SafeName(const std::wstring& n) {
    if (n.empty() || n.size() > 120 || n == L"." || n == L"..") return false;
    for (wchar_t c : n) if (c < 32 || wcschr(L"\\/:*?\"<>|", c)) return false;
    return true;
}

static std::wstring StripDisabled(const std::wstring& folder) {
    // 0.0.6 QA fix (Claude, Windows selftest): same rule as mods.cpp StripDisabledPrefixRaw - "DISABLED" + ONE ' ' or '_'.
    // The first version skipped every ' ', '_', '-' and so turned "DISABLED __name" into "name" (mods starting with '_' broke).
    if (!IStartsWith(folder, L"DISABLED")) return folder;
    std::wstring rest = folder.substr(8);
    if (!rest.empty() && (rest[0] == L' ' || rest[0] == L'_')) rest.erase(0, 1);
    return rest.empty() ? folder : rest;
}

// ---------------------------------------------------------------- (a) zip writer + space saver
static size_t ReadCb(void* opaque, mz_uint64 ofs, void* buf, size_t n) {
    HANDLE h = (HANDLE)opaque;
    LARGE_INTEGER li; li.QuadPart = (LONGLONG)ofs;
    if (!SetFilePointerEx(h, li, nullptr, FILE_BEGIN)) return 0;
    size_t total = 0;
    while (total < n) {
        DWORD rd = 0, chunk = (DWORD)std::min<size_t>(n - total, 1 << 20);
        if (!ReadFile(h, (char*)buf + total, chunk, &rd, nullptr) || rd == 0) break;
        total += rd;
    }
    return total;
}
static size_t WriteCb(void* opaque, mz_uint64 ofs, const void* buf, size_t n) {
    HANDLE h = (HANDLE)opaque;
    LARGE_INTEGER li; li.QuadPart = (LONGLONG)ofs;
    if (!SetFilePointerEx(h, li, nullptr, FILE_BEGIN)) return 0;
    DWORD wr = 0;
    return WriteFile(h, buf, (DWORD)n, &wr, nullptr) ? wr : 0;
}

bool ZipFolder(const std::wstring& srcDir, const std::wstring& zipPath, std::wstring& err, std::function<void(int)> pct) {
    err.clear();
    if (!IsDir(srcDir)) { err = TT("hmm.zip_nosrc", L"Không tìm thấy thư mục cần nén.", L"Folder to compress not found."); return false; }
    std::vector<std::wstring> files, dirs;
    ListFilesRec(srcDir, L"", files, &dirs);
    EnsureDir(ParentOf(zipPath));
    std::wstring part = zipPath + L".part";
    HANDLE out = CreateFileW(part.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (out == INVALID_HANDLE_VALUE) { err = std::wstring(TT("archive.cannot_create", L"Không tạo được tệp (thiếu quyền ghi?): ", L"Cannot create file (no write permission?): ")) + zipPath; LOGE(L"ZipFolder: %ls", err.c_str()); return false; }
    mz_zip_archive zip; memset(&zip, 0, sizeof(zip));
    zip.m_pWrite = WriteCb; zip.m_pIO_opaque = out;
    bool ok = mz_zip_writer_init_v2(&zip, 0, MZ_ZIP_FLAG_WRITE_ZIP64) != 0;
    if (!ok) err = TT("hmm.zip_fail", L"Không tạo được tệp nén.", L"Cannot create the archive.");
    for (auto& d : dirs) {           // keep empty folders
        if (!ok) break;
        std::string n = WToUtf8(d); for (auto& c : n) if (c == '\\') c = '/';
        n += '/';
        ok = mz_zip_writer_add_mem(&zip, n.c_str(), nullptr, 0, 0) != 0;
    }
    for (size_t i = 0; i < files.size() && ok; ++i) {
        std::wstring full = JoinPath(srcDir, files[i]);
        HANDLE in = CreateFileW(full.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
        if (in == INVALID_HANDLE_VALUE) { ok = false; err = std::wstring(TT("archive.cannot_open", L"Không mở được tệp: ", L"Cannot open file: ")) + full; break; }
        LARGE_INTEGER sz; GetFileSizeEx(in, &sz);
        std::string n = WToUtf8(files[i]); for (auto& c : n) if (c == '\\') c = '/';
        // Textures (.dds/.png/.jpg) and buffers compress poorly or slowly -> level 1; ini/text -> 6.
        std::wstring ext = Lower(files[i].substr(files[i].find_last_of(L'.') == std::wstring::npos ? files[i].size() : files[i].find_last_of(L'.')));
        mz_uint level = (ext == L".ini" || ext == L".txt" || ext == L".json" || ext == L".hlsl" || ext == L".md") ? 6 : 1;
        ok = mz_zip_writer_add_read_buf_callback(&zip, n.c_str(), ReadCb, in, (mz_uint64)sz.QuadPart, nullptr, nullptr, 0, level,
                                                 nullptr, 0, nullptr, 0) != 0;
        CloseHandle(in);
        if (!ok) err = std::wstring(TT("archive.write_failed", L"Ghi tệp thất bại (ổ đĩa đầy?): ", L"Write failed (disk full?): ")) + files[i];
        if (pct && !files.empty()) pct((int)((i + 1) * 100 / files.size()));
    }
    if (ok) ok = mz_zip_writer_finalize_archive(&zip) != 0;
    mz_zip_writer_end(&zip);
    CloseHandle(out);
    if (!ok) {
        DeleteFileW(part.c_str());
        if (err.empty()) err = TT("hmm.zip_fail", L"Không tạo được tệp nén.", L"Cannot create the archive.");
        LOGE(L"ZipFolder %ls: %ls", srcDir.c_str(), err.c_str());
        return false;
    }
    DeleteFileW(zipPath.c_str());
    if (!MoveFileW(part.c_str(), zipPath.c_str())) { DeleteFileW(part.c_str()); err = TT("hmm.zip_fail", L"Không tạo được tệp nén.", L"Cannot create the archive."); return false; }
    LOGI(L"ZipFolder: %ls -> %ls (%u files)", srcDir.c_str(), zipPath.c_str(), (unsigned)files.size());
    return true;
}

std::wstring ModArchiveDir(const GameDef& g) { return JoinPath(JoinPath(StorageDir(), L"ModArchive"), g.id); }

std::vector<std::wstring> ListPackedMods(const GameDef& g) {
    std::vector<std::wstring> out;
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW(JoinPath(ModArchiveDir(g), L"*.zip").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return out;
    do {
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
        std::wstring n = fd.cFileName;
        out.push_back(n.substr(0, n.size() - 4));
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    std::sort(out.begin(), out.end(), [](const std::wstring& a, const std::wstring& b) { return Lower(a) < Lower(b); });
    return out;
}

bool PackMod(const GameDef& g, const std::wstring& modFolder, std::wstring& err) {
    err.clear();
    std::wstring folder = FileNameOf(modFolder);
    std::wstring dir = JoinPath(ModsDir(g), folder);
    if (!SafeName(folder) || !IsDir(dir)) { err = TT("err.not_found", L"Không tìm thấy.", L"Not found."); return false; }
    if (!IStartsWith(folder, L"DISABLED")) { err = TT("hmm.pack_enabled", L"Chỉ nén được mod đang tắt.", L"Only disabled mods can be packed."); return false; }
    if (IsModExcluded(g, folder)) { err = TT("hmm.excluded", L"Mod này nằm trong danh sách loại trừ.", L"This mod is excluded."); return false; }
    std::wstring zip = JoinPath(ModArchiveDir(g), folder + L".zip");
    if (PathExists(zip)) { err = TT("hmm.pack_exists", L"Đã có bản nén cùng tên trong kho nén.", L"A packed copy with this name already exists."); return false; }
    if (!ZipFolder(dir, zip, err)) return false;
    // verify: the zip opens and lists the same number of files before the folder goes away
    std::wstring tmp = JoinPath(TempDir(), L"_yomi_packcheck");
    DeleteDirRecursive(tmp);
    std::wstring e2;
    if (!ExtractZip(zip, tmp, e2)) { DeleteFileW(zip.c_str()); err = e2; DeleteDirRecursive(tmp); return false; }
    std::vector<std::wstring> a, b; ListFilesRec(dir, L"", a); ListFilesRec(tmp, L"", b);
    DeleteDirRecursive(tmp);
    if (a.size() != b.size()) { DeleteFileW(zip.c_str()); err = TT("hmm.zip_fail", L"Không tạo được tệp nén.", L"Cannot create the archive."); return false; }
    if (!MoveToRecycleBin(dir) && !DeleteDirRecursive(dir)) {
        DeleteFileW(zip.c_str());
        err = TT("hmm.pack_inuse", L"Không xoá được thư mục mod (game đang dùng?).", L"Cannot remove the mod folder (in use by the game?).");
        return false;
    }
    LOGI(L"PackMod %ls: %ls", g.id, folder.c_str());
    return true;
}

bool UnpackMod(const GameDef& g, const std::wstring& folderName, std::wstring& err) {
    err.clear();
    if (!SafeName(folderName)) { err = TT("err.invalid_name", L"Tên không hợp lệ.", L"Invalid name."); return false; }
    std::wstring zip = JoinPath(ModArchiveDir(g), folderName + L".zip");
    std::wstring dir = JoinPath(ModsDir(g), folderName);
    if (!PathExists(zip)) { err = TT("err.not_found", L"Không tìm thấy.", L"Not found."); return false; }
    if (PathExists(dir)) { err = TT("hmm.unpack_exists", L"Thư mục mod cùng tên đã tồn tại.", L"A mod folder with this name already exists."); return false; }
    if (!ExtractZip(zip, dir, err)) { DeleteDirRecursive(dir); return false; }
    DeleteFileW(zip.c_str());
    LOGI(L"UnpackMod %ls: %ls", g.id, folderName.c_str());
    return true;
}

// ---------------------------------------------------------------- (b) exclusions
bool IsModExcluded(const GameDef& g, const std::wstring& folderName) {
    const GameState& st = StateOf(g);
    std::wstring key = Lower(StripDisabled(folderName));
    for (auto& e : st.excluded) if (Lower(StripDisabled(e)) == key) return true;
    return false;
}
void SetModExcluded(const GameDef& g, const std::wstring& folderName, bool excluded) {
    GameState& st = StateOf(g);
    std::wstring key = Lower(StripDisabled(folderName));
    st.excluded.erase(std::remove_if(st.excluded.begin(), st.excluded.end(),
                                     [&](const std::wstring& e) { return Lower(StripDisabled(e)) == key; }), st.excluded.end());
    if (excluded) st.excluded.push_back(StripDisabled(folderName));
}

// ---------------------------------------------------------------- (c) playlists
static std::wstring PlaylistPath(const GameDef& g, const std::wstring& name) {
    return JoinPath(PresetsDir(g), name + L".yomiplaylist.json");
}
static std::wstring GbUrlOf(const std::wstring& modDir) {
    std::string raw;
    if (!ReadFileBytes(JoinPath(modDir, L".yomi_source.json"), raw)) return L"";
    JVal v; JParser p{raw.data(), raw.data() + raw.size()};
    if (!p.parse(v) || v.type != JVal::Obj) return L"";
    const JVal* id = v.get("id");
    if (!id || id->type != JVal::Num || id->num <= 0) return L"";
    return L"https://gamebanana.com/mods/" + std::to_wstring((unsigned long long)id->num);
}

std::vector<std::wstring> ListPlaylists(const GameDef& g) {
    std::vector<std::wstring> out;
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW(JoinPath(PresetsDir(g), L"*.yomiplaylist.json").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return out;
    const size_t suf = wcslen(L".yomiplaylist.json");
    do {
        std::wstring n = fd.cFileName;
        if (n.size() > suf) out.push_back(n.substr(0, n.size() - suf));
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    std::sort(out.begin(), out.end(), [](const std::wstring& a, const std::wstring& b) { return Lower(a) < Lower(b); });
    return out;
}

static std::string PlaylistJson(const Playlist& p) {
    std::string j = "{\n  \"schema\": 1,\n  \"app\": \"Yomi-Game Mod Launcher\",\n  \"name\": \"" + JsonEsc(p.name) + "\",\n  \"game\": \"" +
                    JsonEsc(p.game) + "\",\n  \"mods\": [";
    for (size_t i = 0; i < p.mods.size(); ++i) {
        j += i ? ",\n    " : "\n    ";
        j += "{\"folder\": \"" + JsonEsc(p.mods[i].folder) + "\"";
        if (!p.mods[i].gbUrl.empty()) j += ", \"gb\": \"" + JsonEsc(p.mods[i].gbUrl) + "\"";
        j += "}";
    }
    j += p.mods.empty() ? "]\n}\n" : "\n  ]\n}\n";
    return j;
}
static bool ParsePlaylist(const std::string& raw, Playlist& p, std::wstring& err) {
    JVal v; JParser ps{raw.data(), raw.data() + raw.size()};
    if (!ps.parse(v) || v.type != JVal::Obj || !v.get("mods") || v.get("mods")->type != JVal::Arr) {
        err = TT("hmm.playlist_bad", L"Tệp playlist không hợp lệ.", L"Invalid playlist file."); return false;
    }
    p.name = v.wstr("name"); p.game = v.wstr("game"); p.mods.clear();
    for (auto& m : v.get("mods")->arr) {
        if (m.type != JVal::Obj) continue;
        PlaylistEntry e; e.folder = StripDisabled(m.wstr("folder")); e.gbUrl = m.wstr("gb");
        if (SafeName(e.folder)) p.mods.push_back(e);
    }
    return true;
}

bool SavePlaylist(const GameDef& g, const std::wstring& name, std::wstring& err) {
    err.clear();
    if (!SafeName(name)) { err = TT("err.invalid_name", L"Tên không hợp lệ.", L"Invalid name."); return false; }
    Playlist p; p.name = name; p.game = g.id;
    for (auto& m : ScanMods(g)) {
        if (!m.enabled || m.packed || !m.category.empty()) continue;
        PlaylistEntry e; e.folder = m.displayName; e.gbUrl = GbUrlOf(m.path);
        p.mods.push_back(e);
    }
    EnsureDir(PresetsDir(g));
    if (!WriteFileBytes(PlaylistPath(g, name), PlaylistJson(p))) { err = TT("err.write", L"Không ghi được tệp.", L"Cannot write the file."); return false; }
    LOGI(L"SavePlaylist %ls/%ls: %u mods", g.id, name.c_str(), (unsigned)p.mods.size());
    return true;
}

bool LoadPlaylist(const GameDef& g, const std::wstring& name, std::vector<std::wstring>& missing, std::wstring& err) {
    err.clear(); missing.clear();
    std::string raw;
    if (!SafeName(name) || !ReadFileBytes(PlaylistPath(g, name), raw)) { err = TT("err.not_found", L"Không tìm thấy.", L"Not found."); return false; }
    Playlist p;
    if (!ParsePlaylist(raw, p, err)) return false;
    std::set<std::wstring> want;
    for (auto& e : p.mods) want.insert(Lower(e.folder));
    // packed mods that the playlist needs are unpacked first
    for (auto& pk : ListPackedMods(g))
        if (want.count(Lower(StripDisabled(pk)))) { std::wstring e2; if (!UnpackMod(g, pk, e2)) LOGW(L"LoadPlaylist unpack %ls: %ls", pk.c_str(), e2.c_str()); }
    std::vector<ModInfo> mods = ScanMods(g);
    std::set<std::wstring> found;
    int fails = 0;
    for (auto& m : mods) {
        if (m.packed || !m.category.empty()) continue;
        bool on = want.count(Lower(m.displayName)) != 0;
        if (on) found.insert(Lower(m.displayName));          // an excluded mod is present -> not "missing" (QA 0.0.6 fix)
        if (IsModExcluded(g, m.folderName)) continue;        // ...but its state is never changed by a playlist
        if (on != m.enabled) {
            std::wstring e2;
            if (!SetModEnabled(g, m, on, e2)) { ++fails; if (err.empty()) err = e2; }
        }
    }
    for (auto& e : p.mods)
        if (!found.count(Lower(e.folder))) missing.push_back(e.gbUrl.empty() ? e.folder : e.folder + L"  —  " + e.gbUrl);
    LOGI(L"LoadPlaylist %ls/%ls: %u wanted, %u missing, %d failed", g.id, name.c_str(), (unsigned)want.size(), (unsigned)missing.size(), fails);
    if (fails) { if (err.empty()) err = TT("err.mod_toggle", L"Một số mod không đổi được trạng thái.", L"Some mods could not be switched."); return false; }
    return true;
}

bool DeletePlaylist(const GameDef& g, const std::wstring& name, std::wstring& err) {
    err.clear();
    std::wstring f = PlaylistPath(g, name);
    if (!SafeName(name) || !PathExists(f)) { err = TT("err.not_found", L"Không tìm thấy.", L"Not found."); return false; }
    if (!DeleteFileW(f.c_str())) { err = TT("err.write", L"Không ghi được tệp.", L"Cannot write the file."); return false; }
    return true;
}
bool ExportPlaylist(const GameDef& g, const std::wstring& name, const std::wstring& destFile, std::wstring& err) {
    err.clear();
    if (!SafeName(name) || !CopyFileReplace(PlaylistPath(g, name), destFile)) { err = TT("err.write", L"Không ghi được tệp.", L"Cannot write the file."); return false; }
    return true;
}
bool ImportPlaylist(const GameDef& g, const std::wstring& file, std::wstring& outName, std::wstring& err) {
    err.clear(); outName.clear();
    std::string raw;
    if (!ReadFileBytes(file, raw) || raw.size() > (4u << 20)) { err = TT("err.not_found", L"Không tìm thấy.", L"Not found."); return false; }
    Playlist p;
    if (!ParsePlaylist(raw, p, err)) return false;
    if (!p.game.empty() && !IEquals(p.game, g.id)) {
        err = TT("hmm.playlist_game", L"Playlist này dành cho game khác: ", L"This playlist belongs to another game: ") + p.game;
        return false;
    }
    std::wstring base = SafeName(p.name) ? p.name : FileNameOf(file);
    if (base.size() > 18 && IEquals(base.substr(base.size() - 18), L".yomiplaylist.json")) base.resize(base.size() - 18);
    for (auto& c : base) if (wcschr(L"\\/:*?\"<>|", c)) c = L'-';
    if (!SafeName(base)) base = L"Playlist";
    std::wstring name = base;
    for (int i = 2; PathExists(PlaylistPath(g, name)); ++i) name = base + L" (" + std::to_wstring(i) + L")";
    p.name = name; p.game = g.id;
    EnsureDir(PresetsDir(g));
    if (!WriteFileBytes(PlaylistPath(g, name), PlaylistJson(p))) { err = TT("err.write", L"Không ghi được tệp.", L"Cannot write the file."); return false; }
    outName = name;
    return true;
}

// ---------------------------------------------------------------- (d) alternative textures
static bool IsAltDirName(const std::wstring& n) {
    std::wstring l = Lower(n);
    return IStartsWith(l, L"alt") || IStartsWith(l, L"texture") || IStartsWith(l, L"variant");
}
static std::wstring TexBackupDir(const ModInfo& m) { return JoinPath(m.path, L"_yomi_tex_backup"); }
static std::wstring ActiveTexFile(const ModInfo& m) { return JoinPath(TexBackupDir(m), L"active.txt"); }

// .dds files of the mod itself (not inside alt packs / backup), relative path keyed by lower-case file name
static std::map<std::wstring, std::vector<std::wstring>> ModDdsByName(const ModInfo& m) {
    std::map<std::wstring, std::vector<std::wstring>> out;
    std::vector<std::wstring> files; ListFilesRec(m.path, L"", files);
    for (auto& f : files) {
        std::wstring first = f.substr(0, f.find(L'\\'));
        if (f.find(L'\\') != std::wstring::npos && (IsAltDirName(first) || IEquals(first, L"_yomi_tex_backup") || IEquals(first, L"_yomi_fix_backup"))) continue;
        if (Lower(f).size() > 4 && Lower(f).compare(f.size() - 4, 4, L".dds") == 0) out[Lower(FileNameOf(f))].push_back(f);
    }
    return out;
}

std::vector<AltTexturePack> ListAltTextures(const ModInfo& m) {
    std::vector<AltTexturePack> out;
    if (m.packed || !IsDir(m.path)) return out;
    std::wstring active; ReadTextFile(ActiveTexFile(m), active);
    while (!active.empty() && (active.back() == L'\n' || active.back() == L'\r' || active.back() == L' ')) active.pop_back();
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW(JoinPath(m.path, L"*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return out;
    do {
        if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) continue;
        std::wstring n = fd.cFileName;
        if (n == L"." || n == L".." || !IsAltDirName(n)) continue;
        std::vector<std::wstring> files; ListFilesRec(JoinPath(m.path, n), L"", files);
        int dds = 0;
        for (auto& f : files) if (Lower(f).size() > 4 && Lower(f).compare(f.size() - 4, 4, L".dds") == 0) ++dds;
        if (!dds) continue;
        AltTexturePack p; p.name = n; p.path = JoinPath(m.path, n); p.files = dds; p.active = IEquals(n, active);
        out.push_back(p);
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    std::sort(out.begin(), out.end(), [](const AltTexturePack& a, const AltTexturePack& b) { return Lower(a.name) < Lower(b.name); });
    return out;
}

bool ApplyAltTexture(const ModInfo& m, const std::wstring& packName, std::wstring& err) {
    err.clear();
    if (m.packed || !IsDir(m.path)) { err = TT("err.not_found", L"Không tìm thấy.", L"Not found."); return false; }
    std::wstring bdir = TexBackupDir(m);
    auto own = ModDdsByName(m);
    // 1) restore originals (always first, so switching packs never stacks)
    std::vector<std::wstring> backed; ListFilesRec(bdir, L"", backed);
    for (auto& b : backed) {
        if (IEquals(b, L"active.txt")) continue;
        if (!CopyFileReplace(JoinPath(bdir, b), JoinPath(m.path, b))) { err = TT("err.write", L"Không ghi được tệp.", L"Cannot write the file."); return false; }
    }
    if (packName.empty()) {
        DeleteDirRecursive(bdir);
        LOGI(L"AltTexture %ls: originals restored", m.displayName.c_str());
        return true;
    }
    std::wstring pdir = JoinPath(m.path, packName);
    if (!SafeName(packName) || !IsAltDirName(packName) || !IsDir(pdir)) { err = TT("err.not_found", L"Không tìm thấy.", L"Not found."); return false; }
    std::vector<std::wstring> files; ListFilesRec(pdir, L"", files);
    int applied = 0;
    for (auto& f : files) {
        if (Lower(f).size() <= 4 || Lower(f).compare(f.size() - 4, 4, L".dds") != 0) continue;
        auto it = own.find(Lower(FileNameOf(f)));
        if (it == own.end()) continue;
        for (auto& target : it->second) {
            std::wstring bk = JoinPath(bdir, target);
            if (!PathExists(bk)) { EnsureDir(ParentOf(bk)); if (!CopyFileReplace(JoinPath(m.path, target), bk)) { err = TT("err.write", L"Không ghi được tệp.", L"Cannot write the file."); return false; } }
            if (!CopyFileReplace(JoinPath(pdir, f), JoinPath(m.path, target))) { err = TT("err.write", L"Không ghi được tệp.", L"Cannot write the file."); return false; }
            ++applied;
        }
    }
    if (!applied) {
        DeleteDirRecursive(bdir);
        err = TT("hmm.tex_nomatch", L"Gói texture không có tệp .dds nào trùng tên với texture của mod.", L"The texture pack has no .dds file matching the mod's textures.");
        return false;
    }
    EnsureDir(bdir);
    WriteFileBytes(ActiveTexFile(m), WToUtf8(packName));
    LOGI(L"AltTexture %ls: %ls (%d files)", m.displayName.c_str(), packName.c_str(), applied);
    return true;
}

// ---------------------------------------------------------------- (e) community hash table
bool FetchCommunityHashFixes(const GameDef& g, std::vector<HashFix>& out, std::wstring& err) {
    err.clear(); out.clear();
    std::wstring dir = JoinPath(DataDir(), L"HashFix");
    std::wstring file = JoinPath(dir, std::wstring(g.id) + L".csv");
    WIN32_FILE_ATTRIBUTE_DATA fa;
    bool fresh = false;
    if (GetFileAttributesExW(file.c_str(), GetFileExInfoStandard, &fa)) {
        FILETIME now; GetSystemTimeAsFileTime(&now);
        ULONGLONG a = ((ULONGLONG)fa.ftLastWriteTime.dwHighDateTime << 32) | fa.ftLastWriteTime.dwLowDateTime;
        ULONGLONG b = ((ULONGLONG)now.dwHighDateTime << 32) | now.dwLowDateTime;
        fresh = b > a && (b - a) < 24ULL * 3600 * 10000000ULL;
    }
    if (!fresh) {
        std::string body; std::wstring e2;
        std::wstring url = std::wstring(YOMI_HASHFIX_BASE) + g.id + L".csv";
        if (HttpGetString(url, body, e2) && !body.empty() && body.size() < (8u << 20) && body.find("<html") == std::string::npos) {
            EnsureDir(dir);
            WriteFileBytes(file, body);
        } else if (!PathExists(file)) {
            err = e2.empty() ? TT("hmm.hash_none", L"Chưa có bảng hash cộng đồng cho game này.", L"No community hash table for this game yet.") : e2;
            LOGW(L"Community hash table %ls: %ls", g.id, err.c_str());
            return false;
        }
    }
    return LoadHashFixFile(file, out, err);
}

// ---------------------------------------------------------------- process helpers
static std::vector<DWORD> PidsOf(const std::wstring& exeName) {
    std::vector<DWORD> out;
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return out;
    PROCESSENTRY32W pe; pe.dwSize = sizeof(pe);
    if (Process32FirstW(snap, &pe)) do {
        if (IEquals(pe.szExeFile, exeName)) out.push_back(pe.th32ProcessID);
    } while (Process32NextW(snap, &pe));
    CloseHandle(snap);
    return out;
}
static BOOL CALLBACK CloseWndCb(HWND h, LPARAM lp) {
    DWORD pid = 0; GetWindowThreadProcessId(h, &pid);
    if (pid == (DWORD)lp && IsWindowVisible(h) && !GetWindow(h, GW_OWNER)) PostMessageW(h, WM_CLOSE, 0, 0);
    return TRUE;
}
static bool WaitPidsGone(const std::vector<DWORD>& pids, DWORD ms) {
    DWORD t0 = GetTickCount();
    for (;;) {
        bool any = false;
        for (DWORD pid : pids) {
            HANDLE p = OpenProcess(SYNCHRONIZE, FALSE, pid);
            if (p) { if (WaitForSingleObject(p, 0) == WAIT_TIMEOUT) any = true; CloseHandle(p); }
        }
        if (!any) return true;
        if (GetTickCount() - t0 > ms) return false;
        Sleep(250);
    }
}

bool CloseGame(const GameDef& g, bool force, std::wstring& err) {
    err.clear();
    std::vector<DWORD> pids;
    for (auto& n : SplitBar(g.processExe && *g.processExe ? g.processExe : g.exeNames)) for (DWORD p : PidsOf(n)) pids.push_back(p);
    if (pids.empty()) return true;
    for (DWORD pid : pids) EnumWindows(CloseWndCb, (LPARAM)pid);
    if (WaitPidsGone(pids, 10000)) { LOGI(L"CloseGame %ls: closed", g.id); return true; }
    if (force) {
        for (DWORD pid : pids) {
            HANDLE p = OpenProcess(PROCESS_TERMINATE, FALSE, pid);
            if (p) { TerminateProcess(p, 0); CloseHandle(p); }
        }
        if (WaitPidsGone(pids, 5000)) { LOGW(L"CloseGame %ls: terminated", g.id); return true; }
    }
    err = TT("hmm.close_game_fail", L"Game không tự đóng. Hãy thoát game trong game rồi thử lại (game chạy quyền Administrator thì Yomi không đóng được).",
             L"The game did not close. Quit it from inside the game and try again (a game running as Administrator cannot be closed by Yomi).");
    LOGW(L"CloseGame %ls: %ls", g.id, err.c_str());
    return false;
}

// ---------------------------------------------------------------- companion apps
static std::mutex g_compMu;
static std::map<std::wstring, std::vector<DWORD>> g_started;   // game id -> companion pids we started
static std::set<std::wstring> g_watching;                         // game ids with a live WatchCompanions thread

bool StartCompanions(const GameDef& g, std::wstring& err) {
    err.clear();
    const GameState& st = StateOf(g);
    std::vector<DWORD> started;
    int fails = 0;
    for (auto& c : st.companions) {
        if (c.path.empty()) continue;
        if (!PathExists(c.path)) { ++fails; LOGW(L"Companion missing: %ls", c.path.c_str()); continue; }
        if (!PidsOf(FileNameOf(c.path)).empty()) { LOGI(L"Companion already running: %ls", c.path.c_str()); continue; }  // QuickModStarter
        std::wstring cmd = L"\"" + c.path + L"\"" + (c.args.empty() ? L"" : L" " + c.args);
        STARTUPINFOW si = { sizeof(si) }; PROCESS_INFORMATION pi = {};
        std::vector<wchar_t> buf(cmd.begin(), cmd.end()); buf.push_back(0);
        if (CreateProcessW(nullptr, buf.data(), nullptr, nullptr, FALSE, 0, nullptr, ParentOf(c.path).c_str(), &si, &pi)) {
            started.push_back(pi.dwProcessId);
            CloseHandle(pi.hThread); CloseHandle(pi.hProcess);
            LOGI(L"Companion started: %ls (pid %lu)", c.path.c_str(), (unsigned long)pi.dwProcessId);
        } else if (GetLastError() == ERROR_ELEVATION_REQUIRED) {
            SHELLEXECUTEINFOW se = { sizeof(se) };
            se.fMask = SEE_MASK_NOCLOSEPROCESS; se.lpVerb = L"runas"; se.lpFile = c.path.c_str();
            se.lpParameters = c.args.c_str(); se.lpDirectory = ParentOf(c.path).c_str(); se.nShow = SW_SHOWNORMAL;
            if (ShellExecuteExW(&se) && se.hProcess) { started.push_back(GetProcessId(se.hProcess)); CloseHandle(se.hProcess); }
            else ++fails;
        } else { ++fails; LOGE(L"Companion start failed (%lu): %ls", GetLastError(), c.path.c_str()); }
    }
    {   // keep pids we started on an earlier launch that are still alive (a re-launch must not forget them)
        std::lock_guard<std::mutex> lk(g_compMu);
        auto& keep = g_started[g.id];
        for (DWORD pid : keep) {
            HANDLE h = OpenProcess(SYNCHRONIZE, FALSE, pid);
            if (h) { if (WaitForSingleObject(h, 0) == WAIT_TIMEOUT && std::find(started.begin(), started.end(), pid) == started.end()) started.push_back(pid); CloseHandle(h); }
        }
        keep = started;
    }
    if (fails) { err = TT("hmm.companion_fail", L"Một số ứng dụng chạy kèm không khởi động được (xem Nhật ký).", L"Some companion apps could not start (see the log)."); return false; }
    return true;
}

void WatchCompanions(const GameDef& g) {
    std::wstring id = g.id;
    std::wstring proc = g.processExe && *g.processExe ? g.processExe : L"";
    bool closeAfter = StateOf(g).closeCompanions;
    if (proc.empty()) return;
    {   // one watcher per game: a second launch while the first watcher is alive reuses it
        std::lock_guard<std::mutex> lk(g_compMu);
        if (!g_watching.insert(id).second) return;
    }
    std::thread([id, proc, closeAfter]() {
        struct Done { std::wstring id; ~Done() { std::lock_guard<std::mutex> lk(g_compMu); g_watching.erase(id); } } done{ id };
        DWORD t0 = GetTickCount();
        while (PidsOf(proc).empty()) {                       // wait for the game (launcher / loader may start it later)
            if (GetTickCount() - t0 > 120000) { LOGW(L"WatchCompanions %ls: game did not start", id.c_str()); return; }
            Sleep(2000);
        }
        LOGI(L"WatchCompanions %ls: game running", id.c_str());
        while (!PidsOf(proc).empty()) Sleep(3000);
        LOGI(L"WatchCompanions %ls: game exited", id.c_str());
        if (!closeAfter) return;
        std::vector<DWORD> pids;
        { std::lock_guard<std::mutex> lk(g_compMu); pids = g_started[id]; g_started.erase(id); }
        for (DWORD pid : pids) EnumWindows(CloseWndCb, (LPARAM)pid);
        if (!pids.empty()) LOGI(L"WatchCompanions %ls: asked %u companion app(s) to close", id.c_str(), (unsigned)pids.size());
    }).detach();
}

// ---------------------------------------------------------------- elevated shortcut (Task Scheduler)
static std::wstring SelfExe() {
    if (CurrentInstallKind() == InstallKind::Msix) {
        wchar_t la[MAX_PATH];
        if (SUCCEEDED(SHGetFolderPathW(nullptr, CSIDL_LOCAL_APPDATA, nullptr, 0, la)))
            return JoinPath(la, L"Microsoft\\WindowsApps\\YomiGameModLauncher.exe");
    }
    wchar_t me[MAX_PATH * 2]; DWORD n = GetModuleFileNameW(nullptr, me, MAX_PATH * 2);
    return std::wstring(me, n);
}
static std::wstring SysExe(const wchar_t* name) {
    wchar_t sys[MAX_PATH]; GetSystemDirectoryW(sys, MAX_PATH);
    return JoinPath(sys, name);
}
static bool RunElevatedWait(const std::wstring& exe, const std::wstring& args, DWORD& code) {
    SHELLEXECUTEINFOW se = { sizeof(se) };
    se.fMask = SEE_MASK_NOCLOSEPROCESS | SEE_MASK_NO_CONSOLE; se.lpVerb = L"runas";
    se.lpFile = exe.c_str(); se.lpParameters = args.c_str(); se.nShow = SW_HIDE;
    if (!ShellExecuteExW(&se) || !se.hProcess) return false;
    WaitForSingleObject(se.hProcess, 60000);
    code = 1; GetExitCodeProcess(se.hProcess, &code);
    CloseHandle(se.hProcess);
    return true;
}
static std::wstring ElevatedLnkPath(const GameDef& g) {
    wchar_t desk[MAX_PATH];
    if (FAILED(SHGetFolderPathW(nullptr, CSIDL_DESKTOPDIRECTORY, nullptr, 0, desk))) return L"";
    std::wstring name = std::wstring(Cfg().lang == 1 ? g.nameEn : g.nameVi) + L" (Yomi Mods, no UAC)";
    for (auto& c : name) if (wcschr(L"\\/:*?\"<>|", c)) c = L'-';
    return JoinPath(desk, name + L".lnk");
}

bool CreateElevatedShortcut(const GameDef& g, std::wstring& err) {
    err.clear();
    std::wstring task = std::wstring(L"Yomi\\") + g.id;
    std::wstring tr = L"\\\"" + SelfExe() + L"\\\" --launch " + g.id + L" --mods";
    std::wstring args = L"/create /tn \"" + task + L"\" /tr \"" + tr + L"\" /sc once /st 00:00 /rl highest /f";
    DWORD code = 1;
    if (!RunElevatedWait(SysExe(L"schtasks.exe"), args, code)) {
        err = TT("hmm.uac_cancel", L"Đã huỷ hoặc không được cấp quyền Administrator.", L"Cancelled or Administrator rights were not granted.");
        return false;
    }
    if (code != 0) { err = TT("hmm.task_fail", L"Không tạo được tác vụ Task Scheduler.", L"Cannot create the Task Scheduler task."); LOGE(L"schtasks create exit %lu", code); return false; }
    std::wstring lnk = ElevatedLnkPath(g);
    IShellLinkW* sl = nullptr;
    HRESULT hr = CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, __uuidof(IShellLinkW), (void**)&sl);
    if (FAILED(hr) || !sl || lnk.empty()) { err = TT("shortcut.failed", L"Không tạo được shortcut.", L"Cannot create the shortcut."); return false; }
    sl->SetPath(SysExe(L"schtasks.exe").c_str());
    sl->SetArguments((L"/run /tn \"" + task + L"\"").c_str());
    sl->SetShowCmd(SW_SHOWMINNOACTIVE);
    sl->SetDescription((std::wstring(YOMI_APP_NAME) + L" - " + g.nameEn + L" (no UAC)").c_str());
    const GameState& st = StateOf(g);
    sl->SetIconLocation((!st.exePath.empty() && PathExists(st.exePath) ? st.exePath : SelfExe()).c_str(), 0);
    IPersistFile* pf = nullptr;
    hr = sl->QueryInterface(__uuidof(IPersistFile), (void**)&pf);
    if (SUCCEEDED(hr) && pf) { hr = pf->Save(lnk.c_str(), TRUE); pf->Release(); }
    sl->Release();
    if (FAILED(hr)) { err = std::wstring(TT("shortcut.cannot_save", L"Không lưu được shortcut: ", L"Cannot save shortcut: ")) + lnk; return false; }
    StateOf(g).elevatedShortcut = true;
    LOGI(L"Elevated shortcut: task %ls, %ls", task.c_str(), lnk.c_str());
    return true;
}

bool RemoveElevatedShortcut(const GameDef& g, std::wstring& err) {
    err.clear();
    DWORD code = 1;
    if (!RunElevatedWait(SysExe(L"schtasks.exe"), std::wstring(L"/delete /tn \"Yomi\\") + g.id + L"\" /f", code)) {
        err = TT("hmm.uac_cancel", L"Đã huỷ hoặc không được cấp quyền Administrator.", L"Cancelled or Administrator rights were not granted.");
        return false;
    }
    std::wstring lnk = ElevatedLnkPath(g);
    if (!lnk.empty()) DeleteFileW(lnk.c_str());
    StateOf(g).elevatedShortcut = false;
    return true;
}

// ---------------------------------------------------------------- (f) remote control server
static std::atomic<bool> g_srvRun{false};
static SOCKET g_srv = INVALID_SOCKET;
static std::thread g_srvThread;
static std::mutex g_srvMu;

void HandleRemoteCall(RemoteCall* c) {
    if (!c) return;
    if (c->fn) c->fn();
    if (c->done) SetEvent(c->done);
}
static void RunOnUi(std::function<void()> fn) {
    // 0.0.6 QA fix (Claude, reported by Codex): the UI call may still be queued when we stop waiting; the callbacks capture the
    // caller's locals by reference, so a late run would touch freed stack memory. The real function lives in a shared context
    // guarded by a mutex: on timeout / server stop we cancel it under the lock, and the queued wrapper then does nothing.
    struct Ctx { std::mutex mu; bool cancelled = false; std::function<void()> real; };
    HWND mw = MainWindow();
    if (!mw || !IsWindow(mw) || GetWindowThreadProcessId(mw, nullptr) == GetCurrentThreadId()) { fn(); return; }
    auto ctx = std::make_shared<Ctx>(); ctx->real = std::move(fn);
    RemoteCall* c = new RemoteCall;
    c->fn = [ctx]() { std::lock_guard<std::mutex> lk(ctx->mu); if (!ctx->cancelled && ctx->real) ctx->real(); };
    c->done = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    HANDLE done = c->done;
    if (!done || !PostMessageW(mw, WM_YOMI_REMOTE, 0, (LPARAM)c)) { if (done) CloseHandle(done); delete c; return; }
    DWORD t0 = GetTickCount();
    for (;;) {
        if (WaitForSingleObject(done, 100) == WAIT_OBJECT_0) { CloseHandle(done); delete c; return; }   // UI ran it and signalled
        if (!g_srvRun || GetTickCount() - t0 > 10000) break;
    }
    { std::lock_guard<std::mutex> lk(ctx->mu); ctx->cancelled = true; ctx->real = nullptr; }   // waits if it is running right now
    // c and its event stay alive: the queued message still references them (HandleRemoteCall only runs the no-op wrapper + SetEvent).
    LOGW(L"Remote: UI call cancelled (UI busy or server stopping)");
}

static std::string RandomToken() {
    static const char al[] = "abcdefghijkmnpqrstuvwxyz23456789";
    unsigned char b[16] = {};
    HCRYPTPROV prov = 0;
    if (CryptAcquireContextW(&prov, nullptr, nullptr, PROV_RSA_FULL, CRYPT_VERIFYCONTEXT)) { CryptGenRandom(prov, sizeof b, b); CryptReleaseContext(prov, 0); }
    else { LARGE_INTEGER q; QueryPerformanceCounter(&q); srand((unsigned)q.LowPart ^ GetCurrentProcessId()); for (auto& x : b) x = (unsigned char)rand(); }
    std::string s; for (auto x : b) s += al[x % (sizeof(al) - 1)];
    return s;
}

static std::string UrlDec(const std::string& s) {
    std::string o;
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '+') o += ' ';
        else if (s[i] == '%' && i + 2 < s.size() && isxdigit((unsigned char)s[i + 1]) && isxdigit((unsigned char)s[i + 2])) {
            o += (char)strtol(s.substr(i + 1, 2).c_str(), nullptr, 16); i += 2;
        } else o += s[i];
    }
    return o;
}
static std::map<std::string, std::string> ParseQuery(const std::string& q) {
    std::map<std::string, std::string> m;
    size_t p = 0;
    while (p <= q.size()) {
        size_t a = q.find('&', p); if (a == std::string::npos) a = q.size();
        std::string kv = q.substr(p, a - p);
        size_t eq = kv.find('=');
        if (!kv.empty()) m[UrlDec(kv.substr(0, eq))] = eq == std::string::npos ? "" : UrlDec(kv.substr(eq + 1));
        p = a + 1;
    }
    return m;
}

static const char* kRemoteHtml = R"HTML(<!doctype html><html lang="vi"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><meta name="theme-color" content="#6750a4">
<title>Yomi Mods</title><style>
body{margin:0;font:15px system-ui,sans-serif;background:#141218;color:#e6e0e9}header{padding:14px 16px;background:#211f26;position:sticky;top:0}
h1{font-size:17px;margin:0 0 8px}select,button{font:inherit;border-radius:12px;border:1px solid #49454f;background:#2b2930;color:inherit;padding:8px 12px}
.row{display:flex;align-items:center;gap:10px;padding:10px 16px;border-bottom:1px solid #2b2930}.row span{flex:1;word-break:break-word}
.sw{width:46px;height:26px;border-radius:13px;background:#49454f;position:relative;flex:none}.sw.on{background:#6750a4}
.sw:after{content:"";position:absolute;top:3px;left:3px;width:20px;height:20px;border-radius:50%;background:#fff;transition:.15s}.sw.on:after{left:23px}
.bar{display:flex;gap:8px;flex-wrap:wrap}small{opacity:.7}#msg{padding:8px 16px;min-height:18px}
</style></head><body><header><h1>Yomi-Game Mod Launcher</h1><div class="bar"><select id="g"></select><select id="pl"><option value="">Playlist…</option></select>
<button id="f10">F10</button><button id="rf">↻</button></div></header><div id="msg"></div><div id="list"></div><script>
const t=new URLSearchParams(location.search).get('t')||'';const q=(p,o)=>fetch(p+(p.includes('?')?'&':'?')+'t='+encodeURIComponent(t),o).then(r=>{if(!r.ok)throw r.status;return r.json()});
const $=i=>document.getElementById(i),msg=s=>$('msg').textContent=s||'';
async function games(){const gs=await q('/api/games');$('g').innerHTML=gs.map(x=>`<option value="${x.id}">${x.name}</option>`).join('');load()}
async function load(){const g=$('g').value;if(!g)return;const ms=await q('/api/mods?game='+g);$('list').innerHTML=ms.map(m=>`<div class="row"><span>${m.name}${m.packed?' <small>(zip)</small>':''}${m.excluded?' <small>(loại trừ)</small>':''}</span><div class="sw ${m.enabled?'on':''}" data-f="${encodeURIComponent(m.folder)}" data-on="${m.enabled?1:0}"></div></div>`).join('')||'<div class="row"><small>Chưa có mod</small></div>';
const pl=await q('/api/playlists?game='+g);$('pl').innerHTML='<option value="">Playlist…</option>'+pl.map(n=>`<option>${n}</option>`).join('')}
$('list').onclick=async e=>{const s=e.target.closest('.sw');if(!s)return;try{await q('/api/mods/toggle?game='+$('g').value+'&folder='+s.dataset.f+'&on='+(s.dataset.on=='1'?0:1),{method:'POST'});load();msg('')}catch(x){msg('Lỗi '+x)}};
$('g').onchange=load;$('rf').onclick=load;$('f10').onclick=()=>q('/api/reload?game='+$('g').value,{method:'POST'}).then(()=>msg('F10 ✓')).catch(x=>msg('Lỗi '+x));
$('pl').onchange=async()=>{const n=$('pl').value;if(!n)return;try{const r=await q('/api/playlists/load?game='+$('g').value+'&name='+encodeURIComponent(n),{method:'POST'});msg(r.missing&&r.missing.length?'Thiếu: '+r.missing.join(', '):'Playlist ✓');load()}catch(x){msg('Lỗi '+x)}};
games().catch(x=>msg(x==401?'Sai mã truy cập (token).':'Không kết nối được.'));</script></body></html>)HTML";

static void SendResp(SOCKET s, int code, const char* type, const std::string& body) {
    const char* st = code == 200 ? "OK" : code == 401 ? "Unauthorized" : code == 400 ? "Bad Request" : "Not Found";
    std::string h = "HTTP/1.1 " + std::to_string(code) + " " + st + "\r\nContent-Type: " + type + "\r\nContent-Length: " +
                    std::to_string(body.size()) + "\r\nCache-Control: no-store\r\nX-Content-Type-Options: nosniff\r\nConnection: close\r\n\r\n";
    h += body;
    size_t off = 0;
    while (off < h.size()) { int n = send(s, h.data() + off, (int)std::min<size_t>(h.size() - off, 65536), 0); if (n <= 0) break; off += n; }
}

static std::string HandleApi(const std::string& method, const std::string& path, std::map<std::string, std::string>& qs, int& code) {
    code = 200;
    const GameDef* g = qs.count("game") ? FindGame(Utf8ToW(qs["game"])) : nullptr;
    if (path == "/api/games") {
        std::string j = "[";
        for (auto& gg : Games()) { if (j.size() > 1) j += ","; j += "{\"id\":\"" + JsonEsc(gg.id) + "\",\"name\":\"" + JsonEsc(Cfg().lang == 1 ? gg.nameEn : gg.nameVi) + "\"}"; }
        return j + "]";
    }
    if (!g) { code = 400; return "{\"error\":\"game\"}"; }
    if (g->modType != ModType::Migoto) { code = 400; return "{\"error\":\"asset game\"}"; }
    if (path == "/api/mods" && method == "GET") {
        std::string j = "[";
        RunOnUi([&]() {
            for (auto& m : ScanMods(*g)) {
                if (!m.category.empty()) continue;
                if (j.size() > 1) j += ",";
                j += "{\"folder\":\"" + JsonEsc(m.folderName) + "\",\"name\":\"" + JsonEsc(m.displayName) + "\",\"enabled\":" + (m.enabled ? "true" : "false") +
                     ",\"packed\":" + (m.packed ? "true" : "false") + ",\"excluded\":" + (m.excluded ? "true" : "false") + "}";
            }
        });
        return j + "]";
    }
    if (path == "/api/mods/toggle" && method == "POST") {
        std::wstring folder = Utf8ToW(qs["folder"]); bool on = qs["on"] == "1";
        bool ok = false; std::wstring err;
        RunOnUi([&]() {
            if (!SafeName(folder)) { err = L"name"; return; }
            for (auto& pk : ListPackedMods(*g)) if (IEquals(pk, folder)) { if (!UnpackMod(*g, pk, err)) return; }
            for (auto& m : ScanMods(*g)) if (IEquals(m.folderName, folder) && !m.packed) {
                ok = m.enabled == on || SetModEnabled(*g, m, on, err);
                if (ok && Cfg().modAutoReload) SendReloadKey(*g);
                break;
            }
            HWND mw = MainWindow(); if (mw) PostMessageW(mw, WM_YOMI_GAMES, 0, 0);   // UI refreshes its mod list
        });
        if (!ok) { code = 400; return "{\"error\":\"" + JsonEsc(err.empty() ? L"not found" : err) + "\"}"; }
        LOGI(L"Remote: %ls %ls -> %d", g->id, folder.c_str(), on ? 1 : 0);
        return "{\"ok\":true}";
    }
    if (path == "/api/playlists" && method == "GET") {
        std::string j = "[";
        for (auto& n : ListPlaylists(*g)) { if (j.size() > 1) j += ","; j += "\"" + JsonEsc(n) + "\""; }
        return j + "]";
    }
    if (path == "/api/playlists/load" && method == "POST") {
        std::vector<std::wstring> missing; std::wstring err; bool ok = false;
        std::wstring name = Utf8ToW(qs["name"]);
        RunOnUi([&]() { ok = LoadPlaylist(*g, name, missing, err); HWND mw = MainWindow(); if (mw) PostMessageW(mw, WM_YOMI_GAMES, 0, 0); });
        std::string j = std::string("{\"ok\":") + (ok ? "true" : "false") + ",\"missing\":[";
        for (size_t i = 0; i < missing.size(); ++i) j += (i ? ",\"" : "\"") + JsonEsc(missing[i]) + "\"";
        return j + "]}";
    }
    if (path == "/api/reload" && method == "POST") {
        bool ok = false;
        RunOnUi([&]() { ok = SendReloadKey(*g); });
        return std::string("{\"ok\":") + (ok ? "true" : "false") + "}";
    }
    code = 404;
    return "{\"error\":\"not found\"}";
}

static void ServeClient(SOCKET c) {
    DWORD to = 5000;
    setsockopt(c, SOL_SOCKET, SO_RCVTIMEO, (const char*)&to, sizeof to);
    std::string req; char buf[4096];
    while (req.find("\r\n\r\n") == std::string::npos && req.size() < 65536) {
        int n = recv(c, buf, sizeof buf, 0);
        if (n <= 0) break;
        req.append(buf, n);
    }
    size_t sp1 = req.find(' '), sp2 = sp1 == std::string::npos ? sp1 : req.find(' ', sp1 + 1);
    if (sp2 == std::string::npos) { closesocket(c); return; }
    std::string method = req.substr(0, sp1), target = req.substr(sp1 + 1, sp2 - sp1 - 1);
    size_t qm = target.find('?');
    std::string path = target.substr(0, qm), query = qm == std::string::npos ? "" : target.substr(qm + 1);
    auto qs = ParseQuery(query);
    std::string token = WToUtf8(Cfg().remoteToken);
    if (method != "GET" && method != "POST") { SendResp(c, 400, "text/plain", "bad method"); closesocket(c); return; }
    if (token.empty() || qs["t"] != token) {
        SendResp(c, 401, "text/plain; charset=utf-8", "401 - sai ma truy cap / wrong token");
        closesocket(c); return;
    }
    if (path == "/" || path == "/index.html") SendResp(c, 200, "text/html; charset=utf-8", kRemoteHtml);
    else if (path.compare(0, 5, "/api/") == 0) {
        int code = 200;
        std::string body = HandleApi(method, path, qs, code);
        SendResp(c, code, "application/json; charset=utf-8", body);
    } else SendResp(c, 404, "text/plain", "not found");
    closesocket(c);
}

bool StartRemoteServer(std::wstring& err) {
    err.clear();
    std::lock_guard<std::mutex> lk(g_srvMu);
    if (g_srvRun) return true;
    if (Cfg().remoteToken.size() < 12) { Cfg().remoteToken = Utf8ToW(RandomToken()); SaveConfig(); }
    WSADATA wd;
    if (WSAStartup(MAKEWORD(2, 2), &wd) != 0) { err = L"WSAStartup"; return false; }
    SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (s == INVALID_SOCKET) { err = L"socket"; WSACleanup(); return false; }
    BOOL excl = TRUE; setsockopt(s, SOL_SOCKET, SO_EXCLUSIVEADDRUSE, (const char*)&excl, sizeof excl);
    sockaddr_in a = {}; a.sin_family = AF_INET; a.sin_addr.s_addr = htonl(INADDR_ANY);
    int port = Cfg().remotePort >= 1024 && Cfg().remotePort <= 65535 ? Cfg().remotePort : 8642;
    a.sin_port = htons((u_short)port);
    if (bind(s, (sockaddr*)&a, sizeof a) != 0 || listen(s, 8) != 0) {
        err = TT("hmm.port_busy", L"Cổng đang được chương trình khác dùng: ", L"The port is used by another program: ") + std::to_wstring(port);
        closesocket(s); WSACleanup(); LOGE(L"Remote: %ls", err.c_str()); return false;
    }
    g_srv = s; g_srvRun = true;
    g_srvThread = std::thread([]() {
        while (g_srvRun) {
            SOCKET c = accept(g_srv, nullptr, nullptr);
            if (c == INVALID_SOCKET) { if (!g_srvRun) break; Sleep(50); continue; }
            ServeClient(c);
        }
    });
    LOGI(L"Remote control server started: %ls", RemoteServerUrl().c_str());
    return true;
}

void StopRemoteServer() {
    std::lock_guard<std::mutex> lk(g_srvMu);
    if (!g_srvRun) return;
    g_srvRun = false;
    closesocket(g_srv); g_srv = INVALID_SOCKET;
    if (g_srvThread.joinable()) g_srvThread.join();
    WSACleanup();
    LOGI(L"Remote control server stopped");
}

bool RemoteServerRunning() { return g_srvRun; }

std::wstring RemoteServerUrl() {
    if (!g_srvRun) return L"";
    std::string ip = "127.0.0.1";
    char host[256] = {};
    if (gethostname(host, sizeof host) == 0) {
        addrinfo hints = {}, *res = nullptr; hints.ai_family = AF_INET;
        if (getaddrinfo(host, nullptr, &hints, &res) == 0) {
            for (addrinfo* p = res; p; p = p->ai_next) {
                const unsigned char* b = (const unsigned char*)&((sockaddr_in*)p->ai_addr)->sin_addr;
                if (b[0] == 127 || (b[0] == 169 && b[1] == 254)) continue;
                char t[32]; snprintf(t, sizeof t, "%u.%u.%u.%u", b[0], b[1], b[2], b[3]);
                ip = t;
                if (b[0] == 192 || b[0] == 10 || (b[0] == 172 && b[1] >= 16 && b[1] <= 31)) break;   // prefer a LAN address
            }
            freeaddrinfo(res);
        }
    }
    int port = Cfg().remotePort >= 1024 && Cfg().remotePort <= 65535 ? Cfg().remotePort : 8642;
    return Utf8ToW("http://" + ip + ":" + std::to_string(port) + "/?t=") + Cfg().remoteToken;
}

// ---------------------------------------------------------------- selftest
static bool HttpLocal(int port, const std::string& path, int& code, std::string& body) {
    SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (s == INVALID_SOCKET) return false;
    sockaddr_in a = {}; a.sin_family = AF_INET; a.sin_port = htons((u_short)port); a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (connect(s, (sockaddr*)&a, sizeof a) != 0) { closesocket(s); return false; }
    std::string req = "GET " + path + " HTTP/1.1\r\nHost: 127.0.0.1\r\n\r\n";
    send(s, req.data(), (int)req.size(), 0);
    std::string resp; char b[4096]; int n;
    while ((n = recv(s, b, sizeof b, 0)) > 0) resp.append(b, n);
    closesocket(s);
    if (resp.size() < 12) return false;
    code = atoi(resp.c_str() + 9);
    size_t p = resp.find("\r\n\r\n"); body = p == std::string::npos ? "" : resp.substr(p + 4);
    return true;
}

int SelftestHmm(std::vector<std::wstring>& lines) {
    int fails = 0;
    auto check = [&](bool ok, const wchar_t* what) { lines.push_back(std::wstring(ok ? L"PASS " : L"FAIL ") + what); if (!ok) ++fails; };
    std::wstring base = JoinPath(TempDir(), L"selftest_hmm_ỹ");
    DeleteDirRecursive(base);
    // Never touch the user's real mods: the whole selftest runs on a temporary storage root.
    std::wstring prevStorage = Cfg().storageDir;
    EnsureDir(JoinPath(base, L"storage"));
    Cfg().storageDir = JoinPath(base, L"storage");
    // ZipFolder round trip with Unicode names + empty folder
    std::wstring src = JoinPath(base, L"src");
    EnsureDir(JoinPath(src, L"Thư mục rỗng"));
    EnsureDir(JoinPath(src, L"sub"));
    WriteFileBytes(JoinPath(src, L"mod.ini"), "[TextureOverrideX]\nhash = 12345678\n");
    std::string big(300000, 'x'); for (size_t i = 0; i < big.size(); i += 7) big[i] = (char)(i * 31);
    WriteFileBytes(JoinPath(JoinPath(src, L"sub"), L"tex ỹ.dds"), big);
    std::wstring zip = JoinPath(base, L"a.zip"), out = JoinPath(base, L"out"), err;
    bool z = ZipFolder(src, zip, err);
    std::string back;
    bool x = z && ExtractZip(zip, out, err) && ReadFileBytes(JoinPath(JoinPath(out, L"sub"), L"tex ỹ.dds"), back) && back == big;
    check(z && x && IsDir(JoinPath(out, L"Thư mục rỗng")), L"hmm ZipFolder round trip (unicode, empty dir, 300 KB)");

    const GameDef* gi = FindGame(L"gi");
    if (!gi) { check(false, L"hmm game gi for selftest"); Cfg().storageDir = prevStorage; DeleteDirRecursive(base); return fails; }
    std::vector<std::wstring> prevExcluded = StateOf(*gi).excluded;
    std::wstring mods = ModsDir(*gi);
    EnsureDir(mods);
    std::wstring m1 = L"DISABLED __selftest_hmm_pack";
    DeleteDirRecursive(JoinPath(mods, m1)); DeleteFileW(JoinPath(ModArchiveDir(*gi), m1 + L".zip").c_str());
    CopyDirRecursive(src, JoinPath(mods, m1));
    bool packed = PackMod(*gi, m1, err);
    bool listed = false; for (auto& p : ListPackedMods(*gi)) if (p == m1) listed = true;
    check(packed && listed && !IsDir(JoinPath(mods, m1)), L"hmm PackMod (disabled mod -> ModArchive zip)");
    bool unp = UnpackMod(*gi, m1, err) && ReadFileBytes(JoinPath(JoinPath(JoinPath(mods, m1), L"sub"), L"tex ỹ.dds"), back) && back == big;
    check(unp && !PathExists(JoinPath(ModArchiveDir(*gi), m1 + L".zip")), L"hmm UnpackMod restores files");
    std::wstring m2 = L"__selftest_hmm_on";
    DeleteDirRecursive(JoinPath(mods, m2));
    CopyDirRecursive(src, JoinPath(mods, m2));
    check(!PackMod(*gi, m2, err), L"hmm PackMod refuses an enabled mod");
    // exclusions
    SetModExcluded(*gi, m1, true);
    check(IsModExcluded(*gi, L"__selftest_hmm_pack") && IsModExcluded(*gi, m1), L"hmm exclusion matches with/without DISABLED prefix");
    check(!PackMod(*gi, m1, err), L"hmm PackMod refuses an excluded mod");
    SetModExcluded(*gi, m1, false);
    check(!IsModExcluded(*gi, m1), L"hmm exclusion removed");
    // playlists
    std::wstring pl = L"__selftest playlist ỹ";
    DeletePlaylist(*gi, pl, err);
    bool sv = SavePlaylist(*gi, pl, err);
    std::string raw; ReadFileBytes(PlaylistPath(*gi, pl), raw);
    check(sv && raw.find("__selftest_hmm_on") != std::string::npos && raw.find("__selftest_hmm_pack") == std::string::npos,
          L"hmm SavePlaylist stores enabled mods only");
    std::wstring exp = JoinPath(base, L"share.yomiplaylist.json"), impName;
    bool ex = ExportPlaylist(*gi, pl, exp, err), im = ex && ImportPlaylist(*gi, exp, impName, err);
    check(im && impName != pl && PathExists(PlaylistPath(*gi, impName)), L"hmm Export/ImportPlaylist (name de-duplicated)");
    // edit the imported playlist: want the packed mod + a missing one, not m2
    Playlist p; p.name = impName; p.game = L"gi";
    p.mods.push_back({L"__selftest_hmm_pack", L""}); p.mods.push_back({L"__selftest_missing_mod", L"https://gamebanana.com/mods/1"});
    WriteFileBytes(PlaylistPath(*gi, impName), PlaylistJson(p));
    std::vector<std::wstring> missing;
    LoadPlaylist(*gi, impName, missing, err);
    bool m1on = IsDir(JoinPath(mods, L"__selftest_hmm_pack")), m2off = IsDir(JoinPath(mods, L"DISABLED __selftest_hmm_on")) ||
                                                                 IsDir(JoinPath(mods, L"DISABLED_ __selftest_hmm_on")) || !IsDir(JoinPath(mods, m2));
    check(m1on && m2off && missing.size() == 1 && missing[0].find(L"gamebanana.com/mods/1") != std::wstring::npos,
          L"hmm LoadPlaylist enables exactly its mods + reports missing with link");
    DeletePlaylist(*gi, pl, err); DeletePlaylist(*gi, impName, err);
    // alt textures
    ModInfo mi; mi.path = JoinPath(base, L"texmod"); mi.displayName = L"texmod"; mi.folderName = L"texmod";
    EnsureDir(JoinPath(mi.path, L"AltBlue"));
    WriteFileBytes(JoinPath(mi.path, L"Body.dds"), "ORIGINAL");
    WriteFileBytes(JoinPath(JoinPath(mi.path, L"AltBlue"), L"body.dds"), "BLUE");
    auto packs = ListAltTextures(mi);
    bool ap = packs.size() == 1 && ApplyAltTexture(mi, L"AltBlue", err);
    std::string t1; ReadFileBytes(JoinPath(mi.path, L"Body.dds"), t1);
    auto packs2 = ListAltTextures(mi);
    bool rs = ApplyAltTexture(mi, L"", err);
    std::string t2; ReadFileBytes(JoinPath(mi.path, L"Body.dds"), t2);
    check(ap && t1 == "BLUE" && packs2.size() == 1 && packs2[0].active && rs && t2 == "ORIGINAL", L"hmm alternative texture apply + restore");
    // remote server: 401 without token, 200 /api/games with token
    bool prevEn = Cfg().remoteEnabled; int prevPort = Cfg().remotePort;
    Cfg().remotePort = 18642;
    bool started = StartRemoteServer(err);
    int c1 = 0, c2 = 0; std::string b1, b2;
    bool r1 = started && HttpLocal(18642, "/api/games", c1, b1);
    bool r2 = started && HttpLocal(18642, "/api/games?t=" + WToUtf8(Cfg().remoteToken), c2, b2);
    check(r1 && c1 == 401 && r2 && c2 == 200 && b2.find("\"gi\"") != std::string::npos, L"hmm remote server token check + /api/games");
    int c3 = 0; std::string b3;
    check(started && HttpLocal(18642, "/?t=" + WToUtf8(Cfg().remoteToken), c3, b3) && c3 == 200 && b3.find("Yomi") != std::string::npos,
          L"hmm remote server serves the phone web app");
    StopRemoteServer();
    check(!RemoteServerRunning(), L"hmm remote server stops");
    Cfg().remotePort = prevPort; Cfg().remoteEnabled = prevEn;
    // cleanup
    DeleteDirRecursive(JoinPath(mods, L"__selftest_hmm_pack"));
    DeleteDirRecursive(JoinPath(mods, m1));
    DeleteDirRecursive(JoinPath(mods, m2));
    DeleteDirRecursive(JoinPath(mods, L"DISABLED __selftest_hmm_on"));
    DeleteDirRecursive(JoinPath(mods, L"DISABLED_ __selftest_hmm_on"));
    StateOf(*gi).excluded = prevExcluded;
    Cfg().storageDir = prevStorage;
    DeleteDirRecursive(base);
    return fails;
}

} // namespace yomi
