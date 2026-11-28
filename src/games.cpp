// games.cpp - game lookup + runtime icons (owner: Claude). Each game is fully separated: own importer folder, mods, presets, accent.
#include "core.h"

namespace yomi {

// 0.0.2: Games() lives in extensions.cpp (each game is an installable extension; official ones are built in).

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
