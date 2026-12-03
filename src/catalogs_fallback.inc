// Generated 03/12/2026 (fps) / 01/12/2026 (sources) from YomiHub-Project/Yomi-Game-Mod-FPS/fps.json and YomiHub-Project/Yomi-Game-Mode-Search/sources.json
// (compiled-in fallback; the app downloads the live catalogs at startup, catalogs.cpp). Regenerate when the repos change.
static const char kFpsCatalogFallback[] = R"YJ({
  "schema": 1,
  "updated": "2026-12-03",
  "repo": "YomiHub-Project/Yomi-Game-Mod-FPS",
  "unlockers": [
    {
      "id": "gi-native",
      "games": [
        "gi"
      ],
      "name": "Genshin FPS Unlocker (native)",
      "author": "xiaonian233",
      "repo": "xiaonian233/genshin-fps-unlock",
      "asset": "unlockfps.exe",
      "method": "native",
      "license": "MIT",
      "note": "The launcher bundles its own build; the upstream tool modifies the game's frame-rate value and may violate game terms. Requires elevation and an ANSI-compatible game path."
    },
    {
      "id": "gi-dotnet",
      "games": [
        "gi"
      ],
      "name": "Genshin FPS Unlocker (.NET)",
      "author": "34736384; package by SpectrumQT",
      "repo": "SpectrumQT/GI-FPS-Unlocker-Package",
      "asset": "GENSHIN-FPS-UNLOCK-PACKAGE",
      "upstream": "34736384/genshin-fps-unlock",
      "method": "dotnet",
      "license": "MIT",
      "note": "The package wraps unlockfps_nc.exe. Requires .NET Desktop Runtime; using an unlocker may violate game terms."
    },
    {
      "id": "honkai-registry",
      "games": [
        "hsr",
        "hi3"
      ],
      "name": "Honkai FPS graphics setting",
      "author": "TwintailTeam / KeqingUnlock",
      "repo": "TwintailTeam/KeqingUnlock",
      "asset": null,
      "method": "registry",
      "license": "GPL-3.0",
      "note": "Yomi implements the registry-based approach itself and backs up the original graphics value. A game update may change the setting; using it may violate game terms."
    }
  ],
  "excluded": [
    {
      "repo": "EightySixK/Arknights-Endfield-FPS-Unlocker",
      "reason": "Uses ace_inject; excluded because anti-cheat bypass or injection is outside project policy."
    }
  ],
  "games": {
    "gi": {
      "state": "unlocker",
      "vi": "Tích hợp sẵn: FPS Unlocker native (unlockfps.exe đi kèm) hoặc gói .NET của SpectrumQT (tải khi chọn).",
      "en": "Built in: native FPS Unlocker (bundled unlockfps.exe) or the SpectrumQT .NET package (downloaded on demand).",
      "unlocker": "gi-native,gi-dotnet"
    },
    "hsr": {
      "state": "unlocker",
      "vi": "Tích hợp sẵn: chỉnh giá trị đồ hoạ trong Registry (KeqingUnlock), có sao lưu.",
      "en": "Built in: registry graphics value (KeqingUnlock approach), backed up.",
      "unlocker": "honkai-registry"
    },
    "hi3": {
      "state": "unlocker",
      "vi": "Tích hợp sẵn: chỉnh giá trị đồ hoạ trong Registry (KeqingUnlock), có sao lưu.",
      "en": "Built in: registry graphics value (KeqingUnlock approach), backed up.",
      "unlocker": "honkai-registry"
    },
    "ef": {
      "state": "unsupported",
      "vi": "Không hỗ trợ: công cụ mở khoá hiện có phải tiêm vào tiến trình có anti-cheat ACE (ngoài chính sách dự án).",
      "en": "Not supported: the existing unlocker injects into an ACE anti-cheat protected process (outside project policy)."
    },
    "wuwa": {
      "state": "ingame",
      "vi": "Dùng tuỳ chọn khung hình trong cài đặt game; Yomi chưa tích hợp bộ mở khoá riêng.",
      "en": "Use the frame-rate option in the game settings; no separate unlocker integrated."
    },
    "zzz": {
      "state": "ingame",
      "vi": "Dùng tuỳ chọn khung hình trong cài đặt game; Yomi chưa tích hợp bộ mở khoá riêng.",
      "en": "Use the frame-rate option in the game settings; no separate unlocker integrated."
    },
    "tof": {
      "state": "ingame",
      "vi": "Dùng tuỳ chọn khung hình trong cài đặt game.",
      "en": "Use the frame-rate option in the game settings."
    },
    "ba": {
      "state": "ingame",
      "vi": "Dùng tuỳ chọn khung hình trong cài đặt game.",
      "en": "Use the frame-rate option in the game settings."
    },
    "pgr": {
      "state": "ingame",
      "vi": "Dùng tuỳ chọn khung hình trong cài đặt game.",
      "en": "Use the frame-rate option in the game settings."
    },
    "ag": {
      "state": "ingame",
      "vi": "Dùng tuỳ chọn khung hình trong cài đặt game.",
      "en": "Use the frame-rate option in the game settings."
    },
    "sds": {
      "state": "ingame",
      "vi": "Dùng tuỳ chọn khung hình trong cài đặt game.",
      "en": "Use the frame-rate option in the game settings."
    },
    "gta5": {
      "state": "ingame",
      "vi": "Không cần: dùng cài đặt đồ hoạ/V-Sync của game.",
      "en": "Not needed: use the game graphics / V-Sync settings."
    },
    "w3": {
      "state": "ingame",
      "vi": "Không cần: dùng cài đặt giới hạn khung hình của game.",
      "en": "Not needed: use the game frame-rate limit setting."
    },
    "lol": {
      "state": "ingame",
      "vi": "Không cần: dùng cài đặt giới hạn khung hình của client.",
      "en": "Not needed: use the client frame-rate cap setting."
    }
  }
})YJ";
static const char kSearchCatalogFallback[] = R"YJ({
  "schema": 1,
  "updated": "2026-12-01",
  "repo": "YomiHub-Project/Yomi-Game-Mode-Search",
  "sources": [
    {
      "id": "gamebanana", "name": "GameBanana", "url": "https://gamebanana.com/", "type": "api",
      "api": "https://gamebanana.com/apiv11/", "apiKeyRequired": false, "nsfw": true,
      "games": {"ag": 21772, "ba": 22951, "ef": 21842, "gi": 8552, "gta5": 4745, "hi3": 10349, "hsr": 18366, "pgr": 19942, "sds": 24456, "wuwa": 20357, "zzz": 19567}
    },
    {
      "id": "nexus", "name": "Nexus Mods", "url": "https://www.nexusmods.com/", "type": "api",
      "api": "https://api.nexusmods.com/v2/graphql", "apiKeyRequired": false, "nsfw": true,
      "note": "The launcher sends an API key if configured; downloads use the v1 API and may require a key/account.",
      "games": {"gi": "genshinimpact", "gta5": "gta5", "hsr": "honkaistarrail", "tof": "toweroffantasy", "wuwa": "wutheringwaves", "zzz": "zenlesszonezero", "w3": "witcher3"}
    },
    {"id": "moddb", "name": "ModDB", "url": "https://www.moddb.com/", "type": "web", "api": null, "apiKeyRequired": false, "nsfw": null, "games": {}},
    {"id": "curseforge", "name": "CurseForge", "url": "https://www.curseforge.com/", "type": "api", "api": "https://api.curseforge.com/v1/mods/search", "apiKeyRequired": true, "nsfw": null, "games": {}},
    {"id": "ayakamods", "name": "AyakaMods", "url": "https://ayakamods.com/", "type": "web", "api": null, "apiKeyRequired": false, "nsfw": true, "games": {}},
    {"id": "modrinth", "name": "Modrinth", "url": "https://modrinth.com/", "type": "api", "api": "https://api.modrinth.com/v2/search", "apiKeyRequired": false, "nsfw": null, "games": {}},
    {"id": "thunderstore", "name": "Thunderstore", "url": "https://thunderstore.io/", "type": "api", "api": "https://thunderstore.io/c/{community}/api/v1/package/", "apiKeyRequired": false, "nsfw": null, "games": {}},
    {"id": "steamworkshop", "name": "Steam Workshop", "url": "https://steamcommunity.com/workshop/", "type": "web", "api": null, "apiKeyRequired": false, "nsfw": null, "games": {}},
    {"id": "gta5mods", "name": "GTA5-Mods", "url": "https://www.gta5-mods.com/", "type": "web", "api": null, "apiKeyRequired": false, "nsfw": null, "games": {"gta5": "gta5mods"}},
    {"id": "modthesims", "name": "Mod The Sims", "url": "https://modthesims.info/", "type": "web", "api": null, "apiKeyRequired": false, "nsfw": null, "games": {}},
    {"id": "planetminecraft", "name": "Planet Minecraft", "url": "https://www.planetminecraft.com/", "type": "web", "api": null, "apiKeyRequired": false, "nsfw": null, "games": {}},
    {"id": "flightsimto", "name": "Flightsim.to", "url": "https://flightsim.to/", "type": "web", "api": null, "apiKeyRequired": false, "nsfw": null, "games": {}},
    {"id": "spacedock", "name": "SpaceDock", "url": "https://spacedock.info/", "type": "api", "api": "https://spacedock.info/api/search/mod", "apiKeyRequired": false, "nsfw": null, "games": {}},
    {"id": "modworkshop", "name": "ModWorkshop", "url": "https://modworkshop.net/", "type": "api", "api": "https://api.modworkshop.net/mods", "apiKeyRequired": false, "nsfw": null, "games": {}},
    {"id": "runeforge", "name": "RuneForge", "url": "https://www.runeforge.io/", "type": "web", "api": null, "apiKeyRequired": false, "nsfw": null, "games": {}}
  ]
}
)YJ";
