package com.yomiproject.gamemodlauncher.data

import android.content.Context
import android.text.Html
import com.yomiproject.gamemodlauncher.core.AppLogger
import com.yomiproject.gamemodlauncher.core.AppPrefs
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.withContext
import okhttp3.MediaType.Companion.toMediaType
import okhttp3.Request
import okhttp3.RequestBody.Companion.toRequestBody
import org.json.JSONArray
import org.json.JSONObject
import java.io.File
import java.net.URLEncoder

object SearchRepository {

    private fun resolveGameBananaId(ext: ExtensionDef?): Long {
        if (ext == null) return 0L
        if (ext.search.gameBananaId > 0L) return ext.search.gameBananaId
        return runCatching { CatalogRepository.gameBananaIdFor(ext.id) }.getOrElse { 0L }
    }

    private fun resolveNexusDomain(ext: ExtensionDef?): String {
        if (ext == null) return ""
        val fromExt = ext.search.nexusDomain.trim()
        if (fromExt.isNotBlank()) return fromExt
        return runCatching { CatalogRepository.nexusDomainFor(ext.id) }.getOrElse { "" }
    }

    fun sourceAppliesTo(src: ModSource, ext: ExtensionDef): Boolean {
        if (!AppPrefs.isSourceEnabled(src.key)) return false
        val s = ext.search
        val web = s.webSources.map { it.lowercase() }.toSet()
        return when (src) {
            ModSource.GAMEBANANA -> true
            ModSource.MODDB -> true
            ModSource.MODWORKSHOP -> true
            ModSource.AYAKAMODS -> AppPrefs.state.value.showNsfw
            ModSource.NEXUS -> resolveNexusDomain(ext).isNotBlank()
            ModSource.CURSEFORGE -> s.curseforgeId > 0 || "curseforge" in web
            ModSource.MODRINTH -> s.modrinthQuery.isNotBlank() || "modrinth" in web
            ModSource.THUNDERSTORE -> s.thunderstoreCommunity.isNotBlank() || "thunderstore" in web
            ModSource.STEAM_WORKSHOP -> s.steamWorkshopAppId > 0
            ModSource.GTA5_MODS -> "gta5mods" in web || ext.id == "gta5"
            ModSource.MOD_THE_SIMS -> "modthesims" in web
            ModSource.PLANET_MINECRAFT -> "planetminecraft" in web
            ModSource.FLIGHTSIM_TO -> "flightsimto" in web
            ModSource.SPACEDOCK -> "spacedock" in web
            ModSource.RUNEFORGE -> "runeforge" in web || ext.id == "lol"
        }
    }

    fun availableSourcesFor(ext: ExtensionDef?): List<ModSource> {
        val st = AppPrefs.state.value
        val all = ModSource.entries.filter { src ->
            if (src.nsfwOnly && !st.showNsfw) false
            else ext == null || sourceAppliesTo(src, ext)
        }
        return all.ifEmpty { listOf(ModSource.GAMEBANANA, ModSource.MODDB) }
    }

    private fun enc(s: String): String = URLEncoder.encode(s, "UTF-8")

