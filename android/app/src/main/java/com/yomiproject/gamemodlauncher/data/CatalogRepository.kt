package com.yomiproject.gamemodlauncher.data

import android.content.Context
import com.yomiproject.gamemodlauncher.core.AppLogger
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow
import kotlinx.coroutines.withContext
import org.json.JSONObject
import java.io.File
import java.util.Locale
import java.util.concurrent.ConcurrentHashMap

enum class CatalogOrigin(val key: String) {
    ONLINE("online"),
    CACHE("cache"),
    BUNDLED("bundled")
}

data class FpsUnlockerEntry(
    val id: String,
    val games: List<String>,
    val name: String,
    val author: String,
    val repo: String,
    val asset: String?,
    val method: String,
    val license: String,
    val note: String
)

data class SearchSourceCatalogEntry(
    val id: String,
    val name: String,
    val url: String,
    val type: String,
    val api: String?,
    val apiKeyRequired: Boolean,
    val nsfw: Boolean?,
    val games: Map<String, String>
)

data class ExternalToolEntry(
    val id: String,
    val games: List<String>,
    val nameVi: String,
    val nameEn: String,
    val author: String,
    val source: String,
    val license: String,
    val url: String,
    val sha256: String,
    val exe: String,
    val noteVi: String,
    val noteEn: String
)

data class ImporterPackageDef(
    val owner: String,
    val repo: String,
    val asset: String
)

data class ImporterCatalogEntry(
    val id: String,
    val name: String,
    val games: List<String>,
    val pkg: ImporterPackageDef,
    val xxmiLibs: Boolean,
    val inject: String,
    val author: String,
    val license: String,
    val homepage: String
)

data class XxmiLibsInfo(
    val owner: String,
    val repo: String,
    val asset: String,
    val author: String,
    val license: String,
    val homepage: String
)

data class CatalogSnapshot(
    val origin: CatalogOrigin = CatalogOrigin.BUNDLED,
    val fpsOrigin: CatalogOrigin = CatalogOrigin.BUNDLED,
    val sourcesOrigin: CatalogOrigin = CatalogOrigin.BUNDLED,
    val toolsOrigin: CatalogOrigin = CatalogOrigin.BUNDLED,
    val importersOrigin: CatalogOrigin = CatalogOrigin.BUNDLED,
    val fpsUnlockers: List<FpsUnlockerEntry> = emptyList(),
    val sources: List<SearchSourceCatalogEntry> = emptyList(),
    val tools: List<ExternalToolEntry> = emptyList(),
    val importers: List<ImporterCatalogEntry> = emptyList(),
    val xxmiLibs: XxmiLibsInfo? = null,
    val lastUpdatedMs: Long = 0L
)

object CatalogRepository {
    const val FPS_URL = "https://raw.githubusercontent.com/YomiHub-Project/Yomi-Game-Mod-FPS/main/fps.json"
    const val SOURCES_URL = "https://raw.githubusercontent.com/YomiHub-Project/Yomi-Game-Mode-Search/main/sources.json"
    const val TOOLS_URL = "https://raw.githubusercontent.com/YomiHub-Project/Yomi-Game-Mod-Fix/main/tools.json"
    const val IMPORTERS_URL = "https://raw.githubusercontent.com/YomiHub-Project/Yomi-Game-Mod-Model-Importer/main/importers.json"
    const val HASHDB_BASE_URL = "https://yomihub-project.github.io/Yomi-Website/game-mod/hashdb/"

    private const val FILE_FPS = "fps.json"
    private const val FILE_SOURCES = "sources.json"
    private const val FILE_TOOLS = "tools.json"
    private const val FILE_IMPORTERS = "importers.json"

    private val _snapshot = MutableStateFlow(CatalogSnapshot())
    val snapshot: StateFlow<CatalogSnapshot> = _snapshot.asStateFlow()

    private val hashDbCache = ConcurrentHashMap<String, Map<String, String>>()

