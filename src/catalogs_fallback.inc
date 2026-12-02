// Generated 01/12/2026 from YomiHub-Project/Yomi-Game-Mod-FPS/fps.json and YomiHub-Project/Yomi-Game-Mode-Search/sources.json
// (compiled-in fallback; the app downloads the live catalogs at startup, catalogs.cpp). Regenerate when the repos change.
static const char kFpsCatalogFallback[] = R"YJ({
  "schema": 1,
  "updated": "2026-12-01",
  "repo": "YomiHub-Project/Yomi-Game-Mod-FPS",
  "unlockers": [
    {
      "id": "gi-native",
      "games": ["gi"],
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
      "games": ["gi"],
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
      "games": ["hsr", "hi3"],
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
  ]
}
)YJ";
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
