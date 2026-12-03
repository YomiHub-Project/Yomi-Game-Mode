package com.yomiproject.gamemodlauncher.data

import android.content.Context
import com.yomiproject.gamemodlauncher.core.AppLogger
import com.yomiproject.gamemodlauncher.core.AppPrefs
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow
import kotlinx.coroutines.withContext
import org.json.JSONArray
import org.json.JSONObject
import java.io.File

object ExtensionRepository {
    const val OFFICIAL_CATALOG_URL = "https://yomihub-project.github.io/Yomi-Website/game-mod/extensions.json"
    const val FALLBACK_CATALOG_URL = "https://raw.githubusercontent.com/YomiHub-Project/Yomi-Website/main/game-mod/extensions.json"

    private lateinit var extDir: File
    private lateinit var cacheFile: File

    private val _installed = MutableStateFlow<List<ExtensionDef>>(emptyList())
    val installed: StateFlow<List<ExtensionDef>> = _installed.asStateFlow()

    private val _catalog = MutableStateFlow<List<ExtensionCatalogEntry>>(emptyList())
    val catalog: StateFlow<List<ExtensionCatalogEntry>> = _catalog.asStateFlow()

    fun init(context: Context) {
        extDir = File(context.filesDir, "extensions").apply { mkdirs() }
        cacheFile = File(extDir, "catalog_cache.json")
        reloadInstalled()
        loadCachedCatalog()
    }

    fun reloadInstalled() {
        if (!::extDir.isInitialized) return
        val list = extDir.listFiles()
            ?.filter { it.isFile && it.name.endsWith(".ext.json") }
            ?.mapNotNull { file ->
                runCatching { parseExtensionJson(file.readText(Charsets.UTF_8)) }.getOrNull()
            }
            ?.sortedBy { it.nameEn.lowercase() }
            ?: emptyList()
        _installed.value = list
    }

    private fun loadCachedCatalog() {
        if (!::cacheFile.isInitialized || !cacheFile.isFile) return
        runCatching {
            val entries = parseCatalogJson(cacheFile.readText(Charsets.UTF_8), OFFICIAL_CATALOG_URL)
            if (entries.isNotEmpty()) _catalog.value = entries
        }
    }

    suspend fun refreshCatalog(): Result<List<ExtensionCatalogEntry>> = withContext(Dispatchers.IO) {
        runCatching {
            val merged = LinkedHashMap<String, ExtensionCatalogEntry>()
            val officialRaw = try {
                HttpClientProvider.getText(OFFICIAL_CATALOG_URL)
            } catch (e: Exception) {
                AppLogger.warn("Official catalog primary failed, trying fallback: ${e.message}")
                HttpClientProvider.getText(FALLBACK_CATALOG_URL)
            }
            cacheFile.writeText(officialRaw, Charsets.UTF_8)
            for (e in parseCatalogJson(officialRaw, OFFICIAL_CATALOG_URL)) {
                if (!merged.containsKey(e.id)) merged[e.id] = e  // API 23: Map.putIfAbsent chỉ có từ API 24
            }

            for (custom in AppPrefs.state.value.customRepos) {
                runCatching {
                    val url = normalizeCatalogOrRepoUrl(custom)
                    if (url.endsWith("extension.json", ignoreCase = true)) {
                        val raw = HttpClientProvider.getText(url)
                        val def = parseExtensionJson(raw, url)
                        val entry = ExtensionCatalogEntry(
                            id = def.id,
                            repo = def.repo,
                            version = def.version,
                            nameVi = def.nameVi,
                            nameEn = def.nameEn,
                            descVi = def.descVi,
                            descEn = def.descEn,
                            iconUrl = def.iconUrl,
                            manifestUrl = url,
                            nsfw = def.nsfw,
                            contentNoteVi = def.contentNoteVi,
                            contentNoteEn = def.contentNoteEn,
                            sourceRepoUrl = custom
                        )
                        if (!merged.containsKey(entry.id)) merged[entry.id] = entry  // API 23: Map.putIfAbsent chỉ có từ API 24
                    } else {
                        val raw = HttpClientProvider.getText(url)
                        for (e in parseCatalogJson(raw, url)) {
                            if (!merged.containsKey(e.id)) merged[e.id] = e  // API 23: Map.putIfAbsent chỉ có từ API 24
                        }
                    }
                }.onFailure { err ->
                    AppLogger.warn("Custom repo failed ($custom): ${err.message}")
                }
            }
            val result = merged.values.toList()
            _catalog.value = result
            result
        }.onFailure {
            AppLogger.error("refreshCatalog failed: ${it.message}", it)
        }
    }