    fun init(context: Context) {
        val dir = catalogsDir(context)
        val (fpsRaw, fpsOrig) = loadLocalOrAsset(context, dir, FILE_FPS)
        val (srcRaw, srcOrig) = loadLocalOrAsset(context, dir, FILE_SOURCES)
        val (toolsRaw, toolsOrig) = loadLocalOrAsset(context, dir, FILE_TOOLS)
        val (impRaw, impOrig) = loadLocalOrAsset(context, dir, FILE_IMPORTERS)

        val fpsList = fpsRaw?.let { runCatching { parseFpsJson(it) }.getOrNull() }.orEmpty()
        val srcList = srcRaw?.let { runCatching { parseSourcesJson(it) }.getOrNull() }.orEmpty()
        val toolsList = toolsRaw?.let { runCatching { parseToolsJson(it) }.getOrNull() }.orEmpty()
        val (impList, xxmi) = impRaw?.let { runCatching { parseImportersJson(it) }.getOrNull() }
            ?: (emptyList<ImporterCatalogEntry>() to null)

        val overall = computeOverallOrigin(fpsOrig, srcOrig, toolsOrig, impOrig)
        _snapshot.value = CatalogSnapshot(
            origin = overall,
            fpsOrigin = fpsOrig,
            sourcesOrigin = srcOrig,
            toolsOrigin = toolsOrig,
            importersOrigin = impOrig,
            fpsUnlockers = fpsList,
            sources = srcList,
            tools = toolsList,
            importers = impList,
            xxmiLibs = xxmi,
            lastUpdatedMs = System.currentTimeMillis()
        )
    }

    suspend fun refreshAll(context: Context) = withContext(Dispatchers.IO) {
        val dir = catalogsDir(context)
        val cur = _snapshot.value

        val fpsRes = fetchAndCache(dir, FILE_FPS, FPS_URL) { parseFpsJson(it) }
        val srcRes = fetchAndCache(dir, FILE_SOURCES, SOURCES_URL) { parseSourcesJson(it) }
        val toolsRes = fetchAndCache(dir, FILE_TOOLS, TOOLS_URL) { parseToolsJson(it) }
        val impRes = fetchAndCache(dir, FILE_IMPORTERS, IMPORTERS_URL) { parseImportersJson(it) }

        val fpsList = fpsRes ?: cur.fpsUnlockers
        val fpsOrig = if (fpsRes != null) CatalogOrigin.ONLINE else cur.fpsOrigin

        val srcList = srcRes ?: cur.sources
        val srcOrig = if (srcRes != null) CatalogOrigin.ONLINE else cur.sourcesOrigin

        val toolsList = toolsRes ?: cur.tools
        val toolsOrig = if (toolsRes != null) CatalogOrigin.ONLINE else cur.toolsOrigin

        val impList = impRes?.first ?: cur.importers
        val xxmi = impRes?.second ?: cur.xxmiLibs
        val impOrig = if (impRes != null) CatalogOrigin.ONLINE else cur.importersOrigin

        _snapshot.value = CatalogSnapshot(
            origin = computeOverallOrigin(fpsOrig, srcOrig, toolsOrig, impOrig),
            fpsOrigin = fpsOrig,
            sourcesOrigin = srcOrig,
            toolsOrigin = toolsOrig,
            importersOrigin = impOrig,
            fpsUnlockers = fpsList,
            sources = srcList,
            tools = toolsList,
            importers = impList,
            xxmiLibs = xxmi,
            lastUpdatedMs = System.currentTimeMillis()
        )
    }