    fun buildWebSearchUrl(src: ModSource, ext: ExtensionDef?, query: String): String {
        val q = query.trim()
        val gName = ext?.nameEn ?: ""
        return when (src) {
            ModSource.GAMEBANANA -> {
                val gid = resolveGameBananaId(ext)
                if (gid > 0) {
                    if (q.isNotEmpty()) "https://gamebanana.com/search?_sModelName=Mod&_idGameRow=$gid&_sSearchString=${enc(q)}"
                    else "https://gamebanana.com/mods/games/$gid"
                } else {
                    val full = listOf(gName, q).filter { it.isNotBlank() }.joinToString(" ")
                    "https://gamebanana.com/search?_sModelName=Mod&_sSearchString=${enc(full)}"
                }
            }
            ModSource.NEXUS -> {
                val dom = resolveNexusDomain(ext)
                if (dom.isNotBlank()) {
                    if (q.isNotEmpty()) "https://www.nexusmods.com/$dom/search/?gsearch=${enc(q)}&gsearchtype=mods"
                    else "https://www.nexusmods.com/$dom/mods/"
                } else "https://www.nexusmods.com/search/?gsearch=${enc(q)}"
            }
            ModSource.MODDB -> {
                val full = listOf(gName, q).filter { it.isNotBlank() }.joinToString(" ")
                "https://www.moddb.com/mods?filter=t&kw=${enc(full)}"
            }
            ModSource.CURSEFORGE -> {
                val term = q.ifBlank { gName }
                "https://www.curseforge.com/search?page=1&pageSize=20&sortBy=relevancy&class=mods&search=${enc(term)}"
            }
            ModSource.AYAKAMODS -> {
                if (q.isEmpty()) "https://ayakamods.com/mods/"
                else "https://ayakamods.com/search/?q=${enc(listOf(gName, q).filter { it.isNotBlank() }.joinToString(" "))}&t=resource&o=relevance"
            }
            ModSource.MODRINTH -> if (q.isEmpty()) "https://modrinth.com/mods" else "https://modrinth.com/mods?q=${enc(q)}"
            ModSource.THUNDERSTORE -> {
                val comm = ext?.search?.thunderstoreCommunity.orEmpty()
                if (comm.isNotBlank()) {
                    val base = "https://thunderstore.io/c/${enc(comm)}/"
                    if (q.isEmpty()) base else "$base?q=${enc(q)}"
                } else "https://thunderstore.io/"
            }
            ModSource.STEAM_WORKSHOP -> {
                val appId = ext?.search?.steamWorkshopAppId ?: 0L
                if (appId > 0) "https://steamcommunity.com/workshop/browse/?appid=$appId&searchtext=${enc(q)}"
                else "https://steamcommunity.com/workshop/browse/?searchtext=${enc(listOf(gName, q).filter { it.isNotBlank() }.joinToString(" "))}"
            }
            ModSource.GTA5_MODS -> if (q.isEmpty()) "https://www.gta5-mods.com/" else "https://www.gta5-mods.com/search/${enc(q)}"
            ModSource.MOD_THE_SIMS -> if (q.isEmpty()) "https://modthesims.info/downloads/" else "https://modthesims.info/downloads/?q=${enc(q)}"
            ModSource.PLANET_MINECRAFT -> if (q.isEmpty()) "https://www.planetminecraft.com/mods/" else "https://www.planetminecraft.com/mods/?keywords=${enc(q)}"
            ModSource.FLIGHTSIM_TO -> if (q.isEmpty()) "https://flightsim.to/" else "https://flightsim.to/search?q=${enc(q)}"
            ModSource.SPACEDOCK -> if (q.isEmpty()) "https://spacedock.info/" else "https://spacedock.info/search?query=${enc(q)}"
            ModSource.MODWORKSHOP -> {
                val full = listOf(gName, q).filter { it.isNotBlank() }.joinToString(" ")
                if (full.isEmpty()) "https://modworkshop.net/mods" else "https://modworkshop.net/mods?query=${enc(full)}"
            }
            ModSource.RUNEFORGE -> if (q.isEmpty()) "https://www.runeforge.io/mods" else "https://www.runeforge.io/mods?search=${enc(q)}"
        }
    }

    suspend fun searchMods(
        context: Context,
        src: ModSource,
        ext: ExtensionDef?,
        query: String,
        page: Int = 1,
        sortOrder: SearchSortOrder = SearchSortOrder.UPDATED
    ): Result<List<ModSearchItem>> = withContext(Dispatchers.IO) {
        runCatching {
            val showNsfw = AppPrefs.state.value.showNsfw
            val items = when (src) {
                ModSource.GAMEBANANA -> searchGameBanana(ext, query, page, sortOrder)
                ModSource.MODRINTH -> searchModrinth(ext, query, page, sortOrder)
                ModSource.THUNDERSTORE -> searchThunderstore(context, ext, query, page, showNsfw)
                ModSource.SPACEDOCK -> searchSpaceDock(ext, query, page)
                ModSource.MODWORKSHOP -> searchModWorkshop(ext, query, page)
                ModSource.NEXUS -> searchNexus(ext, query, page)
                ModSource.CURSEFORGE -> searchCurseForge(ext, query, page)
                else -> emptyList()
            }
            if (showNsfw) items else items.filterNot { it.nsfw }
        }.onFailure {
            AppLogger.error("SearchMods(${src.displayName}) failed: ${it.message}", it)
        }
    }

    fun buildGameBananaSearchUrl(gid: Long, query: String, page: Int, sortOrder: SearchSortOrder): String {
        val q = query.trim()
        return if (q.isNotEmpty()) {
            "https://gamebanana.com/apiv11/Util/Search/Results?_sModelName=Mod&_sOrder=best_match&_idGameRow=$gid&_sSearchString=${enc(q)}&_nPage=$page&_nPerpage=20"
        } else {
            val sortParam = when (sortOrder) {
                SearchSortOrder.UPDATED -> "Generic_LatestModified"
                SearchSortOrder.NEWEST -> "Generic_Newest"
                SearchSortOrder.BEST_MATCH -> "Generic_LatestModified"
            }
            "https://gamebanana.com/apiv11/Mod/Index?_nPage=$page&_nPerpage=20&_aFilters[Generic_Game]=$gid&_sSort=$sortParam"
        }
    }