    suspend fun installOrUpdate(entry: ExtensionCatalogEntry): Result<ExtensionDef> = withContext(Dispatchers.IO) {
        runCatching {
            val manifestUrl = entry.manifestUrl.ifBlank {
                if (entry.repo.contains("/")) "https://raw.githubusercontent.com/${entry.repo}/main/extension.json"
                else throw IllegalArgumentException("Missing manifest URL for ${entry.id}")
            }
            val raw = HttpClientProvider.getText(manifestUrl)
            val parsed = parseExtensionJson(raw, manifestUrl)
            val finalDef = if (parsed.iconUrl.isBlank() && entry.iconUrl.isNotBlank()) {
                parsed.copy(iconUrl = entry.iconUrl)
            } else parsed

            if (finalDef.files.isNotEmpty()) {
                ExtensionStore.installFiles(finalDef.id, finalDef.files)
            }
            val outFile = File(extDir, "${finalDef.id}.ext.json")
            outFile.writeText(serializeExtensionDef(finalDef), Charsets.UTF_8)
            reloadInstalled()
            AppLogger.info("Installed extension ${finalDef.id} v${finalDef.version}")
            finalDef
        }.onFailure {
            AppLogger.error("installOrUpdate(${entry.id}) failed: ${it.message}", it)
        }
    }

    suspend fun installFromCustomInput(input: String): Result<String> = withContext(Dispatchers.IO) {
        runCatching {
            val trimmed = input.trim()
            require(trimmed.isNotEmpty()) { "Empty URL or repo" }
            val normalized = normalizeCatalogOrRepoUrl(trimmed)
            if (normalized.endsWith("extension.json", ignoreCase = true)) {
                val raw = HttpClientProvider.getText(normalized)
                val def = parseExtensionJson(raw, normalized)
                if (def.files.isNotEmpty()) {
                    ExtensionStore.installFiles(def.id, def.files)
                }
                val outFile = File(extDir, "${def.id}.ext.json")
                outFile.writeText(serializeExtensionDef(def), Charsets.UTF_8)
                AppPrefs.addCustomRepo(trimmed)
                reloadInstalled()
                "Installed ${def.nameEn} (${def.version})"
            } else {
                val raw = HttpClientProvider.getText(normalized)
                val list = parseCatalogJson(raw, normalized)
                require(list.isNotEmpty()) { "No extensions found in catalog" }
                AppPrefs.addCustomRepo(trimmed)
                refreshCatalog()
                "Added catalog (${list.size} extensions)"
            }
        }
    }

    fun uninstall(id: String) {
        if (!::extDir.isInitialized) return
        File(extDir, "$id.ext.json").delete()
        ExtensionStore.uninstallIndex(id)
        ExtensionStore.gc()
        AppPrefs.setExtensionEnabled(id, true)
        reloadInstalled()
        AppLogger.info("Uninstalled extension $id")
    }

    fun hasUpdate(installedDef: ExtensionDef, catalogList: List<ExtensionCatalogEntry>): ExtensionCatalogEntry? {
        val cat = catalogList.firstOrNull { it.id == installedDef.id } ?: return null
        return if (compareVersions(cat.version, installedDef.version) > 0) cat else null
    }

