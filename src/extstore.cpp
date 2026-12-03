// extstore.cpp — 0.1.0 extension packages: content-addressed store (owner: Claude)
// Files listed in extension.json schema 2 "files[]" are stored ONCE in DataDir()\Extensions\store\<aa>\<sha256>.
// Two extensions (or two versions) that ship the same bytes share one object: no second download, no second copy on disk.
// Each extension keeps only an index DataDir()\Extensions\<id>.files ("sha256\tsize\trole\tpath" per line, UTF-8).
#include "core.h"
#include <wincrypt.h>
#include <map>
#include <set>
#include <mutex>

namespace yomi {
namespace {

std::mutex& StoreMutex() { static std::mutex m; return m; }

bool IsHex64(const std::wstring& s) {
    if (s.size() != 64) return false;
    for (wchar_t c : s) if (!((c >= L'0' && c <= L'9') || (c >= L'a' && c <= L'f'))) return false;
    return true;
}
std::wstring Lower(std::wstring s) { for (auto& c : s) if (c >= L'A' && c <= L'Z') c = (wchar_t)(c - L'A' + L'a'); return s; }

// Relative path inside an extension: "data/hashdb.json". No drive, no "..", no absolute, <= 200 chars.
bool SafeRelPath(const std::wstring& p) {
    if (p.empty() || p.size() > 200 || p[0] == L'/' || p[0] == L'\\' || p.find(L':') != std::wstring::npos) return false;
    if (p.find_first_of(L"*?\"<>|") != std::wstring::npos) return false;
    size_t i = 0;
    while (i <= p.size()) {
        size_t j = p.find_first_of(L"/\\", i); if (j == std::wstring::npos) j = p.size();
        std::wstring seg = p.substr(i, j - i);
        if (seg.empty() || seg == L"." || seg == L"..") return false;
        i = j + 1;
    }
    return true;
}
bool SafeExtId(const std::wstring& id) {
    if (id.empty() || id.size() > 24) return false;
    for (wchar_t c : id) if (!((c >= L'a' && c <= L'z') || (c >= L'0' && c <= L'9') || c == L'_' || c == L'-')) return false;
    return true;
}

bool HashFile(const std::wstring& path, std::wstring& hex, ULONGLONG* size) {
    hex.clear(); if (size) *size = 0;
    HCRYPTPROV prov = 0; HCRYPTHASH hh = 0;
    if (!CryptAcquireContextW(&prov, nullptr, nullptr, PROV_RSA_AES, CRYPT_VERIFYCONTEXT)) return false;
    bool ok = false;
    HANDLE f = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
    if (f != INVALID_HANDLE_VALUE && CryptCreateHash(prov, CALG_SHA_256, 0, 0, &hh)) {
        std::vector<BYTE> buf(1 << 16); DWORD got = 0; ok = true; ULONGLONG total = 0;
        while (ReadFile(f, buf.data(), (DWORD)buf.size(), &got, nullptr) && got) {
            total += got;
            if (!CryptHashData(hh, buf.data(), got, 0)) { ok = false; break; }
        }
        BYTE dig[32]; DWORD dl = 32;
        if (ok && CryptGetHashParam(hh, HP_HASHVAL, dig, &dl, 0) && dl == 32) {
            static const wchar_t* hx = L"0123456789abcdef";
            for (DWORD i = 0; i < 32; ++i) { hex += hx[dig[i] >> 4]; hex += hx[dig[i] & 15]; }
            if (size) *size = total;
        } else ok = false;
        CryptDestroyHash(hh);
    }
    if (f != INVALID_HANDLE_VALUE) CloseHandle(f);
    CryptReleaseContext(prov, 0);
    return ok && hex.size() == 64;
}

ULONGLONG FileSizeOf(const std::wstring& p) {
    WIN32_FILE_ATTRIBUTE_DATA a{};
    if (!GetFileAttributesExW(p.c_str(), GetFileExInfoStandard, &a) || (a.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) return (ULONGLONG)-1;
    return ((ULONGLONG)a.nFileSizeHigh << 32) | a.nFileSizeLow;
}

std::wstring ObjectPath(const std::wstring& sha) { return JoinPath(JoinPath(ExtStoreDir(), sha.substr(0, 2)), sha); }
std::wstring IndexPath(const std::wstring& extId) { return JoinPath(ExtensionsDir(), extId + L".files"); }
std::wstring VerifiedMarker(const std::wstring& sha) { return ObjectPath(sha) + L".ok"; }

// Hash check once per object per process; afterwards size check only (fast path for every ExtFilePath() call).
std::set<std::wstring>& VerifiedSet() { static std::set<std::wstring> s; return s; }

bool ObjectValid(const std::wstring& sha, ULONGLONG size) {
    std::wstring p = ObjectPath(sha);
    ULONGLONG sz = FileSizeOf(p);
    if (sz == (ULONGLONG)-1 || (size && sz != size)) return false;
    if (VerifiedSet().count(sha)) return true;
    std::wstring hex;
    if (!HashFile(p, hex, nullptr) || hex != sha) return false;
    VerifiedSet().insert(sha);
    return true;
}

std::vector<ExtFile> ReadIndex(const std::wstring& extId) {
    std::vector<ExtFile> out;
    std::string raw;
    if (!ReadFileBytes(IndexPath(extId), raw)) return out;
    size_t i = 0;
    while (i < raw.size()) {
        size_t e = raw.find('\n', i); if (e == std::string::npos) e = raw.size();
        std::string line = raw.substr(i, e - i); i = e + 1;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty() || line[0] == '#') continue;
        std::vector<std::string> col; size_t a = 0;
        while (true) { size_t t = line.find('\t', a); col.push_back(line.substr(a, t == std::string::npos ? std::string::npos : t - a)); if (t == std::string::npos) break; a = t + 1; }
        if (col.size() < 4) continue;
        ExtFile f; f.sha256 = Utf8ToW(col[0]); f.size = _strtoui64(col[1].c_str(), nullptr, 10); f.role = Utf8ToW(col[2]); f.path = Utf8ToW(col[3]);
        if (IsHex64(f.sha256) && SafeRelPath(f.path)) out.push_back(f);
    }
    return out;
}

bool WriteIndex(const std::wstring& extId, const std::vector<ExtFile>& files) {
    std::string s = "# Yomi-Game Mod Launcher extension file index (sha256\tsize\trole\tpath)\n";
    for (auto& f : files) s += WToUtf8(f.sha256) + "\t" + std::to_string(f.size) + "\t" + WToUtf8(f.role) + "\t" + WToUtf8(f.path) + "\n";
    std::wstring tmp = IndexPath(extId) + L".tmp";
    if (!WriteFileBytes(tmp, s)) return false;
    return MoveFileExW(tmp.c_str(), IndexPath(extId).c_str(), MOVEFILE_REPLACE_EXISTING) != 0;
}

std::vector<std::wstring> IndexIds() {
    std::vector<std::wstring> ids;
    WIN32_FIND_DATAW fd; HANDLE h = FindFirstFileW(JoinPath(ExtensionsDir(), L"*.files").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return ids;
    do {
        std::wstring n = fd.cFileName;
        if (n.size() > 6) ids.push_back(n.substr(0, n.size() - 6));
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    return ids;
}

}  // namespace

std::wstring ExtStoreDir() { return JoinPath(ExtensionsDir(), L"store"); }

bool ExtStoreFetch(const ExtFile& fin, std::wstring& localPath, std::function<void(int, const std::wstring&)> progress, std::wstring& err) {
    err.clear(); localPath.clear();
    ExtFile f = fin; f.sha256 = Lower(f.sha256);
    if (!IsHex64(f.sha256)) { err = L"extension file: invalid sha256 (" + f.path + L")"; return false; }
    if (f.size > (ULONGLONG)512 * 1024 * 1024) { err = L"extension file too large: " + f.path; return false; }
    std::lock_guard<std::mutex> lk(StoreMutex());
    std::wstring obj = ObjectPath(f.sha256);
    if (ObjectValid(f.sha256, f.size)) {           // dedup: already in the store (any extension / any source)
        localPath = obj;
        LOGI(L"ExtStore: reuse %ls (%ls)", f.sha256.substr(0, 12).c_str(), f.path.c_str());
        return true;
    }
    if (f.url.rfind(L"https://", 0) != 0) { err = L"extension file: url must be https (" + f.path + L")"; return false; }
    if (!EnsureDir(JoinPath(ExtStoreDir(), f.sha256.substr(0, 2)))) { err = L"cannot create " + ExtStoreDir(); return false; }
    // 0.1.0 QA fix #1 (Claude): download under the real file name (TempDir()\ext\<sha12>\<name>) so the Download bar shows
    // "hashdb.tsv", not "<sha256>.part"; it is moved into the store only after the SHA-256 check.
    std::wstring base = f.path;
    size_t slash = base.find_last_of(L"/\\");
    if (slash != std::wstring::npos) base = base.substr(slash + 1);
    std::wstring tmpDir = JoinPath(JoinPath(TempDir(), L"ext"), f.sha256.substr(0, 12));
    if (!EnsureDir(tmpDir)) { err = L"cannot create " + tmpDir; return false; }
    std::wstring part = JoinPath(tmpDir, base);
    DeleteFileW(part.c_str());
    if (progress) progress(0, f.path);
    std::wstring derr;
    bool ok = HttpDownloadFile(f.url, part, derr, [&](ULONGLONG done, ULONGLONG total) {
        if (progress && total) progress((int)(done * 100 / total), f.path);
    });
    if (!ok) { DeleteFileW(part.c_str()); err = derr.empty() ? L"download failed: " + f.path : derr; return false; }
    std::wstring hex; ULONGLONG sz = 0;
    if (!HashFile(part, hex, &sz) || hex != f.sha256 || (f.size && sz != f.size)) {
        DeleteFileW(part.c_str());
        err = L"SHA-256 mismatch: " + f.path;
        LOGE(L"ExtStore: %ls expected %ls got %ls", f.path.c_str(), f.sha256.c_str(), hex.c_str());
        return false;
    }
    if (!MoveFileExW(part.c_str(), obj.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_COPY_ALLOWED)) { DeleteFileW(part.c_str()); err = L"cannot store " + f.path; return false; }
    RemoveDirectoryW(tmpDir.c_str());
    VerifiedSet().insert(f.sha256);
    localPath = obj;
    if (progress) progress(100, f.path);
    LOGI(L"ExtStore: stored %ls (%llu B) for %ls", f.sha256.substr(0, 12).c_str(), sz, f.path.c_str());
    return true;
}

bool ExtInstallFiles(const std::wstring& extId, const std::vector<ExtFile>& files, std::function<void(int, const std::wstring&)> progress, std::wstring& err) {
    err.clear();
    if (!SafeExtId(extId)) { err = L"invalid extension id"; return false; }
    if (files.size() > 512) { err = L"extension lists too many files"; return false; }
    std::vector<ExtFile> done; std::set<std::wstring> paths;
    for (size_t i = 0; i < files.size(); ++i) {
        ExtFile f = files[i]; f.sha256 = Lower(f.sha256);
        if (!SafeRelPath(f.path)) { err = L"extension file: unsafe path " + f.path; return false; }
        if (!paths.insert(Lower(f.path)).second) { err = L"extension file listed twice: " + f.path; return false; }
        std::wstring local;
        auto sub = [&](int pct, const std::wstring& name) {
            if (progress) progress((int)((i * 100 + pct) / files.size()), name);
        };
        if (!ExtStoreFetch(f, local, sub, err)) return false;
        if (!f.size) f.size = FileSizeOf(local);
        done.push_back(f);
    }
    if (!EnsureDir(ExtensionsDir()) || !WriteIndex(extId, done)) { err = L"cannot write " + IndexPath(extId); return false; }
    return true;
}

std::vector<ExtFile> ExtFilesOf(const std::wstring& extId) { return SafeExtId(extId) ? ReadIndex(extId) : std::vector<ExtFile>{}; }

std::wstring ExtFilePath(const std::wstring& extId, const std::wstring& relPath) {
    std::wstring want = Lower(relPath);
    for (auto& c : want) if (c == L'\\') c = L'/';
    for (auto& f : ExtFilesOf(extId)) {
        std::wstring p = Lower(f.path); for (auto& c : p) if (c == L'\\') c = L'/';
        if (p != want) continue;
        std::lock_guard<std::mutex> lk(StoreMutex());
        return ObjectValid(f.sha256, f.size) ? ObjectPath(f.sha256) : L"";
    }
    return L"";
}

std::wstring ExtFileByRole(const std::wstring& extId, const std::wstring& role) {
    for (auto& f : ExtFilesOf(extId)) if (_wcsicmp(f.role.c_str(), role.c_str()) == 0) return ExtFilePath(extId, f.path);
    return L"";
}

bool ExtReadText(const std::wstring& extId, const std::wstring& relPath, std::string& utf8) {
    utf8.clear();
    std::wstring p = ExtFilePath(extId, relPath);
    return !p.empty() && ReadFileBytes(p, utf8);
}

ExtStoreStats ExtStoreGetStats() {
    ExtStoreStats st;
    std::map<std::wstring, std::pair<ULONGLONG, int>> refs;    // sha -> (size, number of extensions)
    for (auto& id : IndexIds()) {
        std::set<std::wstring> mine;
        for (auto& f : ReadIndex(id)) {
            ++st.references;
            if (!mine.insert(f.sha256).second) { st.savedBytes += f.size; continue; }   // same bytes twice in one extension
            auto& r = refs[f.sha256]; r.first = f.size; r.second++;
        }
    }
    for (auto& kv : refs) {
        if (FileSizeOf(ObjectPath(kv.first)) == (ULONGLONG)-1) continue;
        ++st.objects; st.bytes += kv.second.first;
        if (kv.second.second > 1) { ++st.shared; st.savedBytes += kv.second.first * (ULONGLONG)(kv.second.second - 1); }
    }
    return st;
}

size_t ExtStoreGc() {
    std::lock_guard<std::mutex> lk(StoreMutex());
    std::set<std::wstring> live;
    for (auto& id : IndexIds()) for (auto& f : ReadIndex(id)) live.insert(f.sha256);
    size_t removed = 0;
    WIN32_FIND_DATAW d1; HANDLE h1 = FindFirstFileW(JoinPath(ExtStoreDir(), L"*").c_str(), &d1);
    if (h1 == INVALID_HANDLE_VALUE) return 0;
    do {
        std::wstring sub = d1.cFileName;
        if (!(d1.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || sub == L"." || sub == L"..") continue;
        std::wstring dir = JoinPath(ExtStoreDir(), sub);
        WIN32_FIND_DATAW d2; HANDLE h2 = FindFirstFileW(JoinPath(dir, L"*").c_str(), &d2);
        if (h2 == INVALID_HANDLE_VALUE) continue;
        do {
            std::wstring n = d2.cFileName;
            if (d2.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
            std::wstring sha = n.size() >= 64 ? n.substr(0, 64) : n;
            bool stalePart = n.size() > 64 && n.substr(64) == L".part";
            if (stalePart || !IsHex64(sha) || !live.count(sha)) {
                if (DeleteFileW(JoinPath(dir, n).c_str())) { ++removed; VerifiedSet().erase(sha); }
            }
        } while (FindNextFileW(h2, &d2));
        FindClose(h2);
        RemoveDirectoryW(dir.c_str());   // only succeeds when empty
    } while (FindNextFileW(h1, &d1));
    FindClose(h1);
    if (removed) LOGI(L"ExtStore GC: removed %zu objects", removed);
    return removed;
}

// Selftest: two fake extensions share one object (dedup), unsafe paths rejected, GC removes only unreferenced objects.
int SelftestExtStore(std::vector<std::wstring>& lines) {
    int fails = 0;
    auto check = [&](bool ok, const wchar_t* what) { lines.push_back(std::wstring(ok ? L"[PASS] " : L"[FAIL] ") + L"ExtStore: " + what); if (!ok) ++fails; };
    // Object = "yomi-store-test\n" placed directly in the store (no network in selftest).
    const std::string body = "yomi-store-test\n";
    std::wstring tmp = JoinPath(TempDir(), L"extstore_selftest.bin");
    EnsureDir(TempDir());
    WriteFileBytes(tmp, body);
    std::wstring sha; ULONGLONG sz = 0;
    check(HashFile(tmp, sha, &sz) && sz == body.size(), L"SHA-256 of test file");
    EnsureDir(JoinPath(ExtStoreDir(), sha.substr(0, 2)));
    MoveFileExW(tmp.c_str(), ObjectPath(sha).c_str(), MOVEFILE_REPLACE_EXISTING);
    ExtFile f; f.path = L"data/test.txt"; f.sha256 = sha; f.size = sz; f.role = L"doc"; f.url = L"https://invalid.invalid/never-downloaded";
    std::wstring err;
    check(ExtInstallFiles(L"zz-test-a", { f }, nullptr, err), L"install A reuses stored object (no download)");
    ExtFile f2 = f; f2.path = L"data/other-name.txt";
    check(ExtInstallFiles(L"zz-test-b", { f2 }, nullptr, err), L"install B with the same bytes reuses the object");
    ExtStoreStats st = ExtStoreGetStats();
    check(st.shared >= 1 && st.savedBytes >= sz, L"stats count the shared object + saved bytes");
    check(ExtFilePath(L"zz-test-a", L"DATA\\test.txt") == ObjectPath(sha), L"ExtFilePath (case/slash insensitive)");
    std::string txt; check(ExtReadText(L"zz-test-b", L"data/other-name.txt", txt) && txt == body, L"ExtReadText");
    ExtFile bad = f; bad.path = L"../evil.dll";
    check(!ExtInstallFiles(L"zz-test-c", { bad }, nullptr, err), L"rejects ../ path");
    ExtFile bad2 = f; bad2.sha256 = L"xyz";
    std::wstring lp; check(!ExtStoreFetch(bad2, lp, nullptr, err), L"rejects invalid sha256");
    ExtFile bad3 = f; bad3.sha256 = std::wstring(64, L'0'); bad3.url = L"http://example.com/x";
    check(!ExtStoreFetch(bad3, lp, nullptr, err), L"rejects non-https url");
    DeleteFileW(IndexPath(L"zz-test-a").c_str());
    check(ExtStoreGc() == 0 && PathExists(ObjectPath(sha)), L"GC keeps object still used by B");
    DeleteFileW(IndexPath(L"zz-test-b").c_str());
    check(ExtStoreGc() >= 1 && !PathExists(ObjectPath(sha)), L"GC removes unreferenced object");
    return fails;
}

}  // namespace yomi