    suspend fun fetchHashDb(context: Context, gameId: String): Map<String, String> = withContext(Dispatchers.IO) {
        val cleanId = gameId.trim().lowercase(Locale.ROOT)
        if (cleanId.isEmpty()) return@withContext emptyMap()
        val url = "$HASHDB_BASE_URL$cleanId.tsv"
        val raw = HttpClientProvider.getText(url)
        if (raw.contains("<html", ignoreCase = true) || raw.contains("<!DOCTYPE", ignoreCase = true)) {
            throw IllegalStateException("Invalid hashdb response for $cleanId")
        }
        val parsed = parseHashDbTsv(raw)
        if (parsed.isEmpty()) {
            throw IllegalStateException("Empty hashdb for $cleanId")
        }
        val dir = catalogsDir(context)
        val outFile = File(dir, "hashdb_$cleanId.tsv")
        val tmpFile = File(dir, "hashdb_$cleanId.tsv.part")
        tmpFile.writeText(raw, Charsets.UTF_8)
        if (outFile.exists()) outFile.delete()
        if (!tmpFile.renameTo(outFile)) {
            tmpFile.copyTo(outFile, overwrite = true)
            tmpFile.delete()
        }
        hashDbCache[cleanId] = parsed
        AppLogger.info("Fetched hashdb for $cleanId (${parsed.size} hashes)")
        parsed
    }

    fun getCachedHashDb(context: Context, gameId: String): Map<String, String> {
        val cleanId = gameId.trim().lowercase(Locale.ROOT)
        if (cleanId.isEmpty()) return emptyMap()
        hashDbCache[cleanId]?.let { return it }
        val file = File(catalogsDir(context), "hashdb_$cleanId.tsv")
        if (!file.isFile) return emptyMap()
        val parsed = runCatching {
            parseHashDbTsv(file.readText(Charsets.UTF_8))
        }.getOrElse { emptyMap() }
        if (parsed.isNotEmpty()) {
            hashDbCache[cleanId] = parsed
        }
        return parsed
    }

    fun searchOverridesFor(sourceId: String, gameId: String): String? {
        val srcKey = sourceId.trim().lowercase(Locale.ROOT)
        val gKey = gameId.trim().lowercase(Locale.ROOT)
        if (srcKey.isEmpty() || gKey.isEmpty()) return null
        val src = _snapshot.value.sources.firstOrNull { it.id.equals(srcKey, ignoreCase = true) } ?: return null
        return src.games[gKey]
    }

    fun gameBananaIdFor(gameId: String): Long {
        return searchOverridesFor("gamebanana", gameId)?.toLongOrNull() ?: 0L
    }

    fun nexusDomainFor(gameId: String): String {
        return searchOverridesFor("nexus", gameId).orEmpty()
    }

    fun toolsForGame(gameId: String): List<ExternalToolEntry> {
        val gKey = gameId.trim().lowercase(Locale.ROOT)
        if (gKey.isEmpty()) return emptyList()
        return _snapshot.value.tools.filter { entry ->
            entry.games.any { it.equals(gKey, ignoreCase = true) }
        }
    }

    fun importerFor(importerId: String): ImporterCatalogEntry? {
        val key = importerId.trim()
        if (key.isEmpty()) return null
        val list = _snapshot.value.importers
        return list.firstOrNull { it.id.equals(key, ignoreCase = true) }
            ?: list.firstOrNull { entry -> entry.games.any { it.equals(key, ignoreCase = true) } }
    }

    fun xxmiLibsInfo(): XxmiLibsInfo? = _snapshot.value.xxmiLibs

    private fun catalogsDir(context: Context): File {
        return File(context.filesDir, "catalogs").apply { if (!exists()) mkdirs() }
    }

    private fun loadLocalOrAsset(
        context: Context,
        dir: File,
        fileName: String
    ): Pair<String?, CatalogOrigin> {
        val cached = File(dir, fileName)
        if (cached.isFile && cached.length() > 0L) {
            val text = runCatching { cached.readText(Charsets.UTF_8) }.getOrNull()
            if (!text.isNullOrBlank()) {
                return text to CatalogOrigin.CACHE
            }
        }
        val bundled = runCatching {
            context.assets.open("catalogs/$fileName").bufferedReader(Charsets.UTF_8).use { it.readText() }
        }.getOrNull()
        return bundled to CatalogOrigin.BUNDLED
    }