    fun normalizeCatalogOrRepoUrl(raw: String): String {
        val s = raw.trim().trimEnd('/')
        if (!s.contains("://") && s.count { it == '/' } == 1) {
            return "https://raw.githubusercontent.com/$s/main/extension.json"
        }
        if (s.startsWith("https://github.com/")) {
            val rest = s.removePrefix("https://github.com/").trim('/')
            val parts = rest.split('/')
            if (parts.size == 2) {
                return "https://raw.githubusercontent.com/${parts[0]}/${parts[1]}/main/extension.json"
            }
        }
        if (s.endsWith(".json", ignoreCase = true)) return s
        return "$s/extensions.json"
    }

    fun resolveRelativeUrl(baseUrl: String, rel: String): String {
        if (rel.isBlank()) return ""
        if (rel.startsWith("https://") || rel.startsWith("http://")) return rel
        if (rel.contains("..")) return ""
        val idx = baseUrl.lastIndexOf('/')
        val base = if (idx > 0) baseUrl.substring(0, idx + 1) else baseUrl
        return base + rel.trimStart('/')
    }

    fun parseCatalogJson(raw: String, baseUrl: String): List<ExtensionCatalogEntry> {
        val obj = JSONObject(raw)
        val arr = obj.optJSONArray("extensions") ?: return emptyList()
        val list = mutableListOf<ExtensionCatalogEntry>()
        for (i in 0 until arr.length()) {
            val e = arr.optJSONObject(i) ?: continue
            val id = e.optString("id").trim()
            if (!id.matches(Regex("[a-z0-9_-]{1,24}"))) continue
            val repo = e.optString("repo").trim()
            val nameObj = e.optJSONObject("name")
            val nameVi = nameObj?.optString("vi")?.ifBlank { null } ?: e.optString("name", id)
            val nameEn = nameObj?.optString("en")?.ifBlank { null } ?: nameVi
            val descObj = e.optJSONObject("description")
            val descVi = descObj?.optString("vi") ?: ""
            val descEn = descObj?.optString("en") ?: descVi
            val noteObj = e.optJSONObject("contentNote")
            val noteVi = noteObj?.optString("vi") ?: ""
            val noteEn = noteObj?.optString("en") ?: noteVi
            val icon = resolveRelativeUrl(baseUrl, e.optString("icon"))
            val manifestRaw = e.optString("manifest")
            val manifest = if (manifestRaw.isNotBlank()) resolveRelativeUrl(baseUrl, manifestRaw)
            else if (repo.isNotBlank()) "https://raw.githubusercontent.com/$repo/main/extension.json" else ""
            list.add(
                ExtensionCatalogEntry(
                    id = id,
                    repo = repo,
                    version = e.optString("version", "1.0.0"),
                    nameVi = nameVi,
                    nameEn = nameEn,
                    descVi = descVi,
                    descEn = descEn,
                    iconUrl = icon,
                    manifestUrl = manifest,
                    nsfw = e.optBoolean("nsfw", false),
                    contentNoteVi = noteVi,
                    contentNoteEn = noteEn,
                    sourceRepoUrl = baseUrl
                )
            )
        }
        return list
    }

