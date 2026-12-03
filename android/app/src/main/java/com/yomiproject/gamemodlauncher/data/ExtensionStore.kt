package com.yomiproject.gamemodlauncher.data

import android.content.Context
import com.yomiproject.gamemodlauncher.core.AppLogger
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.withContext
import okhttp3.Request
import java.io.File
import java.io.FileInputStream
import java.io.FileOutputStream
import java.io.IOException
import java.net.URI
import java.security.MessageDigest

/**
 * Content-addressed SHA-256 store for extension auxiliary files.
 *
 * Layout under `filesDir/extensions/`:
 *  - `store/<aa>/<sha256>` : deduplicated immutable objects keyed by 2-hex prefix + SHA-256.
 *  - `<extId>.files`       : UTF-8 TSV index lines (`sha256\tsize\trole\tpath`).
 */
object ExtensionStore {
    private val HEX_CHARS = "0123456789abcdef".toCharArray()
    private val SHA256_REGEX = Regex("[a-f0-9]{64}")
    private val EXT_ID_REGEX = Regex("[a-z0-9_-]{1,24}")

    private lateinit var extDir: File
    private lateinit var storeDir: File

    fun init(context: Context) {
        val base = File(context.filesDir, "extensions")
        initDir(base)
    }

    fun initDir(extensionsDir: File) {
        extDir = extensionsDir.apply { mkdirs() }
        storeDir = File(extDir, "store").apply { mkdirs() }
    }

    private fun ensureInitialized() {
        check(::extDir.isInitialized && ::storeDir.isInitialized) {
            "ExtensionStore is not initialized"
        }
    }

    fun sha256Hex(file: File): String {
        val md = MessageDigest.getInstance("SHA-256")
        val buf = ByteArray(32768)
        FileInputStream(file).use { ins ->
            while (true) {
                val r = ins.read(buf)
                if (r <= 0) break
                md.update(buf, 0, r)
            }
        }
        val digest = md.digest()
        val out = CharArray(digest.size * 2)
        for (i in digest.indices) {
            val v = digest[i].toInt() and 0xFF
            out[i * 2] = HEX_CHARS[v ushr 4]
            out[i * 2 + 1] = HEX_CHARS[v and 0x0F]
        }
        return String(out)
    }

    fun objectFile(sha256: String): File {
        ensureInitialized()
        val clean = normalizeSha256(sha256)
        val prefix = clean.substring(0, 2)
        return File(File(storeDir, prefix), clean)
    }

    suspend fun fetch(f: ExtFileDef): File = withContext(Dispatchers.IO) {
        ensureInitialized()
        val sha = normalizeSha256(f.sha256)
        val obj = objectFile(sha)
        if (obj.isFile && (f.size <= 0L || obj.length() == f.size)) {
            val existingSha = runCatching { sha256Hex(obj) }.getOrNull()
            if (existingSha == sha) {
                return@withContext obj
            }
        }

        val url = f.url.trim()
        require(url.isNotEmpty()) { "Missing download URL for ${f.path} ($sha)" }

        val parent = obj.parentFile ?: storeDir
        parent.mkdirs()
        val part = File(parent, "$sha.part.${System.nanoTime()}")
        try {
            if (url.startsWith("file:", ignoreCase = true)) {
                val src = File(URI(url))
                if (!src.isFile) throw IOException("Local file not found: $url")
                FileInputStream(src).use { ins ->
                    FileOutputStream(part).use { out ->
                        ins.copyTo(out, 32768)
                    }
                }
            } else {
                val req = Request.Builder()
                    .url(url)
                    .header("User-Agent", HttpClientProvider.userAgent)
                    .build()
                HttpClientProvider.client.newCall(req).execute().use { resp ->
                    if (!resp.isSuccessful) {
                        throw IOException("HTTP ${resp.code} downloading ${f.path}")
                    }
                    val body = resp.body ?: throw IOException("Empty response body for ${f.path}")
                    body.byteStream().use { ins ->
                        FileOutputStream(part).use { out ->
                            ins.copyTo(out, 32768)
                        }
                    }
                }
            }

            if (f.size > 0L && part.length() != f.size) {
                throw IOException("Size mismatch for ${f.path}: expected ${f.size}, got ${part.length()}")
            }
            val actualSha = sha256Hex(part)
            if (actualSha != sha) {
                throw IOException("SHA-256 mismatch for ${f.path}: expected $sha, got $actualSha")
            }

            if (obj.exists()) obj.delete()
            if (!part.renameTo(obj)) {
                part.copyTo(obj, overwrite = true)
                part.delete()
            }
            obj
        } catch (t: Throwable) {
            runCatching { part.delete() }
            throw t
        }
    }