    private fun searchGameBanana(
        ext: ExtensionDef?,
        query: String,
        page: Int,
        sortOrder: SearchSortOrder = SearchSortOrder.UPDATED
    ): List<ModSearchItem> {
        val gid = resolveGameBananaId(ext)
        if (gid <= 0L) return emptyList()
        val q = query.trim()
        val url = buildGameBananaSearchUrl(gid, q, page, sortOrder)
        val root = JSONObject(HttpClientProvider.getText(url))
        val recs = root.optJSONArray("_aRecords") ?: return emptyList()
        val parsed = mutableListOf<Pair<Long, ModSearchItem>>()
        for (i in 0 until recs.length()) {
            val rec = recs.optJSONObject(i) ?: continue
            val id = rec.opt("_idRow")?.toString().orEmpty()
            val name = rec.optString("_sName")
            if (id.isBlank() || name.isBlank()) continue
            val sub = rec.optJSONObject("_aSubmitter")
            val crObj = rec.optJSONObject("_aContentRatings")
            val crArr = rec.optJSONArray("_aContentRatings")
            val vis = rec.optString("_sInitialVisibility")
            val isNsfw = rec.optBoolean("_bHasContentRatings", false) ||
                (crObj != null && crObj.length() > 0) ||
                (crArr != null && crArr.length() > 0) ||
                vis.equals("hide", true) || vis.equals("warn", true)
            var thumb = ""
            val imgs = rec.optJSONObject("_aPreviewMedia")?.optJSONArray("_aImages")
            if (imgs != null && imgs.length() > 0) {
                val im = imgs.optJSONObject(0)
                val b = im?.optString("_sBaseUrl").orEmpty().trimEnd('/')
                val f = im?.optString("_sFile530")?.ifBlank { im.optString("_sFile220") }?.ifBlank { im.optString("_sFile") }.orEmpty()
                if (b.isNotBlank() && f.isNotBlank()) thumb = "$b/$f"
            }
            val rootCat = rec.optJSONObject("_aRootCategory")?.optString("_sName").orEmpty()
            val subCat = rec.optJSONObject("_aSubCategory")?.optString("_sName").orEmpty()
            val cat = if (rootCat.isNotBlank() && subCat.isNotBlank() && !rootCat.equals(subCat, true)) "$rootCat / $subCat" else subCat.ifBlank { rootCat }
            val tsAdded = rec.optLong("_tsDateAdded", 0L)
            val tsMod = maxOf(rec.optLong("_tsDateModified", 0L), rec.optLong("_tsDateUpdated", 0L), tsAdded)
            val sortTs = if (sortOrder == SearchSortOrder.NEWEST) tsAdded else tsMod
            parsed.add(
                sortTs to ModSearchItem(
                    source = ModSource.GAMEBANANA,
                    id = id,
                    name = name,
                    author = sub?.optString("_sName").orEmpty(),
                    summary = stripHtml(rec.optString("_sDescription").ifBlank { rec.optString("_sText") }),
                    category = cat,
                    url = rec.optString("_sProfileUrl").ifBlank { "https://gamebanana.com/mods/$id" },
                    thumbUrl = thumb,
                    downloads = rec.optLong("_nDownloadCount", 0L),
                    likes = rec.optLong("_nLikeCount", 0L),
                    views = rec.optLong("_nViewCount", 0L),
                    nsfw = isNsfw
                )
            )
        }
        if (q.isNotEmpty() && sortOrder != SearchSortOrder.BEST_MATCH) {
            return parsed.sortedByDescending { it.first }.map { it.second }
        }
        return parsed.map { it.second }
    }

    private fun searchModrinth(
        ext: ExtensionDef?,
        query: String,
        page: Int,
        sortOrder: SearchSortOrder = SearchSortOrder.UPDATED
    ): List<ModSearchItem> {
        val mq = ext?.search?.modrinthQuery?.trim().orEmpty()
        val q = listOf(mq, query.trim()).filter { it.isNotBlank() }.joinToString(" ")
        val offset = (page - 1) * 20
        val index = when (sortOrder) {
            SearchSortOrder.UPDATED -> "updated"
            SearchSortOrder.NEWEST -> "newest"
            SearchSortOrder.BEST_MATCH -> "relevance"
        }
        val url = "https://api.modrinth.com/v2/search?query=${enc(q)}&limit=20&offset=$offset&index=$index"
        val root = JSONObject(HttpClientProvider.getText(url))
        val hits = root.optJSONArray("hits") ?: return emptyList()
        val list = mutableListOf<ModSearchItem>()
        for (i in 0 until hits.length()) {
            val h = hits.optJSONObject(i) ?: continue
            val id = h.optString("project_id").ifBlank { h.optString("slug") }
            val slug = h.optString("slug").ifBlank { id }
            val ptype = h.optString("project_type", "mod")
            list.add(
                ModSearchItem(
                    source = ModSource.MODRINTH,
                    id = id,
                    name = h.optString("title"),
                    author = h.optString("author"),
                    summary = h.optString("description"),
                    category = ptype,
                    url = "https://modrinth.com/$ptype/$slug",
                    thumbUrl = h.optString("icon_url"),
                    downloads = h.optLong("downloads", 0L),
                    likes = h.optLong("follows", 0L)
                )
            )
        }
        return list
    }