    fun parseExtensionJson(raw: String, manifestUrl: String = ""): ExtensionDef {
        val o = JSONObject(raw)
        val schema = o.optInt("schema", 1)
        val id = o.getString("id").trim()
        require(id.matches(Regex("[a-z0-9_-]{1,24}"))) { "Invalid extension id: $id" }
        val resolvedManifestUrl = manifestUrl.ifBlank { o.optString("manifestUrl") }
        val nameObj = o.optJSONObject("name")
        val nameVi = nameObj?.optString("vi")?.ifBlank { null } ?: id
        val nameEn = nameObj?.optString("en")?.ifBlank { null } ?: nameVi
        val descObj = o.optJSONObject("description")
        val descVi = descObj?.optString("vi") ?: ""
        val descEn = descObj?.optString("en") ?: descVi
        val noteObj = o.optJSONObject("contentNote")
        val noteVi = noteObj?.optString("vi") ?: ""
        val noteEn = noteObj?.optString("en") ?: noteVi
        val pak = o.optString("pakSubdir").let { if (it == "null") "" else it }
        val assetRoot = o.optString("assetRoot").let { if (it == "null") "" else it }
        require(!pak.contains("..") && !assetRoot.contains("..")) { "Unsafe relative path in manifest" }

        val sObj = o.optJSONObject("search")
        val webList = mutableListOf<String>()
        val webArr = sObj?.optJSONArray("web")
        if (webArr != null) {
            for (i in 0 until webArr.length()) {
                val w = webArr.optString(i).trim()
                if (w.isNotEmpty()) webList.add(w)
            }
        }

        val filesList = mutableListOf<ExtFileDef>()
        val filesArr = o.optJSONArray("files")
        if (filesArr != null) {
            for (i in 0 until filesArr.length()) {
                val f = filesArr.optJSONObject(i) ?: continue
                val fPath = f.optString("path").trim()
                val sha = f.optString("sha256").trim().lowercase()
                val rawUrl = f.optString("url").trim()
                val url = if (resolvedManifestUrl.isNotBlank()) resolveRelativeUrl(resolvedManifestUrl, rawUrl) else rawUrl
                val role = f.optString("role", "data").ifBlank { "data" }
                val size = f.optLong("size", 0L)
                if (fPath.isNotEmpty() && !fPath.contains("..") && sha.isNotEmpty()) {
                    filesList.add(ExtFileDef(path = fPath, sha256 = sha, url = url, role = role, size = size))
                }
            }
        }

        val toolLinksList = mutableListOf<ExtToolLink>()
        val toolsArr = o.optJSONArray("toolLinks")
        if (toolsArr != null) {
            for (i in 0 until toolsArr.length()) {
                val t = toolsArr.optJSONObject(i) ?: continue
                val name = t.optString("name").trim()
                val url = t.optString("url").trim()
                if (name.isNotEmpty() && url.isNotEmpty()) {
                    toolLinksList.add(ExtToolLink(name = name, url = url))
                }
            }
        }

        val hashFixesList = mutableListOf<ExtHashFix>()
        val fixesArr = o.optJSONArray("hashFixes")
        if (fixesArr != null) {
            for (i in 0 until fixesArr.length()) {
                val h = fixesArr.optJSONObject(i) ?: continue
                val oldHash = h.optString("oldHash").trim().ifBlank { h.optString("old").trim() }
                val newHash = h.optString("newHash").trim().ifBlank { h.optString("new").trim() }
                val note = h.optString("note").trim()
                if (oldHash.isNotEmpty() && newHash.isNotEmpty()) {
                    hashFixesList.add(ExtHashFix(oldHash = oldHash, newHash = newHash, note = note))
                }
            }
        }

        return ExtensionDef(
            id = id,
            version = o.optString("version", "1.0.0"),
            nameVi = nameVi,
            nameEn = nameEn,
            descVi = descVi,
            descEn = descEn,
            repo = o.optString("repo"),
            manifestUrl = resolvedManifestUrl,
            iconUrl = o.optString("icon"),
            modType = o.optString("modType", "3dmigoto").ifBlank { "3dmigoto" },
            importer = o.optString("importer"),
            accentHex = o.optString("accent", "#5B8DEF").ifBlank { "#5B8DEF" },
            pakSubdir = pak,
            assetRoot = assetRoot,
            contentNoteVi = noteVi,
            contentNoteEn = noteEn,
            singlePlayerOnly = o.optBoolean("singlePlayerOnly", false),
            fomod = o.optBoolean("fomod", false),
            nsfw = o.optBoolean("nsfw", false),
            schema = schema,
            files = filesList,
            toolLinks = toolLinksList,
            hashFixes = hashFixesList,
            search = ExtensionSearchConfig(
                gameBananaId = sObj?.optLong("gamebanana", 0L) ?: 0L,
                nexusDomain = sObj?.optString("nexus") ?: "",
                curseforgeId = sObj?.optLong("curseforge", 0L) ?: 0L,
                modrinthQuery = sObj?.optString("modrinth") ?: "",
                thunderstoreCommunity = sObj?.optString("thunderstore") ?: "",
                steamWorkshopAppId = sObj?.optLong("steamWorkshop", 0L) ?: 0L,
                webSources = webList
            )
        )
    }

