// games.cpp - game lookup + runtime icons (owner: Claude). Each game is fully separated: own importer folder, mods, presets, accent.
#include "core.h"
#include <algorithm>
#include <ole2.h>
namespace Gdiplus { using std::min; using std::max; }   // gdiplus.h needs min/max (NOMINMAX is defined)
#include <gdiplus.h>

namespace yomi {

// 0.0.2: Games() lives in extensions.cpp (each game is an installable extension; official ones are built in).

const GameDef* FindGame(const std::wstring& id) {
    for (const auto& g : Games())
        if (id == g.id) return &g;
    return nullptr;
}

// Game icons are read from the game executable the user installed (like Explorer does) so the app
// never ships third-party logos. 0.0.4: a user-chosen image (Settings on the game page) wins; with no icon at all the
// UI draws a letter badge (GameInitials) on the game's accent colour. Cache key = id + source path + size.
static std::map<std::wstring, HICON>& IconCache() { static std::map<std::wstring, HICON> c; return c; }

void ClearGameIconCache() {
    for (auto& kv : IconCache()) if (kv.second) DestroyIcon(kv.second);
    IconCache().clear();
}

// .ico -> LoadImageW; .png/.jpg/.bmp -> GDI+ (already started by ui.cpp) scaled to size x size, keeping aspect ratio.
static HICON LoadImageIcon(const std::wstring& path, int size) {
    std::wstring ext = path.size() > 4 ? path.substr(path.size() - 4) : L"";
    for (auto& c : ext) c = (wchar_t)towlower(c);
    if (ext == L".ico")
        return (HICON)LoadImageW(nullptr, path.c_str(), IMAGE_ICON, size, size, LR_LOADFROMFILE);
    Gdiplus::Bitmap src(path.c_str());
    if (src.GetLastStatus() != Gdiplus::Ok || src.GetWidth() == 0 || src.GetHeight() == 0) return nullptr;
    Gdiplus::Bitmap dst(size, size, PixelFormat32bppARGB);
    {
        Gdiplus::Graphics gr(&dst);
        gr.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
        gr.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHighQuality);
        gr.Clear(Gdiplus::Color(0, 0, 0, 0));
        double k = std::min((double)size / src.GetWidth(), (double)size / src.GetHeight());
        int w = std::max(1, (int)(src.GetWidth() * k)), h = std::max(1, (int)(src.GetHeight() * k));
        gr.DrawImage(&src, (size - w) / 2, (size - h) / 2, w, h);
    }
    HICON icon = nullptr;
    return dst.GetHICON(&icon) == Gdiplus::Ok ? icon : nullptr;
}

HICON GameIcon(const GameDef& g, int size) {
    // 0.0.5 order: user's custom image -> extension logo (DataDir()\Icons\ext\<id>.png, downloaded from the manifest "icon"
    // when the extension was installed) -> icon of the user's game exe -> nullptr (UI draws GameInitials badge).
    const GameState* st = nullptr;
    auto it = Cfg().games.find(g.id);
    if (it != Cfg().games.end()) st = &it->second;
    bool custom = st && !st->customIcon.empty() && PathExists(st->customIcon);
    std::wstring extIcon = ExtensionIconPath(g.id);
    std::wstring srcPath = custom ? st->customIcon : !extIcon.empty() ? extIcon : (st ? st->exePath : L"");
    if (srcPath.empty() || !PathExists(srcPath)) return nullptr;
    // 0.0.5 QA fix #8: key includes the file time, so a logo downloaded/replaced by a worker thread is picked up without
    // clearing the cache from that thread.
    WIN32_FILE_ATTRIBUTE_DATA fa{};
    GetFileAttributesExW(srcPath.c_str(), GetFileExInfoStandard, &fa);
    std::wstring key = std::wstring(g.id) + L"|" + srcPath + L"|" + std::to_wstring(size) + L"|" +
                       std::to_wstring(fa.ftLastWriteTime.dwLowDateTime) + L"|" + std::to_wstring(fa.nFileSizeLow);
    auto c = IconCache().find(key);
    if (c != IconCache().end()) return c->second;
    HICON icon = nullptr;
    if (custom) {
        icon = LoadImageIcon(srcPath, size);
        if (!icon) LOGW(L"Custom icon of %ls could not be loaded: %ls", g.id, srcPath.c_str());
    }
    if (!icon && !extIcon.empty()) {
        icon = LoadImageIcon(extIcon, size);
        if (!icon) LOGW(L"Extension icon of %ls could not be loaded: %ls", g.id, extIcon.c_str());
    }
    if (!icon && st && !st->exePath.empty() && PathExists(st->exePath)) {
        UINT id = 0;
        if (PrivateExtractIconsW(st->exePath.c_str(), 0, size, size, &icon, &id, 1, LR_DEFAULTCOLOR) != 1 || !icon) {
            HICON large = nullptr;
            if (ExtractIconExW(st->exePath.c_str(), 0, &large, nullptr, 1) == 1) icon = large;
        }
    }
    if (icon) LOGI(L"Game icon for %ls loaded from %ls", g.id, srcPath.c_str());
    IconCache()[key] = icon;
    return icon;
}