    private fun searchThunderstore(context: Context, ext: ExtensionDef?, query: String, page: Int, showNsfw: Boolean): List<ModSearchItem> {
        val comm = ext?.search?.thunderstoreCommunity?.trim().orEmpty()
        require(comm.isNotBlank()) { "Thunderstore community not configured for this extension" }
        val cache = File(context.cacheDir, "ts_${comm.replace(Regex("[^a-zA-Z0-9_-]"), "_")}.json")
        val raw = if (cache.isFile && System.currentTimeMillis() - cache.lastModified() < 10 * 60 * 1000L) {
            cache.readText(Charsets.UTF_8)
        } else {
            val body = HttpClientProvider.getText("https://thunderstore.io/c/${enc(comm)}/api/v1/package/")
            cache.writeText(body, Charsets.UTF_8)
            body
        }
        val arr = JSONArray(raw)
        val q = query.trim()
        val matches = mutableListOf<ModSearchItem>()
        for (i in 0 until arr.length()) {
            val p = arr.optJSONObject(i) ?: continue
            val nsfw = p.optBoolean("has_nsfw_content", false)
            if (nsfw && !showNsfw) continue
            val name = p.optString("name")
            val fullName = p.optString("full_name").ifBlank { name }
            val owner = p.optString("owner")
            val v0 = p.optJSONArray("versions")?.optJSONObject(0)
            val desc = v0?.optString("description").orEmpty()
            if (q.isNotEmpty() && !name.contains(q, true) && !owner.contains(q, true) && !desc.contains(q, true)) continue
            var dl = 0L
            val vers = p.optJSONArray("versions")
            if (vers != null) {
                for (j in 0 until vers.length()) dl += vers.optJSONObject(j)?.optLong("downloads", 0L) ?: 0L
            }
            matches.add(
                ModSearchItem(
                    source = ModSource.THUNDERSTORE,
                    id = "$comm/$fullName",
                    name = name,
                    author = owner,
                    summary = desc,
                    url = p.optString("package_url").ifBlank { "https://thunderstore.io/c/${enc(comm)}/p/${enc(owner)}/${enc(name)}/" },
                    thumbUrl = v0?.optString("icon").orEmpty(),
                    downloads = dl,
                    likes = p.optLong("rating_score", 0L),
                    nsfw = nsfw
                )
            )
        }
        matches.sortByDescending { it.downloads }
        val start = (page - 1) * 20
        return if (start < matches.size) matches.subList(start, minOf(matches.size, start + 20)) else emptyList()
    }

    private fun searchSpaceDock(ext: ExtensionDef?, query: String, page: Int): List<ModSearchItem> {
        val q = query.trim().ifBlank { ext?.nameEn.orEmpty() }
        val raw = HttpClientProvider.getText("https://spacedock.info/api/search/mod?query=${enc(q)}&page=$page")
        val arr = if (raw.trimStart().startsWith("[")) JSONArray(raw)
        else JSONObject(raw).let { it.optJSONArray("result") ?: it.optJSONArray("mods") ?: JSONArray() }
        val list = mutableListOf<ModSearchItem>()
        for (i in 0 until minOf(20, arr.length())) {
            val m = arr.optJSONObject(i) ?: continue
            val id = m.opt("id")?.toString().orEmpty()
            val bg = m.optString("background").ifBlank { m.optString("background_thumb") }
            val thumb = if (bg.startsWith("/")) "https://spacedock.info$bg" else bg
            val relUrl = m.optString("url")
            val modUrl = if (relUrl.startsWith("/")) "https://spacedock.info$relUrl" else relUrl.ifBlank { "https://spacedock.info/mod/$id" }
            list.add(
                ModSearchItem(
                    source = ModSource.SPACEDOCK,
                    id = id,
                    name = m.optString("name"),
                    author = m.optString("author"),
                    summary = stripHtml(m.optString("short_description").ifBlank { m.optString("description") }),
                    category = m.optString("game_name"),
                    url = modUrl,
                    thumbUrl = thumb,
                    downloads = m.optLong("downloads", 0L),
                    likes = m.optLong("followers", 0L),
                    nsfw = m.optBoolean("nsfw", false)
                )
            )
        }
        return list
    }