    suspend fun installFiles(extId: String, files: List<ExtFileDef>) = withContext(Dispatchers.IO) {
        ensureInitialized()
        validateExtId(extId)
        val indexFile = File(extDir, "$extId.files")
        if (files.isEmpty()) {
            if (indexFile.exists()) indexFile.delete()
            return@withContext
        }

        val lines = ArrayList<String>(files.size)
        for (f in files) {
            val cleanPath = sanitizeRelPath(f.path)
            val sha = normalizeSha256(f.sha256)
            val cleanRole = sanitizeTsvField(f.role.ifBlank { "data" })
            val obj = fetch(f.copy(path = cleanPath, sha256 = sha, role = cleanRole))
            val actualSize = if (f.size > 0L) f.size else obj.length()
            lines.add("$sha\t$actualSize\t$cleanRole\t$cleanPath")
        }

        val tmpIndex = File(extDir, "$extId.files.part")
        tmpIndex.writeText(lines.joinToString("\n", postfix = "\n"), Charsets.UTF_8)
        if (indexFile.exists()) indexFile.delete()
        if (!tmpIndex.renameTo(indexFile)) {
            tmpIndex.copyTo(indexFile, overwrite = true)
            tmpIndex.delete()
        }
    }

    fun filesOf(extId: String): List<ExtFileDef> {
        if (!::extDir.isInitialized || !EXT_ID_REGEX.matches(extId)) return emptyList()
        val indexFile = File(extDir, "$extId.files")
        if (!indexFile.isFile) return emptyList()
        val out = mutableListOf<ExtFileDef>()
        runCatching {
            indexFile.readLines(Charsets.UTF_8).forEach { line ->
                if (line.isBlank()) return@forEach
                val parts = line.split('\t')
                if (parts.size < 4) return@forEach
                val sha = parts[0].trim().lowercase()
                val size = parts[1].trim().toLongOrNull() ?: 0L
                val role = parts[2].trim().ifBlank { "data" }
                val path = parts[3].trim()
                if (SHA256_REGEX.matches(sha) && path.isNotEmpty() && !path.contains("..")) {
                    out.add(ExtFileDef(path = path, sha256 = sha, url = "", role = role, size = size))
                }
            }
        }
        return out
    }

    fun filePath(extId: String, relPath: String): String? {
        if (!::extDir.isInitialized) return null
        val target = normalizeRelPath(relPath)
        val entry = filesOf(extId).firstOrNull { normalizeRelPath(it.path) == target } ?: return null
        val obj = runCatching { objectFile(entry.sha256) }.getOrNull() ?: return null
        return if (obj.isFile) obj.absolutePath else null
    }

    fun fileByRole(extId: String, role: String): String? {
        if (!::extDir.isInitialized) return null
        val entry = filesOf(extId).firstOrNull { it.role.equals(role, ignoreCase = true) } ?: return null
        val obj = runCatching { objectFile(entry.sha256) }.getOrNull() ?: return null
        return if (obj.isFile) obj.absolutePath else null
    }

    fun readText(extId: String, relPath: String): String? {
        val path = filePath(extId, relPath) ?: return null
        return runCatching { File(path).readText(Charsets.UTF_8) }.getOrNull()
    }

    fun uninstallIndex(extId: String) {
        if (!::extDir.isInitialized || !EXT_ID_REGEX.matches(extId)) return
        runCatching { File(extDir, "$extId.files").delete() }
    }