    private fun <T> fetchAndCache(
        dir: File,
        fileName: String,
        url: String,
        parser: (String) -> T
    ): T? {
        return runCatching {
            val raw = HttpClientProvider.getText(url)
            val parsed = parser(raw)
            val target = File(dir, fileName)
            val tmp = File(dir, "$fileName.part")
            tmp.writeText(raw, Charsets.UTF_8)
            if (target.exists()) target.delete()
            if (!tmp.renameTo(target)) {
                tmp.copyTo(target, overwrite = true)
                tmp.delete()
            }
            parsed
        }.onFailure {
            AppLogger.warn("Catalog refresh failed ($fileName): ${it.message}")
        }.getOrNull()
    }

    private fun computeOverallOrigin(
        a: CatalogOrigin,
        b: CatalogOrigin,
        c: CatalogOrigin,
        d: CatalogOrigin
    ): CatalogOrigin {
        val all = listOf(a, b, c, d)
        return when {
            all.any { it == CatalogOrigin.ONLINE } -> CatalogOrigin.ONLINE
            all.all { it == CatalogOrigin.CACHE } -> CatalogOrigin.CACHE
            else -> CatalogOrigin.BUNDLED
        }
    }

    internal fun parseHashDbTsv(raw: String): Map<String, String> {
        val map = LinkedHashMap<String, String>()
        val skinFallback = LinkedHashMap<String, String>()
        raw.lineSequence().forEach { line ->
            val trimmed = line.trim()
            if (trimmed.isEmpty() || trimmed.startsWith("#")) return@forEach
            val parts = trimmed.split('\t')
            if (parts.size < 2) return@forEach
            val hash = parts[0].trim().lowercase(Locale.ROOT)
            val name = parts[1].trim()
            val kind = if (parts.size >= 3) parts[2].trim().lowercase(Locale.ROOT) else "char"
            if (hash.isEmpty() || name.isEmpty()) return@forEach
            if (hash == "hash" && (name.equals("name", true) || name.equals("character", true))) return@forEach
            if (kind == "char" || kind.isEmpty()) {
                if (!map.containsKey(hash)) map[hash] = name // API 23: no putIfAbsent
            } else {
                if (!skinFallback.containsKey(hash)) skinFallback[hash] = name
            }
        }
        for ((k, v) in skinFallback) {
            if (!map.containsKey(k)) map[k] = v
        }
        return map
    }

    private fun parseFpsJson(raw: String): List<FpsUnlockerEntry> {
        val root = JSONObject(raw)
        val arr = root.optJSONArray("unlockers") ?: return emptyList()
        val list = ArrayList<FpsUnlockerEntry>(arr.length())
        for (i in 0 until arr.length()) {
            val o = arr.optJSONObject(i) ?: continue
            val gamesArr = o.optJSONArray("games")
            val games = mutableListOf<String>()
            if (gamesArr != null) {
                for (j in 0 until gamesArr.length()) {
                    val g = gamesArr.optString(j).trim()
                    if (g.isNotEmpty()) games.add(g)
                }
            }
            val assetRaw = o.optString("asset")
            list.add(
                FpsUnlockerEntry(
                    id = o.optString("id"),
                    games = games,
                    name = o.optString("name"),
                    author = o.optString("author"),
                    repo = o.optString("repo"),
                    asset = if (assetRaw.isBlank() || assetRaw == "null") null else assetRaw,
                    method = o.optString("method"),
                    license = o.optString("license"),
                    note = o.optString("note")
                )
            )
        }
        return list
    }

    private fun parseSourcesJson(raw: String): List<SearchSourceCatalogEntry> {
        val root = JSONObject(raw)
        val arr = root.optJSONArray("sources") ?: return emptyList()
        val list = ArrayList<SearchSourceCatalogEntry>(arr.length())
        for (i in 0 until arr.length()) {
            val o = arr.optJSONObject(i) ?: continue
            val gamesObj = o.optJSONObject("games")
            val gamesMap = LinkedHashMap<String, String>()
            if (gamesObj != null) {
                val keys = gamesObj.keys()
                while (keys.hasNext()) {
                    val k = keys.next()
                    val v = gamesObj.opt(k)?.toString()?.trim().orEmpty()
                    if (k.isNotBlank() && v.isNotEmpty() && v != "null") {
                        gamesMap[k.lowercase(Locale.ROOT)] = v
                    }
                }
            }
            val apiRaw = o.optString("api")
            val nsfwVal = if (o.isNull("nsfw")) null else o.optBoolean("nsfw")
            list.add(
                SearchSourceCatalogEntry(
                    id = o.optString("id"),
                    name = o.optString("name"),
                    url = o.optString("url"),
                    type = o.optString("type"),
                    api = if (apiRaw.isBlank() || apiRaw == "null") null else apiRaw,
                    apiKeyRequired = o.optBoolean("apiKeyRequired", false),
                    nsfw = nsfwVal,
                    games = gamesMap
                )
            )
        }
        return list
    }

