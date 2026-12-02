package com.yomiproject.gamemodlauncher.data

enum class ModSource(
    val key: String,
    val displayName: String,
    val homeUrl: String,
    val hasApi: Boolean,
    val requiresApiKey: Boolean = false,
    val nsfwOnly: Boolean = false
) {
    GAMEBANANA("gamebanana", "GameBanana", "https://gamebanana.com/", true),
    NEXUS("nexus", "Nexus Mods", "https://www.nexusmods.com/", true, requiresApiKey = true),
    MODDB("moddb", "ModDB", "https://www.moddb.com/", false),
    CURSEFORGE("curseforge", "CurseForge", "https://www.curseforge.com/", true, requiresApiKey = true),
    AYAKAMODS("ayakamods", "AyakaMods", "https://ayakamods.com/", false, nsfwOnly = true),
    MODRINTH("modrinth", "Modrinth", "https://modrinth.com/", true),
    THUNDERSTORE("thunderstore", "Thunderstore", "https://thunderstore.io/", true),
    STEAM_WORKSHOP("steamworkshop", "Steam Workshop", "https://steamcommunity.com/workshop/", false),
    GTA5_MODS("gta5mods", "GTA5-Mods", "https://www.gta5-mods.com/", false),
    MOD_THE_SIMS("modthesims", "Mod The Sims", "https://modthesims.info/", false),
    PLANET_MINECRAFT("planetminecraft", "Planet Minecraft", "https://www.planetminecraft.com/", false),
    FLIGHTSIM_TO("flightsimto", "Flightsim.to", "https://flightsim.to/", false),
    SPACEDOCK("spacedock", "SpaceDock", "https://spacedock.info/", true),
    MODWORKSHOP("modworkshop", "ModWorkshop", "https://modworkshop.net/", true),
    RUNEFORGE("runeforge", "RuneForge", "https://www.runeforge.io/", false)
}

data class ExtensionSearchConfig(
    val gameBananaId: Long = 0,
    val nexusDomain: String = "",
    val curseforgeId: Long = 0,
    val modrinthQuery: String = "",
    val thunderstoreCommunity: String = "",
    val steamWorkshopAppId: Long = 0,
    val webSources: List<String> = emptyList()
)

data class ExtensionDef(
    val id: String,
    val version: String,
    val nameVi: String,
    val nameEn: String,
    val descVi: String = "",
    val descEn: String = "",
    val repo: String = "",
    val manifestUrl: String = "",
    val iconUrl: String = "",
    val modType: String = "3dmigoto", // "3dmigoto" | "asset" | "tool" | "folder"
    val importer: String = "",
    val accentHex: String = "#5B8DEF",
    val pakSubdir: String = "",
    val assetRoot: String = "",
    val contentNoteVi: String = "",
    val contentNoteEn: String = "",
    val singlePlayerOnly: Boolean = false,
    val fomod: Boolean = false,
    val nsfw: Boolean = false,
    val search: ExtensionSearchConfig = ExtensionSearchConfig()
)

data class ExtensionCatalogEntry(
    val id: String,
    val repo: String,
    val version: String,
    val nameVi: String,
    val nameEn: String,
    val descVi: String = "",
    val descEn: String = "",
    val iconUrl: String = "",
    val manifestUrl: String = "",
    val nsfw: Boolean = false,
    val contentNoteVi: String = "",
    val contentNoteEn: String = "",
    val sourceRepoUrl: String = ""
)

data class ModItem(
    val folderName: String,
    val displayName: String,
    val path: String,
    val enabled: Boolean,
    val iniCount: Int,
    val fileCount: Int,
    val sizeBytes: Long,
    val keysSummary: String = "",
    val groupName: String = "",
    val sourceUrl: String = "",
    val downloadPageUrl: String = "",
    val sourceModId: String = "",
    val previewPath: String? = null,
    val hasUpdate: Boolean = false
)

data class ModSearchItem(
    val source: ModSource,
    val id: String,
    val name: String,
    val author: String = "",
    val summary: String = "",
    val category: String = "",
    val url: String = "",
    val thumbUrl: String = "",
    val downloads: Long = 0,
    val likes: Long = 0,
    val views: Long = 0,
    val nsfw: Boolean = false
)

data class ModSearchFile(
    val name: String,
    val url: String,
    val sizeBytes: Long = 0
)

data class ModDetail(
    val item: ModSearchItem,
    val title: String,
    val author: String,
    val description: String,
    val license: String = "",
    val updated: String = "",
    val category: String = "",
    val url: String = "",
    val images: List<String> = emptyList(),
    val files: List<ModSearchFile> = emptyList()
)

enum class DownloadStatus {
    QUEUED, RUNNING, PAUSED, COMPLETED, FAILED, CANCELLED
}

data class DownloadTask(
    val id: String,
    val fileName: String,
    val url: String,
    val modPageUrl: String,
    val gameId: String,
    val modId: String = "",
    val sourceKey: String = "",
    val bytesDownloaded: Long = 0L,
    val totalBytes: Long = -1L,
    val speedBytesPerSec: Long = 0L,
    val status: DownloadStatus = DownloadStatus.QUEUED,
    val error: String? = null,
    val installToModLibrary: Boolean = true,
    val localDestPath: String = ""
)

data class PresetItem(
    val name: String,
    val modNames: List<String>
)

data class CreditEntry(
    val group: String,
    val project: String,
    val author: String,
    val url: String,
    val license: String,
    val status: String,
    val noteVi: String,
    val noteEn: String
)

data class ReleaseInfo(
    val tag: String,
    val version: String,
    val htmlUrl: String,
    val notes: String,
    val apkUrl: String?,
    val apkName: String?,
    val apkSize: Long = 0L
)