    private fun searchModWorkshop(ext: ExtensionDef?, query: String, page: Int): List<ModSearchItem> {
        val gname = ext?.nameEn.orEmpty()
        val full = listOf(gname, query.trim()).filter { it.isNotBlank() }.joinToString(" ")
        val raw = HttpClientProvider.getText("https://api.modworkshop.net/mods?query=${enc(full)}&page=$page")
        val arr = if (raw.trimStart().startsWith("[")) JSONArray(raw)
        else JSONObject(raw).let { it.optJSONArray("data") ?: it.optJSONArray("mods") ?: JSONArray() }
        val list = mutableListOf<ModSearchItem>()
        for (i in 0 until minOf(20, arr.length())) {
            val m = arr.optJSONObject(i) ?: continue
            val id = m.opt("id")?.toString().orEmpty()
            var thumb = m.optString("thumbnail").ifBlank { m.optString("thumb_url") }
            if (thumb.startsWith("/")) thumb = "https://modworkshop.net$thumb"
            var u = m.optString("url")
            if (u.startsWith("/")) u = "https://modworkshop.net$u"
            if (u.isBlank() && id.isNotBlank()) u = "https://modworkshop.net/mod/$id"
            list.add(
                ModSearchItem(
                    source = ModSource.MODWORKSHOP,
                    id = id,
                    name = m.optString("name").ifBlank { m.optString("title") },
                    author = m.optJSONObject("user")?.optString("name").orEmpty().ifBlank { m.optString("author") },
                    summary = stripHtml(m.optString("short_description").ifBlank { m.optString("description") }),
                    url = u,
                    thumbUrl = thumb,
                    downloads = m.optLong("downloads", m.optLong("download_count", 0L)),
                    likes = m.optLong("likes", m.optLong("like_count", 0L)),
                    nsfw = m.optBoolean("nsfw", false) || m.optBoolean("is_nsfw", false)
                )
            )
        }
        return list
    }

    private fun searchNexus(ext: ExtensionDef?, query: String, page: Int): List<ModSearchItem> {
        val apiKey = AppPrefs.state.value.nexusApiKey
        require(apiKey.isNotBlank()) { "Nexus Mods requires an API key in Settings" }
        val domain = resolveNexusDomain(ext)
        require(domain.isNotBlank()) { "Nexus domain not set for this extension" }
        val offset = (page - 1) * 20
        val qEsc = JSONObject.quote(query.trim())
        val dEsc = JSONObject.quote(domain)
        val filterPart = if (query.isNotBlank()) {
            "filter: { gameDomainName: [{ value: $dEsc, op: EQUALS }], name: [{ value: $qEsc, op: WILDCARD }] }"
        } else {
            "filter: { gameDomainName: [{ value: $dEsc, op: EQUALS }] }"
        }
        val gql = "query { mods($filterPart, count: 20, offset: $offset) { nodes { modId name summary author downloads endorsements adultContent pictureUrl thumbnailUrl game { domainName } } } }"
        val payload = JSONObject().put("query", gql).toString()
        val req = Request.Builder()
            .url("https://api.nexusmods.com/v2/graphql")
            .header("User-Agent", HttpClientProvider.userAgent)
            .header("apikey", apiKey)
            .post(payload.toRequestBody("application/json; charset=utf-8".toMediaType()))
            .build()
        val body = HttpClientProvider.client.newCall(req).execute().use { resp ->
            val txt = resp.body?.string().orEmpty()
            if (!resp.isSuccessful) throw IllegalStateException("Nexus HTTP ${resp.code}")
            txt
        }
        val nodes = JSONObject(body).optJSONObject("data")?.optJSONObject("mods")?.optJSONArray("nodes") ?: return emptyList()
        val list = mutableListOf<ModSearchItem>()
        for (i in 0 until nodes.length()) {
            val n = nodes.optJSONObject(i) ?: continue
            val modId = n.opt("modId")?.toString().orEmpty()
            val dom = n.optJSONObject("game")?.optString("domainName")?.ifBlank { domain } ?: domain
            list.add(
                ModSearchItem(
                    source = ModSource.NEXUS,
                    id = "$dom/$modId",
                    name = n.optString("name"),
                    author = n.optString("author"),
                    summary = stripHtml(n.optString("summary")),
                    url = "https://www.nexusmods.com/$dom/mods/$modId",
                    thumbUrl = n.optString("thumbnailUrl").ifBlank { n.optString("pictureUrl") },
                    downloads = n.optLong("downloads", 0L),
                    likes = n.optLong("endorsements", 0L),
                    nsfw = n.optBoolean("adultContent", false)
                )
            )
        }
        return list
    }