// ---- 0.0.5 GTA V helpers
bool GtaScriptHookInstalled(const GameDef& g) {
    auto it = Cfg().games.find(g.id);
    if (it == Cfg().games.end() || it->second.exePath.empty()) return false;
    std::wstring dir = ParentOf(it->second.exePath);
    return PathExists(JoinPath(dir, L"ScriptHookV.dll")) && PathExists(JoinPath(dir, L"dinput8.dll"));
}
std::wstring EffectiveLaunchArgs(const GameDef& g) {
    auto it = Cfg().games.find(g.id);
    if (it != Cfg().games.end() && !it->second.launchArgs.empty()) return it->second.launchArgs;
    return g.defaultLaunchArgs ? g.defaultLaunchArgs : L"";
}

std::wstring GameInitials(const GameDef& g) {
    static const std::pair<const wchar_t*, const wchar_t*> known[] = {
        { L"gi", L"GI" }, { L"hi3", L"HI3" }, { L"hsr", L"HSR" }, { L"wuwa", L"WW" }, { L"zzz", L"ZZZ" }, { L"ef", L"AE" },
        { L"tof", L"ToF" }, { L"ba", L"BA" }, { L"pgr", L"PGR" }, { L"ag", L"AG" }, { L"sds", L"7DS" }, { L"gta5", L"GTA" } };
    for (auto& k : known) if (IEquals(g.id, k.first)) return k.second;
    std::wstring out;                       // other extensions: first letter of up to 3 words of the English name
    bool start = true;
    for (const wchar_t* p = g.nameEn ? g.nameEn : g.id; *p && out.size() < 3; ++p) {
        if (iswalnum(*p)) { if (start) out += (wchar_t)towupper(*p); start = false; }
        else start = true;
    }
    return out.empty() ? std::wstring(L"?") : out;
}

bool SetCustomGameIcon(const GameDef& g, const std::wstring& imagePath, std::wstring& err) {
    GameState& st = StateOf(g);
    std::wstring dir = JoinPath(DataDir(), L"Icons");
    if (imagePath.empty()) {                                   // reset
        if (!st.customIcon.empty() && IStartsWith(st.customIcon, dir)) DeleteFileW(st.customIcon.c_str());
        st.customIcon.clear();
        SaveConfig();
        ClearGameIconCache();
        LOGI(L"Custom icon of %ls removed", g.id);
        return true;
    }
    size_t dot = imagePath.find_last_of(L'.');
    std::wstring ext = dot == std::wstring::npos ? L"" : imagePath.substr(dot);
    for (auto& c : ext) c = (wchar_t)towlower(c);
    if (ext != L".ico" && ext != L".png" && ext != L".jpg" && ext != L".jpeg" && ext != L".bmp") {
        err = TT("icon.bad_type", L"Chỉ hỗ trợ ảnh .ico, .png, .jpg, .bmp.", L"Only .ico, .png, .jpg and .bmp images are supported.");
        return false;
    }
    WIN32_FILE_ATTRIBUTE_DATA fa{};
    if (!GetFileAttributesExW(imagePath.c_str(), GetFileExInfoStandard, &fa) || (fa.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) ||
        fa.nFileSizeHigh || fa.nFileSizeLow > 5u * 1024 * 1024) {
        err = TT("icon.too_big", L"Không đọc được ảnh hoặc ảnh lớn hơn 5 MB.", L"The image cannot be read or is larger than 5 MB.");
        return false;
    }
    HICON test = LoadImageIcon(imagePath, 32);
    if (!test) {
        err = TT("icon.invalid", L"Tệp ảnh không hợp lệ.", L"The image file is not valid.");
        LOGW(L"SetCustomGameIcon(%ls): cannot decode %ls", g.id, imagePath.c_str());
        return false;
    }
    DestroyIcon(test);
    EnsureDir(dir);
    // remove an older icon of this game with another extension, then copy (the user's file may move later)
    const wchar_t* exts[] = { L".ico", L".png", L".jpg", L".jpeg", L".bmp" };
    for (auto e : exts) { std::wstring old = JoinPath(dir, std::wstring(g.id) + e); if (!IEquals(old, imagePath)) DeleteFileW(old.c_str()); }
    std::wstring dst = JoinPath(dir, std::wstring(g.id) + ext);
    if (!IEquals(dst, imagePath) && !CopyFileReplace(imagePath, dst)) {
        err = TT("icon.copy_failed", L"Không sao chép được ảnh vào thư mục dữ liệu.", L"Could not copy the image into the data folder.");
        LOGE(L"SetCustomGameIcon(%ls): copy %ls -> %ls failed (%lu)", g.id, imagePath.c_str(), dst.c_str(), GetLastError());
        return false;
    }
    st.customIcon = dst;
    SaveConfig();
    ClearGameIconCache();
    LOGI(L"Custom icon of %ls set: %ls", g.id, dst.c_str());
    return true;
}

} // namespace yomi