    fun gc(): Int {
        if (!::extDir.isInitialized || !::storeDir.isInitialized) return 0
        val referenced = HashSet<String>()
        val indexFiles = extDir.listFiles { f -> f.isFile && f.name.endsWith(".files") } ?: emptyArray()
        for (idx in indexFiles) {
            val extId = idx.name.removeSuffix(".files")
            for (entry in filesOf(extId)) {
                referenced.add(entry.sha256.lowercase())
            }
        }

        var deleted = 0
        val buckets = storeDir.listFiles() ?: emptyArray()
        for (bucket in buckets) {
            if (!bucket.isDirectory) {
                if (bucket.isFile && bucket.delete()) deleted++
                continue
            }
            val files = bucket.listFiles() ?: emptyArray()
            for (obj in files) {
                if (!obj.isFile) continue
                val name = obj.name.lowercase()
                if (name.contains(".part") || !referenced.contains(name)) {
                    if (obj.delete()) deleted++
                }
            }
            if (bucket.listFiles()?.isEmpty() == true) {
                bucket.delete()
            }
        }
        if (deleted > 0) {
            AppLogger.info("ExtensionStore.gc() deleted $deleted orphaned objects")
        }
        return deleted
    }

    fun getStats(): ExtStoreStats {
        if (!::extDir.isInitialized || !::storeDir.isInitialized) return ExtStoreStats()

        var objects = 0
        var totalBytes = 0L
        val diskSizes = HashMap<String, Long>()
        val buckets = storeDir.listFiles() ?: emptyArray()
        for (bucket in buckets) {
            if (!bucket.isDirectory) continue
            val files = bucket.listFiles() ?: emptyArray()
            for (obj in files) {
                if (!obj.isFile) continue
                val name = obj.name.lowercase()
                if (!SHA256_REGEX.matches(name)) continue
                val len = obj.length()
                objects++
                totalBytes += len
                diskSizes[name] = len
            }
        }

        var references = 0
        val refCounts = HashMap<String, Int>()
        val declaredSizes = HashMap<String, Long>()
        val indexFiles = extDir.listFiles { f -> f.isFile && f.name.endsWith(".files") } ?: emptyArray()
        for (idx in indexFiles) {
            val extId = idx.name.removeSuffix(".files")
            for (entry in filesOf(extId)) {
                val sha = entry.sha256.lowercase()
                references++
                refCounts[sha] = (refCounts[sha] ?: 0) + 1
                if (entry.size > 0L && !declaredSizes.containsKey(sha)) {
                    declaredSizes[sha] = entry.size
                }
            }
        }

        var shared = 0
        var savedBytes = 0L
        for ((sha, count) in refCounts) {
            if (count > 1) {
                shared++
                val sz = diskSizes[sha] ?: declaredSizes[sha] ?: 0L
                savedBytes += (count - 1).toLong() * sz
            }
        }

        return ExtStoreStats(
            objects = objects,
            references = references,
            shared = shared,
            bytes = totalBytes,
            savedBytes = savedBytes
        )
    }

    private fun normalizeSha256(raw: String): String {
        val clean = raw.trim().lowercase()
        require(SHA256_REGEX.matches(clean)) { "Invalid sha256: $raw" }
        return clean
    }

    private fun validateExtId(extId: String) {
        require(EXT_ID_REGEX.matches(extId)) { "Invalid extension id: $extId" }
    }

    private fun normalizeRelPath(path: String): String {
        return path.trim().replace('\\', '/').trimStart('/').removePrefix("./")
    }

    private fun sanitizeRelPath(path: String): String {
        val clean = normalizeRelPath(path)
        require(clean.isNotEmpty() && !clean.contains("..") && !clean.contains('\t') && !clean.contains('\n')) {
            "Unsafe relative path: $path"
        }
        return clean
    }

    private fun sanitizeTsvField(value: String): String {
        return value.replace('\t', ' ').replace('\n', ' ').replace('\r', ' ').trim()
    }
}