    private fun parseToolsJson(raw: String): List<ExternalToolEntry> {
        val root = JSONObject(raw)
        val arr = root.optJSONArray("tools") ?: return emptyList()
        val list = ArrayList<ExternalToolEntry>(arr.length())
        for (i in 0 until arr.length()) {
            val o = arr.optJSONObject(i) ?: continue
            val gamesArr = o.optJSONArray("games")
            val games = mutableListOf<String>()
            if (gamesArr != null) {
                for (j in 0 until gamesArr.length()) {
                    val g = gamesArr.optString(j).trim()
                    if (g.isNotEmpty()) games.add(g)
                }
            }
            val nameObj = o.optJSONObject("name")
            val nameVi = nameObj?.optString("vi")?.ifBlank { null } ?: o.optString("name")
            val nameEn = nameObj?.optString("en")?.ifBlank { null } ?: nameVi
            val noteObj = o.optJSONObject("note")
            val noteVi = noteObj?.optString("vi") ?: o.optString("note")
            val noteEn = noteObj?.optString("en")?.ifBlank { null } ?: noteVi
            list.add(
                ExternalToolEntry(
                    id = o.optString("id"),
                    games = games,
                    nameVi = nameVi,
                    nameEn = nameEn,
                    author = o.optString("author"),
                    source = o.optString("source"),
                    license = o.optString("license"),
                    url = o.optString("url"),
                    sha256 = o.optString("sha256"),
                    exe = o.optString("exe"),
                    noteVi = noteVi,
                    noteEn = noteEn
                )
            )
        }
        return list
    }

    private fun parseImportersJson(raw: String): Pair<List<ImporterCatalogEntry>, XxmiLibsInfo?> {
        val root = JSONObject(raw)
        val xxmiObj = root.optJSONObject("xxmiLibs")
        val xxmi = if (xxmiObj != null) {
            XxmiLibsInfo(
                owner = xxmiObj.optString("owner"),
                repo = xxmiObj.optString("repo"),
                asset = xxmiObj.optString("asset"),
                author = xxmiObj.optString("author"),
                license = xxmiObj.optString("license"),
                homepage = xxmiObj.optString("homepage")
            )
        } else null

        val arr = root.optJSONArray("importers") ?: return emptyList<ImporterCatalogEntry>() to xxmi
        val list = ArrayList<ImporterCatalogEntry>(arr.length())
        for (i in 0 until arr.length()) {
            val o = arr.optJSONObject(i) ?: continue
            val gamesArr = o.optJSONArray("games")
            val games = mutableListOf<String>()
            if (gamesArr != null) {
                for (j in 0 until gamesArr.length()) {
                    val g = gamesArr.optString(j).trim()
                    if (g.isNotEmpty()) games.add(g)
                }
            }
            val pkgObj = o.optJSONObject("package")
            val pkg = ImporterPackageDef(
                owner = pkgObj?.optString("owner").orEmpty(),
                repo = pkgObj?.optString("repo").orEmpty(),
                asset = pkgObj?.optString("asset").orEmpty()
            )
            list.add(
                ImporterCatalogEntry(
                    id = o.optString("id"),
                    name = o.optString("name"),
                    games = games,
                    pkg = pkg,
                    xxmiLibs = o.optBoolean("xxmiLibs", false),
                    inject = o.optString("inject"),
                    author = o.optString("author"),
                    license = o.optString("license"),
                    homepage = o.optString("homepage")
                )
            )
        }
        return list to xxmi
    }
}
