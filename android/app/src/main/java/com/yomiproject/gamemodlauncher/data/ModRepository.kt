package com.yomiproject.gamemodlauncher.data

import android.content.Context
import android.net.Uri
import androidx.documentfile.provider.DocumentFile
import com.yomiproject.gamemodlauncher.core.AppLogger
import com.yomiproject.gamemodlauncher.core.AppPrefs
import com.yomiproject.gamemodlauncher.core.ArchiveExtractor
import com.yomiproject.gamemodlauncher.core.ModIniTools
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.async
import kotlinx.coroutines.awaitAll
import kotlinx.coroutines.coroutineScope
import kotlinx.coroutines.sync.Semaphore
import kotlinx.coroutines.sync.withPermit
import kotlinx.coroutines.withContext
import org.json.JSONArray
import org.json.JSONObject
import java.io.File
import java.io.FileOutputStream
import java.net.URLEncoder
import java.util.Locale
import java.util.concurrent.ConcurrentHashMap
import java.util.zip.ZipEntry
import java.util.zip.ZipOutputStream

object ModRepository {
    private const val DISABLED_PREFIX = "DISABLED_"
    private const val UPDATE_CACHE_TTL_MS = 60_000L
    private val PREVIEW_IMAGE_EXTS = setOf("png", "jpg", "jpeg", "webp", "gif")
    private val TEXTURE_IMAGE_SUBSTRINGS = listOf(
        "diffuse", "normalmap", "lightmap", "metalmap",
        "shadowramp", "shadow_ramp", "texcoord", "position", "blend",
        "_ib", "_vb"
    )

    internal data class ModUpdateCandidate(
        val mod: ModItem,
        val modId: String,
        val installedTime: Long,
        val installedFile: String
    )

    private data class CachedGbFiles(
        val fetchedAtMs: Long,
        val files: List<Pair<Long, ModSearchFile>>
    )

    private val gbUpdateCache = ConcurrentHashMap<String, CachedGbFiles>()

    fun clearUpdateCache() {
        gbUpdateCache.clear()
    }

    fun isLikelyTextureImage(fileName: String): Boolean {
        val base = fileName.substringAfterLast('/').substringAfterLast('\\').trim()
        if (base.isEmpty()) return false
        val low = base.lowercase(Locale.ROOT)
        if (low.endsWith(".dds")) return true
        for (sub in TEXTURE_IMAGE_SUBSTRINGS) {
            if (low.contains(sub)) return true
        }
        val stemNoExt = base.substringBeforeLast('.', base)
        if (stemNoExt.equals("lut", ignoreCase = true)) return true
        return splitTokenWords(stemNoExt).any { it == "lut" }
    }

    private fun splitTokenWords(s: String): List<String> {
        val out = mutableListOf<String>()
        val cur = StringBuilder()
        fun flush() {
            if (cur.isNotEmpty()) {
                out.add(cur.toString().lowercase(Locale.ROOT))
                cur.clear()
            }
        }
        for (i in s.indices) {
            val c = s[i]
            if (!c.isLetterOrDigit()) {
                flush()
                continue
            }
            if (cur.isNotEmpty()) {
                val prev = cur[cur.length - 1]
                val nextIsLower = i + 1 < s.length && s[i + 1].isLowerCase()
                val split = (c.isUpperCase() && prev.isLowerCase()) ||
                    (c.isDigit() != prev.isDigit()) ||
                    (c.isUpperCase() && prev.isUpperCase() && nextIsLower)
                if (split) flush()
            }
            cur.append(c)
        }
        flush()
        return out
    }