    private fun serializeExtensionDef(d: ExtensionDef): String {
        val o = JSONObject()
        o.put("schema", d.schema)
        o.put("id", d.id)
        o.put("version", d.version)
        o.put("name", JSONObject().put("vi", d.nameVi).put("en", d.nameEn))
        o.put("description", JSONObject().put("vi", d.descVi).put("en", d.descEn))
        o.put("repo", d.repo)
        o.put("manifestUrl", d.manifestUrl)
        o.put("icon", d.iconUrl)
        o.put("modType", d.modType)
        o.put("importer", d.importer)
        o.put("accent", d.accentHex)
        o.put("pakSubdir", d.pakSubdir)
        o.put("assetRoot", d.assetRoot)
        o.put("contentNote", JSONObject().put("vi", d.contentNoteVi).put("en", d.contentNoteEn))
        o.put("singlePlayerOnly", d.singlePlayerOnly)
        o.put("fomod", d.fomod)
        o.put("nsfw", d.nsfw)
        if (d.files.isNotEmpty()) {
            val fArr = JSONArray()
            for (f in d.files) {
                fArr.put(
                    JSONObject()
                        .put("path", f.path)
                        .put("sha256", f.sha256)
                        .put("url", f.url)
                        .put("role", f.role)
                        .put("size", f.size)
                )
            }
            o.put("files", fArr)
        }
        if (d.toolLinks.isNotEmpty()) {
            val tArr = JSONArray()
            for (t in d.toolLinks) {
                tArr.put(JSONObject().put("name", t.name).put("url", t.url))
            }
            o.put("toolLinks", tArr)
        }
        if (d.hashFixes.isNotEmpty()) {
            val hArr = JSONArray()
            for (h in d.hashFixes) {
                hArr.put(
                    JSONObject()
                        .put("oldHash", h.oldHash)
                        .put("newHash", h.newHash)
                        .put("note", h.note)
                )
            }
            o.put("hashFixes", hArr)
        }
        val s = JSONObject()
        s.put("gamebanana", d.search.gameBananaId)
        s.put("nexus", d.search.nexusDomain)
        s.put("curseforge", d.search.curseforgeId)
        s.put("modrinth", d.search.modrinthQuery)
        s.put("thunderstore", d.search.thunderstoreCommunity)
        s.put("steamWorkshop", d.search.steamWorkshopAppId)
        s.put("web", JSONArray(d.search.webSources))
        o.put("search", s)
        return o.toString(2)
    }

    fun compareVersions(a: String, b: String): Int {
        val pa = a.trim().removePrefix("v").split('.').map { it.takeWhile { ch -> ch.isDigit() }.toIntOrNull() ?: 0 }
        val pb = b.trim().removePrefix("v").split('.').map { it.takeWhile { ch -> ch.isDigit() }.toIntOrNull() ?: 0 }
        val n = maxOf(pa.size, pb.size)
        for (i in 0 until n) {
            val va = pa.getOrElse(i) { 0 }
            val vb = pb.getOrElse(i) { 0 }
            if (va != vb) return va.compareTo(vb)
        }
        return 0
    }
}