    private fun searchCurseForge(ext: ExtensionDef?, query: String, page: Int): List<ModSearchItem> {
        val apiKey = AppPrefs.state.value.curseforgeApiKey
        require(apiKey.isNotBlank()) { "CurseForge requires an API key in Settings" }
        val gid = ext?.search?.curseforgeId ?: 0L
        require(gid > 0) { "CurseForge game ID not set for this extension" }
        val index = (page - 1) * 20
        val url = "https://api.curseforge.com/v1/mods/search?gameId=$gid&searchFilter=${enc(query.trim())}&index=$index&pageSize=20"
        val raw = HttpClientProvider.getText(url, mapOf("x-api-key" to apiKey))
        val data = JSONObject(raw).optJSONArray("data") ?: return emptyList()
        val list = mutableListOf<ModSearchItem>()
        for (i in 0 until data.length()) {
            val m = data.optJSONObject(i) ?: continue
            val id = m.opt("id")?.toString().orEmpty()
            val author = m.optJSONArray("authors")?.optJSONObject(0)?.optString("name").orEmpty()
            val thumb = m.optJSONObject("logo")?.optString("thumbnailUrl").orEmpty()
            val modUrl = m.optJSONObject("links")?.optString("websiteUrl").orEmpty()
            list.add(
                ModSearchItem(
                    source = ModSource.CURSEFORGE,
                    id = id,
                    name = m.optString("name"),
                    author = author,
                    summary = m.optString("summary"),
                    url = modUrl,
                    thumbUrl = thumb,
                    downloads = m.optLong("downloadCount", 0L)
                )
            )
        }
        return list
    }

    suspend fun getModDetail(context: Context, item: ModSearchItem): ModDetail = withContext(Dispatchers.IO) {
        runCatching {
            when (item.source) {
                ModSource.GAMEBANANA -> detailGameBanana(item)
                ModSource.MODRINTH -> detailModrinth(item)
                ModSource.THUNDERSTORE -> detailThunderstore(context, item)
                ModSource.SPACEDOCK -> detailSpaceDock(item)
                ModSource.MODWORKSHOP -> detailModWorkshop(item)
                ModSource.NEXUS -> detailNexus(item)
                ModSource.CURSEFORGE -> detailCurseForge(item)
                else -> fallbackDetail(item)
            }
        }.getOrElse {
            AppLogger.warn("getModDetail(${item.source.key}/${item.id}) fallback: ${it.message}")
            fallbackDetail(item)
        }
    }

    internal fun filterPreviewUrls(urls: List<String>, fallbackUrl: String = ""): List<String> {
        val out = LinkedHashSet<String>()
        fun addIfClean(rawUrl: String) {
            val trimmed = rawUrl.trim()
            if (trimmed.isEmpty()) return
            val pathPart = trimmed.substringBefore('?').substringBefore('#')
            val fileName = pathPart.substringAfterLast('/')
            if (fileName.isNotEmpty() && ModRepository.isLikelyTextureImage(fileName)) return
            out.add(trimmed)
        }
        for (u in urls) addIfClean(u)
        if (out.isEmpty() && fallbackUrl.isNotBlank()) addIfClean(fallbackUrl)
        return out.toList()
    }

    private fun fallbackDetail(item: ModSearchItem): ModDetail {
        val clean = filterPreviewUrls(listOf(item.thumbUrl))
        return ModDetail(
            item = item,
            title = item.name,
            author = item.author,
            description = item.summary,
            category = item.category,
            url = item.url,
            images = clean,
            previewUrls = clean
        )
    }

    private fun detailGameBanana(item: ModSearchItem): ModDetail {
        val root = JSONObject(HttpClientProvider.getText("https://gamebanana.com/apiv11/Mod/${enc(item.id)}/ProfilePage"))
        val rawImages = mutableListOf<String>()
        val imgs = root.optJSONObject("_aPreviewMedia")?.optJSONArray("_aImages")
        if (imgs != null) {
            for (i in 0 until imgs.length()) {
                val im = imgs.optJSONObject(i) ?: continue
                val b = im.optString("_sBaseUrl").trimEnd('/')
                val f = im.optString("_sFile").ifBlank { im.optString("_sFile530") }.ifBlank { im.optString("_sFile220") }
                if (b.isNotBlank() && f.isNotBlank()) rawImages.add("$b/$f")
            }
        }
        val cleanImages = filterPreviewUrls(rawImages, item.thumbUrl)

        val files = mutableListOf<ModSearchFile>()
        val filesRaw = root.opt("_aFiles")
        fun addF(fObj: JSONObject) {
            val n = fObj.optString("_sFile")
            val u = fObj.optString("_sDownloadUrl")
            if (n.isNotBlank() && u.isNotBlank()) files.add(ModSearchFile(n, u, fObj.optLong("_nFilesize", 0L)))
        }
        if (filesRaw is JSONArray) {
            for (i in 0 until filesRaw.length()) filesRaw.optJSONObject(i)?.let(::addF)
        } else if (filesRaw is JSONObject) {
            filesRaw.keys().forEach { k -> filesRaw.optJSONObject(k)?.let(::addF) }
        }

        val licenseHtml = root.optString("_sLicense")
        val license = stripHtml(stripHtml(licenseHtml)).trim()
        return ModDetail(
            item = item,
            title = root.optString("_sName").ifBlank { item.name },
            author = root.optJSONObject("_aSubmitter")?.optString("_sName")?.ifBlank { item.author } ?: item.author,
            description = stripHtml(root.optString("_sText").ifBlank { root.optString("_sDescription") }).ifBlank { item.summary },
            license = license,
            category = root.optJSONObject("_aCategory")?.optString("_sName")?.ifBlank { item.category } ?: item.category,
            url = root.optString("_sProfileUrl").ifBlank { item.url },
            images = cleanImages,
            previewUrls = cleanImages,
            files = files
        )
    }