    fun collectPreviewPaths(modDir: File): List<String> {
        if (!modDir.isDirectory) return emptyList()
        data class PreviewCandidate(
            val priority: Int,
            val depth: Int,
            val relLower: String,
            val absPath: String
        )
        val found = mutableListOf<PreviewCandidate>()
        fun walk(dir: File, depth: Int) {
            if (depth > 4) return
            val children = dir.listFiles() ?: return
            for (f in children) {
                val n = f.name
                if (f.isDirectory) {
                    if (!n.startsWith(".") &&
                        !n.equals("__MACOSX", ignoreCase = true) &&
                        !n.equals("_yomi_fix_backup", ignoreCase = true)
                    ) {
                        walk(f, depth + 1)
                    }
                } else if (f.isFile && !n.startsWith(".")) {
                    val ext = f.extension.lowercase(Locale.ROOT)
                    if (ext in PREVIEW_IMAGE_EXTS && !isLikelyTextureImage(n)) {
                        val stem = f.nameWithoutExtension.lowercase(Locale.ROOT)
                        val priority = when {
                            stem == "preview" -> 0
                            stem == "thumb" || stem == "thumbnail" -> 1
                            stem == "cover" -> 2
                            stem.startsWith("preview") || stem.startsWith("thumb") || stem.startsWith("cover") -> 3
                            else -> 4
                        }
                        val rel = f.relativeTo(modDir).path.replace('\\', '/')
                        found.add(PreviewCandidate(priority, depth, rel.lowercase(Locale.ROOT), f.absolutePath))
                    }
                }
            }
        }
        walk(modDir, 0)
        found.sortWith(compareBy({ it.priority }, { it.depth }, { it.relLower }))
        return found.map { it.absPath }
    }

    fun getGameModsDir(context: Context, gameId: String): File {
        val root = File(context.filesDir, "YomiMods")
        val dir = File(root, "$gameId/Mods")
        if (!dir.exists()) dir.mkdirs()
        return dir
    }

    fun getGamePresetsDir(context: Context, gameId: String): File {
        val root = File(context.filesDir, "YomiMods")
        val dir = File(root, "$gameId/Presets")
        if (!dir.exists()) dir.mkdirs()
        return dir
    }

    fun getGamePlaylistsDir(context: Context, gameId: String): File {
        val root = File(context.filesDir, "YomiMods")
        val dir = File(root, "$gameId/Playlists")
        if (!dir.exists()) dir.mkdirs()
        return dir
    }

