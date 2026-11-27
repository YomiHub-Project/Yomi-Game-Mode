// games.cpp - game table (owner: Claude). Each game is fully separated: own importer folder, mods, presets, accent.
#include "core.h"

namespace yomi {

const std::vector<GameDef>& Games() {
    static const std::vector<GameDef> games = {
        { L"gi",   L"Genshin Impact",       L"Genshin Impact",       L"GIMI",     L"SilentNightSound", L"GIMI-Package",
          L"GIMI-PACKAGE", L"GenshinImpact.exe|YuanShen.exe", L"GenshinImpact.exe",
          L"Genshin Impact Game|Genshin Impact|GenshinImpact", InjectMode::Hook,   RGB(0xE8, 0xB0, 0x4B), true },
        { L"hi3",  L"Honkai Impact 3rd",    L"Honkai Impact 3rd",    L"HIMI",     L"leotorrez",        L"HIMI-Package",
          L"HIMI-PACKAGE", L"BH3.exe", L"BH3.exe",
          L"Honkai Impact 3rd game|Honkai Impact 3rd|Honkai Impact 3", InjectMode::Hook, RGB(0xE5, 0x52, 0x7A), true },
        { L"hsr",  L"Honkai: Star Rail",    L"Honkai: Star Rail",    L"SRMI",     L"SpectrumQT",       L"SRMI-Package",
          L"SRMI", L"StarRail.exe", L"StarRail.exe",
          L"Star Rail Games|Star Rail|Honkai Star Rail|StarRail", InjectMode::Hook, RGB(0x8B, 0x6C, 0xF0), true },
        { L"wuwa", L"Wuthering Waves",      L"Wuthering Waves",      L"WWMI",     L"SpectrumQT",       L"WWMI-Package",
          L"WWMI-PACKAGE", L"Wuthering Waves.exe|Client-Win64-Shipping.exe", L"Client-Win64-Shipping.exe",
          L"Wuthering Waves Game|Wuthering Waves|WutheringWaves", InjectMode::Direct, RGB(0x2F, 0xB5, 0xA3), true },
        { L"zzz",  L"Zenless Zone Zero",    L"Zenless Zone Zero",    L"ZZMI",     L"leotorrez",        L"ZZMI-Package",
          L"ZZMI-PACKAGE", L"ZenlessZoneZero.exe|ZenlessZoneZeroBeta.exe", L"ZenlessZoneZero.exe",
          L"ZenlessZoneZero Game|Zenless Zone Zero|ZenlessZoneZero", InjectMode::Hook, RGB(0xF2, 0xC2, 0x00), true },
        { L"ef",   L"Arknights: Endfield",  L"Arknights: Endfield",  L"EFMI",     L"SpectrumQT",       L"EFMI-Package",
          L"EFMI-PACKAGE", L"Endfield.exe", L"Endfield.exe",
          L"EndField Game|Arknights Endfield|Endfield", InjectMode::Direct, RGB(0xF0, 0x6A, 0x2C), true },
        { L"tof",  L"Tower of Fantasy",     L"Tower of Fantasy",     L"3DMIGOTO", L"bo3b",             L"3Dmigoto",
          L"3Dmigoto-", L"QRSL.exe", L"QRSL.exe",
          L"Tower of Fantasy|Tower Of Fantasy|ToF", InjectMode::CbtLoader, RGB(0x3D, 0x8B, 0xE8), false },
    };
    return games;
}

const GameDef* FindGame(const std::wstring& id) {
    for (const auto& g : Games())
        if (id == g.id) return &g;
    return nullptr;
}

// Game icons are read from the game executable the user installed (like Explorer does) so the app
// never ships third-party logos. Cache key = id + exe path + size.
HICON GameIcon(const GameDef& g, int size) {
    static std::map<std::wstring, HICON> cache;
    auto it = Cfg().games.find(g.id);
    if (it == Cfg().games.end() || it->second.exePath.empty() || !PathExists(it->second.exePath)) return nullptr;
    std::wstring key = std::wstring(g.id) + L"|" + it->second.exePath + L"|" + std::to_wstring(size);
    auto c = cache.find(key);
    if (c != cache.end()) return c->second;
    HICON icon = nullptr;
    UINT id = 0;
    if (PrivateExtractIconsW(it->second.exePath.c_str(), 0, size, size, &icon, &id, 1, LR_DEFAULTCOLOR) != 1 || !icon) {
        HICON large = nullptr;
        if (ExtractIconExW(it->second.exePath.c_str(), 0, &large, nullptr, 1) == 1) icon = large;
    }
    if (icon) LOGI(L"Game icon loaded from %ls", it->second.exePath.c_str());
    cache[key] = icon;
    return icon;
}

} // namespace yomi