    private fun detailModrinth(item: ModSearchItem): ModDetail {
        val proj = JSONObject(HttpClientProvider.getText("https://api.modrinth.com/v2/project/${enc(item.id)}"))
        val rawImages = mutableListOf<String>()
        val gal = proj.optJSONArray("gallery")
        if (gal != null) {
            for (i in 0 until gal.length()) {
                val u = gal.optJSONObject(i)?.optString("url").orEmpty()
                if (u.isNotBlank()) rawImages.add(u)
            }
        }
        val iconUrl = proj.optString("icon_url")
        val cleanImages = filterPreviewUrls(rawImages, iconUrl.ifBlank { item.thumbUrl })

        val vers = JSONArray(HttpClientProvider.getText("https://api.modrinth.com/v2/project/${enc(item.id)}/version"))
        val files = mutableListOf<ModSearchFile>()
        for (i in 0 until minOf(5, vers.length())) {
            val fArr = vers.optJSONObject(i)?.optJSONArray("files") ?: continue
            for (j in 0 until fArr.length()) {
                val f = fArr.optJSONObject(j) ?: continue
                val n = f.optString("filename")
                val u = f.optString("url")
                if (n.isNotBlank() && u.isNotBlank()) files.add(ModSearchFile(n, u, f.optLong("size", 0L)))
            }
        }
        return ModDetail(
            item = item,
            title = proj.optString("title").ifBlank { item.name },
            author = item.author,
            description = stripHtml(proj.optString("body").ifBlank { proj.optString("description") }),
            license = proj.optJSONObject("license")?.optString("id").orEmpty(),
            updated = proj.optString("updated").take(10),
            category = item.category,
            url = item.url,
            images = cleanImages,
            previewUrls = cleanImages,
            files = files
        )
    }

    private fun detailThunderstore(context: Context, item: ModSearchItem): ModDetail {
        val parts = item.id.split('/', limit = 2)
        val comm = parts.getOrNull(0).orEmpty()
        val fullName = parts.getOrNull(1).orEmpty()
        val cache = File(context.cacheDir, "ts_${comm.replace(Regex("[^a-zA-Z0-9_-]"), "_")}.json")
        val raw = if (cache.isFile) cache.readText(Charsets.UTF_8)
        else HttpClientProvider.getText("https://thunderstore.io/c/${enc(comm)}/api/v1/package/")
        val arr = JSONArray(raw)
        val files = mutableListOf<ModSearchFile>()
        for (i in 0 until arr.length()) {
            val p = arr.optJSONObject(i) ?: continue
            if (p.optString("full_name").equals(fullName, true)) {
                val v0 = p.optJSONArray("versions")?.optJSONObject(0)
                if (v0 != null) {
                    val dl = v0.optString("download_url")
                    val fn = "${v0.optString("full_name").ifBlank { fullName }}.zip"
                    if (dl.isNotBlank()) files.add(ModSearchFile(fn, dl, v0.optLong("file_size", 0L)))
                }
                break
            }
        }
        return fallbackDetail(item).copy(files = files)
    }

    private fun detailSpaceDock(item: ModSearchItem): ModDetail {
        val root = JSONObject(HttpClientProvider.getText("https://spacedock.info/api/mod/${enc(item.id)}"))
        val vers = root.optJSONArray("versions") ?: JSONArray()
        val files = mutableListOf<ModSearchFile>()
        for (i in 0 until minOf(10, vers.length())) {
            val v = vers.optJSONObject(i) ?: continue
            val fv = v.optString("friendly_version")
            val dp = v.optString("download_path").ifBlank { "/mod/${item.id}/download/${enc(fv)}" }
            val u = if (dp.startsWith("/")) "https://spacedock.info$dp" else dp
            val fn = "${item.name.ifBlank { "mod_${item.id}" }}-${fv.ifBlank { "latest" }}.zip"
            files.add(ModSearchFile(fn, u, v.optLong("file_size", 0L)))
        }
        val bgRaw = root.optString("background")
        val bgUrl = if (bgRaw.startsWith("/")) "https://spacedock.info$bgRaw" else bgRaw
        val cleanImages = filterPreviewUrls(listOf(bgUrl), item.thumbUrl)
        return fallbackDetail(item).copy(
            description = stripHtml(root.optString("description")).ifBlank { item.summary },
            license = root.optString("license"),
            images = cleanImages,
            previewUrls = cleanImages,
            files = files
        )
    }