    suspend fun scanMods(context: Context, gameId: String): List<ModItem> = withContext(Dispatchers.IO) {
        val modsDir = getGameModsDir(context, gameId)
        val dirs = modsDir.listFiles()?.filter { it.isDirectory && !it.name.startsWith(".") }
            ?.sortedBy { stripDisabled(it.name).lowercase() }
            ?: return@withContext emptyList()
        val hashDb = runCatching { CatalogRepository.getCachedHashDb(context, gameId) }.getOrElse { emptyMap() }

        dirs.map { dir ->
            val enabled = !isDisabledFolder(dir.name)
            val display = stripDisabled(dir.name)
            var iniCount = 0
            var fileCount = 0
            var sizeBytes = 0L
            var hasPak = false
            val keys = LinkedHashSet<String>()
            var groupName = ""

            dir.walkTopDown().maxDepth(4).forEach { f ->
                if (f.isFile) {
                    fileCount++
                    sizeBytes += f.length()
                    val lname = f.name.lowercase()
                    if (lname.endsWith(".pak") || lname.endsWith(".utoc") || lname.endsWith(".ucas")) {
                        hasPak = true
                    }
                    if (lname.endsWith(".ini") && !lname.endsWith(".yomi.bak")) {
                        iniCount++
                        if (keys.size < 6) {
                            runCatching {
                                f.bufferedReader().useLines { lines ->
                                    for (line in lines.take(200)) {
                                        val tr = line.trim()
                                        if (tr.startsWith("key", ignoreCase = true) && tr.contains("=")) {
                                            val kv = tr.substringAfter("=").trim()
                                            if (kv.isNotEmpty() && kv.length <= 24) keys.add(kv)
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
            val previewPaths = collectPreviewPaths(dir)
            val previewPath = previewPaths.firstOrNull()

            var sourceUrl = ""
            var downloadPageUrl = ""
            var sourceModId = ""
            val metaFile = File(dir, ".yomi_source.json")
            if (metaFile.isFile) {
                runCatching {
                    val m = JSONObject(metaFile.readText(Charsets.UTF_8))
                    sourceUrl = m.optString("pageUrl").ifBlank { m.optString("sourceUrl") }
                    downloadPageUrl = m.optString("downloadUrl").ifBlank { m.optString("downloadPageUrl") }
                    sourceModId = m.optString("modId")
                    groupName = m.optString("category")
                }
            } else {
                val srcTxt = File(dir, "source_url.txt")
                if (srcTxt.isFile) {
                    val lines = srcTxt.readLines().map { it.trim() }.filter { it.isNotEmpty() }
                    sourceUrl = lines.getOrNull(0) ?: ""
                    downloadPageUrl = lines.getOrNull(1) ?: sourceUrl
                }
            }

            val character = if (hashDb.isNotEmpty()) {
                runCatching { ModIniTools.detectCharacter(dir, hashDb) }.getOrElse { "" }
            } else ""
            val modTypeTag = when {
                iniCount > 0 -> "3dmigoto"
                hasPak -> "pak"
                else -> ""
            }

            ModItem(
                folderName = dir.name,
                displayName = display,
                path = dir.absolutePath,
                enabled = enabled,
                iniCount = iniCount,
                fileCount = fileCount,
                sizeBytes = sizeBytes,
                keysSummary = keys.joinToString(", "),
                groupName = groupName,
                sourceUrl = sourceUrl,
                downloadPageUrl = downloadPageUrl,
                sourceModId = sourceModId,
                previewPath = previewPath,
                previewPaths = previewPaths,
                character = character,
                modTypeTag = modTypeTag
            )
        }
    }

    fun isDisabledFolder(name: String): Boolean {
        val low = name.lowercase()
        return low.startsWith("disabled ") || low.startsWith("disabled_") || low == "disabled"
    }

    fun stripDisabled(name: String): String {
        val low = name.lowercase()
        return when {
            low.startsWith("disabled ") -> name.substring(9)
            low.startsWith("disabled_") -> name.substring(9)
            else -> name
        }
    }

    suspend fun setModEnabled(context: Context, gameId: String, item: ModItem, enable: Boolean): Boolean =
        withContext(Dispatchers.IO) {
            val modsDir = getGameModsDir(context, gameId)
            val current = File(modsDir, item.folderName)
            if (!current.exists()) return@withContext false
            val base = stripDisabled(item.folderName)
            val targetName = if (enable) base else "$DISABLED_PREFIX$base"
            if (current.name == targetName) return@withContext true
            val target = File(modsDir, targetName)
            if (target.exists()) return@withContext false
            val ok = current.renameTo(target)
            if (ok) AppLogger.info("Mod '${base}' ($gameId) -> ${if (enable) "ENABLED" else "DISABLED"}")
            ok
        }

    suspend fun setAllEnabled(context: Context, gameId: String, enable: Boolean): Int =
        withContext(Dispatchers.IO) {
            val mods = scanMods(context, gameId)
            var changed = 0
            for (m in mods) {
                if (m.enabled != enable && setModEnabled(context, gameId, m, enable)) changed++
            }
            changed
        }

    suspend fun deleteMod(context: Context, gameId: String, item: ModItem): Boolean =
        withContext(Dispatchers.IO) {
            val modsDir = getGameModsDir(context, gameId)
            val target = File(modsDir, item.folderName)
            val ok = target.deleteRecursively()
            if (ok) AppLogger.info("Deleted mod '${item.displayName}' ($gameId)")
            ok
        }

    suspend fun importArchiveFromUri(
        context: Context,
        gameId: String,
        uri: Uri,
        displayFileName: String,
        sourceUrl: String = "",
        downloadPageUrl: String = "",
        modId: String = "",
        sourceKey: String = ""
    ): Result<ModItem?> = withContext(Dispatchers.IO) {
        runCatching {
            val tmpFile = File(context.cacheDir, "import_${System.currentTimeMillis()}_${sanitizeName(displayFileName)}")
            context.contentResolver.openInputStream(uri)?.use { input ->
                FileOutputStream(tmpFile).use { out -> input.copyTo(out, 65536) }
            } ?: throw IllegalStateException("Cannot open URI stream")
            try {
                importArchiveFile(context, gameId, tmpFile, displayFileName, sourceUrl, downloadPageUrl, modId, sourceKey)
            } finally {
                tmpFile.delete()
            }
        }
    }

    fun importArchiveFile(
        context: Context,
        gameId: String,
        archiveFile: File,
        originalName: String = archiveFile.name,
        sourceUrl: String = "",
        downloadPageUrl: String = "",
        modId: String = "",
        sourceKey: String = "",
        category: String = ""
    ): ModItem? {
        val modsDir = getGameModsDir(context, gameId)
        val stage = File(context.cacheDir, "stage_${System.currentTimeMillis()}")
        stage.mkdirs()
        try {
            ArchiveExtractor.extract(archiveFile, stage)
            val entries = stage.listFiles()?.filter { it.name != "__MACOSX" } ?: emptyList()
            val contentRoot = if (entries.size == 1 && entries[0].isDirectory) entries[0] else stage

            val baseName = sanitizeName(
                if (entries.size == 1 && entries[0].isDirectory) entries[0].name
                else ArchiveExtractor.stripArchiveExtension(originalName)
            )
            var targetDir = File(modsDir, baseName)
            var idx = 2
            while (targetDir.exists()) {
                targetDir = File(modsDir, "${baseName}_$idx")
                idx++
            }
            contentRoot.copyRecursively(targetDir, overwrite = true)

            if (sourceUrl.isNotBlank() || downloadPageUrl.isNotBlank() || modId.isNotBlank() || sourceKey.isNotBlank()) {
                writeSourceMetadata(targetDir, sourceUrl, downloadPageUrl, modId, sourceKey, originalName, category)
            }
            mirrorToSafIfConfigured(context, gameId, targetDir)
            val hashDb = runCatching { CatalogRepository.getCachedHashDb(context, gameId) }.getOrElse { emptyMap() }
            val character = if (hashDb.isNotEmpty()) {
                runCatching { ModIniTools.detectCharacter(targetDir, hashDb) }.getOrElse { "" }
            } else ""
            val iniCount = targetDir.walkTopDown().count {
                it.isFile && it.name.lowercase().endsWith(".ini") && !it.name.lowercase().endsWith(".yomi.bak")
            }
            val previewPaths = collectPreviewPaths(targetDir)
            AppLogger.info("Imported mod '${targetDir.name}' into $gameId")
            return ModItem(
                folderName = targetDir.name,
                displayName = targetDir.name,
                path = targetDir.absolutePath,
                enabled = true,
                iniCount = iniCount,
                fileCount = targetDir.walkTopDown().count { it.isFile },
                sizeBytes = targetDir.walkTopDown().filter { it.isFile }.sumOf { it.length() },
                groupName = category,
                sourceUrl = sourceUrl,
                downloadPageUrl = downloadPageUrl,
                sourceModId = modId,
                previewPath = previewPaths.firstOrNull(),
                previewPaths = previewPaths,
                character = character
            )
        } finally {
            stage.deleteRecursively()
        }
    }

    suspend fun importFolderFromUri(context: Context, gameId: String, treeUri: Uri): Result<String> =
        withContext(Dispatchers.IO) {
            runCatching {
                val doc = DocumentFile.fromTreeUri(context, treeUri)
                    ?: throw IllegalArgumentException("Invalid folder URI")
                val name = sanitizeName(doc.name ?: "ImportedMod_${System.currentTimeMillis()}")
                val modsDir = getGameModsDir(context, gameId)
                var target = File(modsDir, name)
                var idx = 2
                while (target.exists()) {
                    target = File(modsDir, "${name}_$idx")
                    idx++
                }
                target.mkdirs()
                copyDocTree(context, doc, target)
                AppLogger.info("Imported folder mod '${target.name}' into $gameId")
                target.name
            }
        }

    private fun copyDocTree(context: Context, src: DocumentFile, dst: File) {
        for (child in src.listFiles()) {
            val childName = child.name ?: continue
            if (child.isDirectory) {
                val sub = File(dst, childName).apply { mkdirs() }
                copyDocTree(context, child, sub)
            } else if (child.isFile) {
                val out = File(dst, childName)
                context.contentResolver.openInputStream(child.uri)?.use { input ->
                    FileOutputStream(out).use { fos -> input.copyTo(fos, 65536) }
                }
            }
        }
    }

    fun writeSourceMetadata(
        modDir: File,
        sourceUrl: String,
        downloadPageUrl: String,
        modId: String,
        sourceKey: String,
        fileName: String = "",
        category: String = ""
    ) {
        val pageUrl = sourceUrl.ifBlank { downloadPageUrl }
        val dlUrl = downloadPageUrl.ifBlank { sourceUrl }
        val txt = buildString {
            if (pageUrl.isNotBlank()) appendLine(pageUrl)
            if (dlUrl.isNotBlank()) appendLine(dlUrl)
        }
        if (txt.isNotBlank()) {
            File(modDir, "source_url.txt").writeText(txt, Charsets.UTF_8)
        }
        val now = System.currentTimeMillis()
        val meta = JSONObject()
            .put("source", sourceKey)
            .put("pageUrl", pageUrl)
            .put("downloadUrl", dlUrl)
            .put("fileName", fileName)
            .put("time", now)
            .put("modId", modId)
            .put("category", category)
            .put("sourceUrl", pageUrl)
            .put("downloadPageUrl", dlUrl)
            .put("installedAt", now)
        File(modDir, ".yomi_source.json").writeText(meta.toString(2), Charsets.UTF_8)
    }

    private fun mirrorToSafIfConfigured(context: Context, gameId: String, modDir: File) {
        val uriStr = AppPrefs.state.value.storageTreeUri ?: return
        runCatching {
            val root = DocumentFile.fromTreeUri(context, Uri.parse(uriStr)) ?: return
            val gameDoc = root.findFile(gameId) ?: root.createDirectory(gameId) ?: return
            val modsDoc = gameDoc.findFile("Mods") ?: gameDoc.createDirectory("Mods") ?: return
            val targetDoc = modsDoc.findFile(modDir.name) ?: modsDoc.createDirectory(modDir.name) ?: return
            copyFileTreeToDoc(context, modDir, targetDoc)
        }.onFailure {
            AppLogger.warn("SAF mirror skipped: ${it.message}")
        }
    }

    private fun copyFileTreeToDoc(context: Context, src: File, dst: DocumentFile) {
        src.listFiles()?.forEach { f ->
            if (f.isDirectory) {
                val sub = dst.findFile(f.name) ?: dst.createDirectory(f.name) ?: return@forEach
                copyFileTreeToDoc(context, f, sub)
            } else if (f.isFile) {
                val existing = dst.findFile(f.name)
                existing?.delete()
                val outDoc = dst.createFile("application/octet-stream", f.name) ?: return@forEach
                context.contentResolver.openOutputStream(outDoc.uri)?.use { os ->
                    f.inputStream().use { it.copyTo(os, 65536) }
                }
            }
        }
    }

    suspend fun exportModToZip(context: Context, item: ModItem): Result<File> = withContext(Dispatchers.IO) {
        runCatching {
            val srcDir = File(item.path)
            require(srcDir.isDirectory) { "Mod folder not found" }
            val exportDir = File(context.filesDir, "exports").apply { mkdirs() }
            val zipFile = File(exportDir, "${sanitizeName(item.displayName)}.zip")
            ZipOutputStream(FileOutputStream(zipFile)).use { zos ->
                srcDir.walkTopDown().forEach { f ->
                    if (f.isFile) {
                        val rel = f.relativeTo(srcDir).path.replace('\\', '/')
                        zos.putNextEntry(ZipEntry("${item.displayName}/$rel"))
                        f.inputStream().use { it.copyTo(zos, 65536) }
                        zos.closeEntry()
                    }
                }
            }
            zipFile
        }
    }

    // Presets
    fun listPresets(context: Context, gameId: String): List<PresetItem> {
        val dir = getGamePresetsDir(context, gameId)
        return dir.listFiles()?.filter { it.isFile && it.name.endsWith(".txt") }
            ?.sortedBy { it.name.lowercase() }
            ?.map { f ->
                val mods = f.readLines().map { it.trim() }.filter { it.isNotEmpty() }
                PresetItem(f.nameWithoutExtension, mods)
            } ?: emptyList()
    }

    suspend fun savePreset(context: Context, gameId: String, name: String): PresetItem = withContext(Dispatchers.IO) {
        val clean = sanitizeName(name)
        val enabledMods = scanMods(context, gameId).filter { it.enabled }.map { it.displayName }
        val file = File(getGamePresetsDir(context, gameId), "$clean.txt")
        file.writeText(enabledMods.joinToString("\n"), Charsets.UTF_8)
        AppLogger.info("Saved preset '$clean' ($gameId, ${enabledMods.size} mods)")
        PresetItem(clean, enabledMods)
    }

    suspend fun applyPreset(context: Context, gameId: String, preset: PresetItem): Int = withContext(Dispatchers.IO) {
        val want = preset.modNames.map { it.lowercase() }.toSet()
        val mods = scanMods(context, gameId)
        var changed = 0
        for (m in mods) {
            val shouldEnable = m.displayName.lowercase() in want
            if (m.enabled != shouldEnable && setModEnabled(context, gameId, m, shouldEnable)) changed++
        }
        AppLogger.info("Applied preset '${preset.name}' ($gameId): $changed changes")
        changed
    }

    fun deletePreset(context: Context, gameId: String, name: String) {
        File(getGamePresetsDir(context, gameId), "${sanitizeName(name)}.txt").delete()
    }

    // Playlists (.yomiplaylist.json)
    suspend fun exportPlaylistJson(context: Context, gameId: String, name: String): File = withContext(Dispatchers.IO) {
        val clean = sanitizeName(name)
        val mods = scanMods(context, gameId).filter { it.enabled }
        val arr = JSONArray()
        for (m in mods) {
            arr.put(
                JSONObject()
                    .put("name", m.displayName)
                    .put("sourceUrl", m.sourceUrl)
                    .put("downloadPageUrl", m.downloadPageUrl)
                    .put("modId", m.sourceModId)
            )
        }
        val root = JSONObject()
            .put("schema", 1)
            .put("gameId", gameId)
            .put("name", clean)
            .put("mods", arr)
        val out = File(getGamePlaylistsDir(context, gameId), "$clean.yomiplaylist.json")
        out.writeText(root.toString(2), Charsets.UTF_8)
        out
    }

    fun listPlaylists(context: Context, gameId: String): List<File> {
        return getGamePlaylistsDir(context, gameId)
            .listFiles()?.filter { it.isFile && it.name.endsWith(".yomiplaylist.json") }
            ?.sortedBy { it.name.lowercase() }
            ?: emptyList()
    }

    suspend fun applyPlaylist(context: Context, gameId: String, file: File): Pair<Int, List<String>> =
        withContext(Dispatchers.IO) {
            val root = JSONObject(file.readText(Charsets.UTF_8))
            val arr = root.optJSONArray("mods") ?: JSONArray()
            val wantNames = mutableListOf<String>()
            for (i in 0 until arr.length()) {
                val obj = arr.optJSONObject(i) ?: continue
                val n = obj.optString("name").trim()
                if (n.isNotEmpty()) wantNames.add(n)
            }
            val mods = scanMods(context, gameId)
            val existingLower = mods.map { it.displayName.lowercase() }.toSet()
            val missing = wantNames.filter { it.lowercase() !in existingLower }
            val wantSet = wantNames.map { it.lowercase() }.toSet()
            var changed = 0
            for (m in mods) {
                val shouldEnable = m.displayName.lowercase() in wantSet
                if (m.enabled != shouldEnable && setModEnabled(context, gameId, m, shouldEnable)) changed++
            }
            changed to missing
        }

    suspend fun checkAllModUpdates(context: Context, gameId: String): List<Pair<ModItem, ModSearchFile>> =
        checkGameBananaUpdates(context, gameId)

    suspend fun checkGameBananaUpdates(context: Context, gameId: String): List<Pair<ModItem, ModSearchFile>> =
        withContext(Dispatchers.IO) {
            val mods = scanMods(context, gameId)
            val candidates = mutableListOf<ModUpdateCandidate>()
            for (m in mods) {
                val metaFile = File(m.path, ".yomi_source.json")
                if (!metaFile.isFile) continue
                val meta = runCatching { JSONObject(metaFile.readText(Charsets.UTF_8)) }.getOrNull() ?: continue
                val sourceKey = meta.optString("source")
                val modId = meta.optString("modId").ifBlank { m.sourceModId }.trim()
                if (!sourceKey.equals("gamebanana", ignoreCase = true) || modId.isBlank()) continue
                val installedTime = meta.optLong("time", meta.optLong("installedAt", 0L))
                val installedFile = meta.optString("fileName")
                candidates.add(ModUpdateCandidate(m, modId, installedTime, installedFile))
            }
            checkGameBananaUpdatesBatch(candidates, useCache = true) { modId ->
                val encodedId = URLEncoder.encode(modId, "UTF-8")
                HttpClientProvider.getText("https://gamebanana.com/apiv11/Mod/$encodedId/ProfilePage")
            }
        }

    internal fun parseGameBananaFilesJson(rawJson: String): List<Pair<Long, ModSearchFile>> {
        val root = JSONObject(rawJson)
        val filesRaw = root.opt("_aFiles")
        val candidates = mutableListOf<Pair<Long, ModSearchFile>>()
        fun collectFile(fObj: JSONObject) {
            val name = fObj.optString("_sFile")
            val dlUrl = fObj.optString("_sDownloadUrl")
            if (name.isNotBlank() && dlUrl.isNotBlank()) {
                val tsMs = fObj.optLong("_tsDateAdded", 0L) * 1000L
                val size = fObj.optLong("_nFilesize", 0L)
                candidates.add(tsMs to ModSearchFile(name, dlUrl, size))
            }
        }
        if (filesRaw is JSONArray) {
            for (i in 0 until filesRaw.length()) filesRaw.optJSONObject(i)?.let(::collectFile)
        } else if (filesRaw is JSONObject) {
            filesRaw.keys().forEach { k -> filesRaw.optJSONObject(k)?.let(::collectFile) }
        }
        return candidates
    }

    internal suspend fun checkGameBananaUpdatesBatch(
        candidates: List<ModUpdateCandidate>,
        useCache: Boolean = true,
        fetchProfilePage: suspend (String) -> String
    ): List<Pair<ModItem, ModSearchFile>> {
        if (candidates.isEmpty()) return emptyList()
        val uniqueModIds = candidates.map { it.modId }.distinct()
        val now = System.currentTimeMillis()
        val batchMap = HashMap<String, List<Pair<Long, ModSearchFile>>>()
        val toFetch = mutableListOf<String>()

        for (id in uniqueModIds) {
            val cached = if (useCache) gbUpdateCache[id] else null
            if (cached != null && (now - cached.fetchedAtMs) in 0L until UPDATE_CACHE_TTL_MS) {
                batchMap[id] = cached.files
            } else {
                toFetch.add(id)
            }
        }

        if (toFetch.isNotEmpty()) {
            val sem = Semaphore(4)
            val fetchedPairs = coroutineScope {
                toFetch.map { modId ->
                    async {
                        sem.withPermit {
                            val parsed = runCatching {
                                parseGameBananaFilesJson(fetchProfilePage(modId))
                            }.onFailure {
                                AppLogger.warn("checkGameBananaUpdates($modId) failed: ${it.message}")
                            }.getOrNull()
                            modId to parsed
                        }
                    }
                }.awaitAll()
            }
            val fetchedAt = System.currentTimeMillis()
            for ((modId, parsed) in fetchedPairs) {
                if (parsed != null) {
                    batchMap[modId] = parsed
                    if (useCache) {
                        gbUpdateCache[modId] = CachedGbFiles(fetchedAt, parsed)
                    }
                }
            }
        }

        val updates = mutableListOf<Pair<ModItem, ModSearchFile>>()
        for (c in candidates) {
            val files = batchMap[c.modId]
            if (files == null || files.isEmpty()) continue
            val best = files.maxByOrNull { it.first } ?: files.first()
            val bestTs = best.first
            val bestFile = best.second
            val isNewer = when {
                c.installedTime > 0L && bestTs > 0L ->
                    bestTs > c.installedTime || (c.installedFile.isNotBlank() && bestFile.name != c.installedFile && bestTs >= c.installedTime)
                c.installedFile.isNotBlank() -> bestFile.name != c.installedFile
                else -> true
            }
            if (isNewer) {
                updates.add(c.mod.copy(hasUpdate = true, sourceModId = c.modId) to bestFile)
            }
        }
        return updates
    }

    suspend fun reapplyAll(context: Context, gameId: String): Int = withContext(Dispatchers.IO) {
        val mods = scanMods(context, gameId)
        var applied = 0
        for (m in mods) {
            if (m.enabled) {
                mirrorToSafIfConfigured(context, gameId, File(m.path))
                applied++
            }
        }
        AppLogger.info("Reapplied $applied active mods ($gameId)")
        applied
    }

    fun sanitizeName(raw: String): String {
        val cleaned = raw.replace(Regex("[\\\\/:*?\"<>|]"), "_").trim().trim('.')
        return if (cleaned.isEmpty() || cleaned == "." || cleaned == "..") "mod_${System.currentTimeMillis()}" else cleaned
    }
}