    private fun detailModWorkshop(item: ModSearchItem): ModDetail {
        val raw = HttpClientProvider.getText("https://api.modworkshop.net/mods/${enc(item.id)}/files")
        val arr = if (raw.trimStart().startsWith("[")) JSONArray(raw) else JSONObject(raw).optJSONArray("data") ?: JSONArray()
        val files = mutableListOf<ModSearchFile>()
        for (i in 0 until arr.length()) {
            val f = arr.optJSONObject(i) ?: continue
            val fid = f.opt("id")?.toString().orEmpty()
            val n = f.optString("name").ifBlank { f.optString("file_name") }.ifBlank { "mod_$fid.zip" }
            var u = f.optString("download_url").ifBlank { f.optString("url") }.ifBlank { "https://api.modworkshop.net/files/${enc(fid)}/download" }
            if (u.startsWith("/")) u = "https://api.modworkshop.net$u"
            files.add(ModSearchFile(n, u, f.optLong("file_size", f.optLong("size", 0L))))
        }
        return fallbackDetail(item).copy(files = files)
    }

    private fun detailNexus(item: ModSearchItem): ModDetail {
        val apiKey = AppPrefs.state.value.nexusApiKey
        if (apiKey.isBlank()) return fallbackDetail(item)
        val parts = item.id.split('/', limit = 2)
        val dom = parts.getOrNull(0).orEmpty()
        val modId = parts.getOrNull(1).orEmpty()
        val raw = HttpClientProvider.getText(
            "https://api.nexusmods.com/v1/games/${enc(dom)}/mods/${enc(modId)}/files.json",
            mapOf("apikey" to apiKey)
        )
        val arr = JSONObject(raw).optJSONArray("files") ?: JSONArray()
        val files = mutableListOf<ModSearchFile>()
        for (i in 0 until minOf(10, arr.length())) {
            val f = arr.optJSONObject(i) ?: continue
            val fid = f.opt("file_id")?.toString().orEmpty()
            val n = f.optString("file_name").ifBlank { f.optString("name") }
            if (fid.isBlank() || n.isBlank()) continue
            val dlJson = runCatching {
                HttpClientProvider.getText(
                    "https://api.nexusmods.com/v1/games/${enc(dom)}/mods/${enc(modId)}/files/${enc(fid)}/download_link.json",
                    mapOf("apikey" to apiKey)
                )
            }.getOrNull()
            val dlUrl = if (dlJson != null) JSONArray(dlJson).optJSONObject(0)?.optString("URI").orEmpty() else ""
            if (dlUrl.isNotBlank()) files.add(ModSearchFile(n, dlUrl, f.optLong("size_kb", 0L) * 1024L))
        }
        val extraImages = mutableListOf<String>()
        runCatching {
            val infoRaw = HttpClientProvider.getText(
                "https://api.nexusmods.com/v1/games/${enc(dom)}/mods/${enc(modId)}.json",
                mapOf("apikey" to apiKey)
            )
            val picUrl = JSONObject(infoRaw).optString("picture_url")
            if (picUrl.isNotBlank()) extraImages.add(picUrl)
        }
        val cleanImages = filterPreviewUrls(extraImages, item.thumbUrl)
        return fallbackDetail(item).copy(
            images = cleanImages,
            previewUrls = cleanImages,
            files = files
        )
    }

    private fun detailCurseForge(item: ModSearchItem): ModDetail {
        val apiKey = AppPrefs.state.value.curseforgeApiKey
        if (apiKey.isBlank()) return fallbackDetail(item)
        val raw = HttpClientProvider.getText("https://api.curseforge.com/v1/mods/${enc(item.id)}/files?pageSize=20", mapOf("x-api-key" to apiKey))
        val arr = JSONObject(raw).optJSONArray("data") ?: JSONArray()
        val files = mutableListOf<ModSearchFile>()
        for (i in 0 until arr.length()) {
            val f = arr.optJSONObject(i) ?: continue
            val fid = f.optLong("id", 0L)
            val n = f.optString("fileName")
            val u = f.optString("downloadUrl").ifBlank {
                if (fid > 0 && n.isNotBlank()) "https://mediafilez.forgecdn.net/files/${fid / 1000}/${fid % 1000}/${enc(n)}" else ""
            }
            if (n.isNotBlank() && u.isNotBlank()) files.add(ModSearchFile(n, u, f.optLong("fileLength", 0L)))
        }
        return fallbackDetail(item).copy(files = files)
    }

    @Suppress("DEPRECATION")
    fun stripHtml(input: String): String {
        if (input.isBlank()) return ""
        return Html.fromHtml(input).toString().replace(Regex("\\n{3,}"), "\n\n").trim()
    }
}
