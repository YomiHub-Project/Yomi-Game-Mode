package com.yomiproject.gamemodlauncher.ext.gi

import com.yomiproject.gamemodlauncher.data.ExtensionStore
import org.json.JSONArray
import org.json.JSONObject
import java.io.File
import java.util.Locale

data class GiFixChange(
    val file: String,
    val line: Int,
    val tag: String,
    val from: String,
    val to: String
)

data class GiFixReport(
    val filesScanned: Int,
    val filesChanged: Int,
    val changes: List<GiFixChange>,
    val notes: List<String>,
    val backupDir: String = ""
)

/**
 * Genshin Impact specific mod repair routines (4.1 VertexLimitRaise + 7.2 Hash & VG Remap).
 * Data tables are loaded from ExtensionStore (`data/fix_gi41.json` and `data/fix_gi72.json`).
 */
object GiModFixer {
    const val EXT_ID = "gi"
    const val FIX_GI41_PATH = "data/fix_gi41.json"
    const val FIX_GI72_PATH = "data/fix_gi72.json"
    const val GI72_REMAP_MARKER = "_yomi_gi72_remap.txt"
    private const val BAK_SUFFIX = ".yomi.bak"
    private const val FIX_BACKUP_DIR = "_yomi_fix_backup"

    private data class Gi41Row(
        val positionVb: String,
        val oldDrawVb: String,
        val newDrawVb: String,
        val name: String
    )

    private data class Gi72Hash(
        val oldH: String,
        val newH: String,
        val name: String
    )

    private data class Gi72Group(
        val version: String,
        val rows: List<Gi72Hash>
    )

    private data class Gi72Remap(
        val trigger: String,
        val name: String,
        val map: IntArray
    )

    private data class PendingBytesEdit(
        val file: File,
        val relPath: String,
        val dir: File,
        val remapName: String,
        val origBytes: ByteArray,
        val outBytes: ByteArray
    )

    fun isGi41Available(): Boolean = ExtensionStore.filePath(EXT_ID, FIX_GI41_PATH) != null

    fun isGi72Available(): Boolean = ExtensionStore.filePath(EXT_ID, FIX_GI72_PATH) != null

    fun runGi41(modDir: File, dryRun: Boolean = false): GiFixReport {
        if (!modDir.isDirectory) {
            return GiFixReport(0, 0, emptyList(), listOf("Thư mục mod không tồn tại."))
        }
        val json = ExtensionStore.readText(EXT_ID, FIX_GI41_PATH)
        if (json.isNullOrBlank()) {
            return GiFixReport(
                filesScanned = 0,
                filesChanged = 0,
                changes = emptyList(),
                notes = listOf("Thiếu $FIX_GI41_PATH trong ExtensionStore. Hãy cập nhật hoặc cài lại extension Genshin Impact.")
            )
        }
        return runGi41(modDir, json, dryRun)
    }

    fun runGi41(modDir: File, fixJson: String, dryRun: Boolean = false): GiFixReport {
        if (!modDir.isDirectory) {
            return GiFixReport(0, 0, emptyList(), listOf("Thư mục mod không tồn tại."))
        }
        val rows = parseGi41Rows(fixJson)
        if (rows.isEmpty()) {
            return GiFixReport(0, 0, emptyList(), listOf("Bảng fix_gi41.json trống hoặc không hợp lệ."))
        }

        val iniFiles = collectAllInis(modDir)
        var filesScanned = 0
        var filesChanged = 0
        val changes = mutableListOf<GiFixChange>()
        val notes = mutableListOf<String>()

        for (ini in iniFiles) {
            val rel = relativeUnixPath(modDir, ini)
            val bytes = runCatching { ini.readBytes() }.getOrNull()
            if (bytes == null) {
                notes.add("$rel: không đọc được — bỏ qua")
                continue
            }
            if (isUtf16LeBom(bytes)) {
                notes.add("$rel: UTF-16 — bỏ qua")
                continue
            }
            filesScanned++

            val hasBom = isUtf8Bom(bytes)
            val bodyStart = if (hasBom) 3 else 0
            val bodyText = String(bytes, bodyStart, bytes.size - bodyStart, Charsets.UTF_8)
            val eol = if (bodyText.contains("\r\n")) "\r\n" else "\n"
            val low = asciiLower(bodyText)

            val hits = ArrayList<Gi41Row>()
            for (r in rows) {
                if (r.oldDrawVb.isNotEmpty() && low.contains(r.oldDrawVb)) {
                    hits.add(r)
                }
            }
            val byPos = hits.isEmpty()
            if (byPos) {
                for (r in rows) {
                    if (r.positionVb.isNotEmpty() && low.contains(r.positionVb)) {
                        hits.add(r)
                    }
                }
            }
            if (hits.isEmpty()) continue

            var counter = count41FixSections(bodyText)
            val added = HashSet<String>()
            val extra = StringBuilder()
            val baseLineCount = countLines(bodyText)

            for (r in hits) {
                val nv = r.newDrawVb
                if (low.contains(nv) || added.contains(nv)) {
                    notes.add("$rel: đã có hash 4.1 của ${r.name} — bỏ qua")
                    continue
                }
                added.add(nv)
                if (extra.isEmpty() && bodyText.isNotEmpty() && !bodyText.endsWith("\n")) {
                    extra.append(eol)
                }
                extra.append(eol)
                    .append("; 4.1 Character Fix (").append(r.name).append(") - GB 14912 SilentNightSound, via Yomi").append(eol)
                    .append("[TextureOverride41FixVertexLimitRaise").append(counter).append("]").append(eol)
                    .append("hash = ").append(nv).append(eol)
                counter++
                changes.add(
                    GiFixChange(
                        file = rel,
                        line = baseLineCount,
                        tag = "FIX-41",
                        from = if (byPos) "position ${r.positionVb}" else "draw vb ${r.oldDrawVb}",
                        to = "hash = $nv  (${r.name})"
                    )
                )
            }

            if (extra.isNotEmpty()) {
                if (!dryRun) {
                    val outBody = bodyText + extra.toString()
                    val outBodyBytes = outBody.toByteArray(Charsets.UTF_8)
                    val outBytes = if (hasBom) {
                        byteArrayOf(0xEF.toByte(), 0xBB.toByte(), 0xBF.toByte()) + outBodyBytes
                    } else {
                        outBodyBytes
                    }
                    val bak = File(ini.absolutePath + BAK_SUFFIX)
                    if (!bak.exists()) {
                        ini.copyTo(bak, overwrite = false)
                    }
                    ini.writeBytes(outBytes)
                }
                filesChanged++
            }
        }

        if (changes.isEmpty() && notes.isEmpty()) {
            notes.add("Không có gì cần sửa.")
        }
        return GiFixReport(filesScanned, filesChanged, changes, notes)
    }

    fun runGi72(modDir: File, dryRun: Boolean = false): GiFixReport {
        if (!modDir.isDirectory) {
            return GiFixReport(0, 0, emptyList(), listOf("Thư mục mod không tồn tại."))
        }
        val json = ExtensionStore.readText(EXT_ID, FIX_GI72_PATH)
        if (json.isNullOrBlank()) {
            return GiFixReport(
                filesScanned = 0,
                filesChanged = 0,
                changes = emptyList(),
                notes = listOf("Thiếu $FIX_GI72_PATH trong ExtensionStore. Hãy cập nhật hoặc cài lại extension Genshin Impact.")
            )
        }
        return runGi72(modDir, json, dryRun)
    }

    fun runGi72(modDir: File, fixJson: String, dryRun: Boolean = false): GiFixReport {
        if (!modDir.isDirectory) {
            return GiFixReport(0, 0, emptyList(), listOf("Thư mục mod không tồn tại."))
        }
        val parsed = parseGi72Data(fixJson)
        val groups = parsed.first
        val remaps = parsed.second
        if (groups.isEmpty() && remaps.isEmpty()) {
            return GiFixReport(0, 0, emptyList(), listOf("Bảng fix_gi72.json trống hoặc không hợp lệ."))
        }

        val iniFiles = collectAllInis(modDir)
        var filesScanned = 0
        val changes = mutableListOf<GiFixChange>()
        val notes = mutableListOf<String>()
        val pendingInis = mutableListOf<PendingBytesEdit>()
        val remapDirs = LinkedHashMap<String, Gi72Remap>()

        for (ini in iniFiles) {
            val rel = relativeUnixPath(modDir, ini)
            val bytes = runCatching { ini.readBytes() }.getOrNull()
            if (bytes == null) {
                notes.add("$rel: không đọc được — bỏ qua")
                continue
            }
            if (isUtf16LeBom(bytes)) {
                notes.add("$rel: UTF-16 — bỏ qua")
                continue
            }
            filesScanned++

            val hasBom = isUtf8Bom(bytes)
            val bodyStart = if (hasBom) 3 else 0
            val origBody = String(bytes, bodyStart, bytes.size - bodyStart, Charsets.UTF_8)
            var data = origBody
            var low = asciiLower(origBody)

            fun runGroup(gi: Int) {
                val g = groups[gi]
                for (row in g.rows) {
                    if (row.oldH.isEmpty()) continue
                    val oldLow = asciiLower(row.oldH)
                    val firstPos = low.indexOf(oldLow)
                    if (firstPos < 0) continue
                    if (row.oldH.equals(row.newH, ignoreCase = true)) {
                        notes.add("$rel: đã cập nhật ${g.version}")
                        return
                    }
                    val line = lineNumberAt(data, firstPos)
                    val sbData = StringBuilder(data.length)
                    val sbLow = StringBuilder(low.length)
                    val newLow = asciiLower(row.newH)
                    var cursor = 0
                    var count = 0
                    var q = firstPos
                    while (q >= 0) {
                        sbData.append(data, cursor, q).append(row.newH)
                        sbLow.append(low, cursor, q).append(newLow)
                        cursor = q + oldLow.length
                        count++
                        q = low.indexOf(oldLow, cursor)
                    }
                    sbData.append(data, cursor, data.length)
                    sbLow.append(low, cursor, low.length)
                    data = sbData.toString()
                    low = sbLow.toString()

                    val nameSuffix = if (row.name.isNotEmpty()) "  (${row.name})" else ""
                    val countSuffix = if (count > 1) " x$count" else ""
                    changes.add(
                        GiFixChange(
                            file = rel,
                            line = line,
                            tag = "FIX-${g.version}",
                            from = row.oldH,
                            to = "${row.newH}$nameSuffix$countSuffix"
                        )
                    )
                }
            }

            if (groups.isNotEmpty()) {
                runGroup(0)
            }
            for (rm in remaps) {
                if (rm.trigger.isNotEmpty() && low.contains(rm.trigger)) {
                    val slash = rel.lastIndexOf('/')
                    val relDir = if (slash >= 0) rel.substring(0, slash) else ""
                    if (!remapDirs.containsKey(relDir)) {
                        remapDirs[relDir] = rm
                    }
                    break
                }
            }
            for (gi in 1 until groups.size) {
                runGroup(gi)
            }

            if (data != origBody) {
                val outBodyBytes = data.toByteArray(Charsets.UTF_8)
                val outBytes = if (hasBom) {
                    byteArrayOf(0xEF.toByte(), 0xBB.toByte(), 0xBF.toByte()) + outBodyBytes
                } else {
                    outBodyBytes
                }
                pendingInis.add(PendingBytesEdit(ini, rel, ini.parentFile ?: modDir, "", bytes, outBytes))
            }
        }

        val pendingBufs = mutableListOf<PendingBytesEdit>()
        for ((relDir, rm) in remapDirs) {
            val dir = if (relDir.isEmpty()) modDir else File(modDir, relDir)
            if (File(dir, GI72_REMAP_MARKER).exists()) {
                val prefix = if (relDir.isEmpty()) "" else "$relDir: "
                notes.add("${prefix}đã ánh xạ VG ${rm.name} trước đó — bỏ qua")
                continue
            }
            val candidates = dir.listFiles()
                ?.filter { f ->
                    if (!f.isFile) return@filter false
                    val ln = f.name.lowercase(Locale.ROOT)
                    ln.contains("blend") && ln.contains(".buf") && !ln.endsWith(".bak")
                }
                ?.sortedBy { it.name.lowercase(Locale.ROOT) }
                ?: emptyList()

            var found = 0
            for (bufFile in candidates) {
                val bufRel = if (relDir.isEmpty()) bufFile.name else "$relDir/${bufFile.name}"
                val origBuf = runCatching { bufFile.readBytes() }.getOrNull()
                if (origBuf == null || origBuf.isEmpty() || origBuf.size % 32 != 0) {
                    notes.add("$bufRel: tệp blend không hợp lệ (không chia hết 32 byte) — bỏ qua")
                    continue
                }
                val newBuf = origBuf.copyOf()
                var changed = 0
                var i = 0
                while (i < origBuf.size) {
                    for (x in 0..3) {
                        val wBits = readIntLE(origBuf, i + x * 4)
                        val w = java.lang.Float.intBitsToFloat(wBits)
                        val idx = readIntLE(origBuf, i + 16 + x * 4)
                        val idxUnsigned = idx.toLong() and 0xFFFFFFFFL
                        if (w != 0.0f && idxUnsigned >= 0L && idxUnsigned < rm.map.size.toLong()) {
                            val ni = rm.map[idxUnsigned.toInt()]
                            if (ni != idx) changed++
                            writeIntLE(newBuf, i + 16 + x * 4, ni)
                        }
                    }
                    i += 32
                }
                found++
                changes.add(
                    GiFixChange(
                        file = bufRel,
                        line = 0,
                        tag = "REMAP-41",
                        from = "VG ${rm.name}",
                        to = "$changed chỉ số"
                    )
                )
                pendingBufs.add(PendingBytesEdit(bufFile, bufRel, dir, rm.name, origBuf, newBuf))
            }

            if (found == 0) {
                val prefix = if (relDir.isEmpty()) "" else "$relDir: "
                notes.add("${prefix}có hash của ${rm.name} nhưng không thấy tệp *blend*.buf")
            }
        }

        if (changes.isEmpty() && notes.isEmpty()) {
            notes.add("Không có gì cần sửa.")
        }

        val filesChanged = pendingInis.size + pendingBufs.size
        if (!dryRun && filesChanged > 0) {
            for (edit in pendingInis) {
                val bak = File(edit.file.absolutePath + BAK_SUFFIX)
                if (!bak.exists()) {
                    edit.file.copyTo(bak, overwrite = false)
                }
                edit.file.writeBytes(edit.outBytes)
            }
            val remappedDirsWritten = HashMap<String, String>()
            for (edit in pendingBufs) {
                val bak = File(edit.file.absolutePath + BAK_SUFFIX)
                if (!bak.exists()) {
                    edit.file.copyTo(bak, overwrite = false)
                }
                edit.file.writeBytes(edit.outBytes)
                val dirKey = edit.dir.absolutePath
                if (!remappedDirsWritten.containsKey(dirKey)) {
                    remappedDirsWritten[dirKey] = edit.remapName
                }
            }
            for ((dirPath, remapName) in remappedDirsWritten) {
                File(File(dirPath), GI72_REMAP_MARKER).writeText(
                    "GB 16433 VG remap $remapName (Yomi)\n",
                    Charsets.UTF_8
                )
            }
        }

        return GiFixReport(filesScanned, filesChanged, changes, notes)
    }

    fun restoreGiBackups(modDir: File): Int {
        if (!modDir.isDirectory) return 0
        var restored = 0
        val baks = mutableListOf<File>()
        val markers = mutableListOf<File>()

        fun walk(dir: File, depth: Int) {
            if (depth > 8) return
            val children = dir.listFiles() ?: return
            for (f in children) {
                val n = f.name
                if (f.isDirectory) {
                    if (!n.equals(FIX_BACKUP_DIR, ignoreCase = true) && !n.equals("__MACOSX", ignoreCase = true)) {
                        walk(f, depth + 1)
                    }
                } else if (f.isFile) {
                    val ln = n.lowercase(Locale.ROOT)
                    if (ln.endsWith(".ini$BAK_SUFFIX") || ln.endsWith(".buf$BAK_SUFFIX")) {
                        baks.add(f)
                    } else if (n == GI72_REMAP_MARKER) {
                        markers.add(f)
                    }
                }
            }
        }
        walk(modDir, 0)

        for (bak in baks) {
            val p = bak.absolutePath
            val orig = File(p.substring(0, p.length - BAK_SUFFIX.length))
            val ok = runCatching {
                bak.copyTo(orig, overwrite = true)
                bak.delete()
                true
            }.getOrElse { false }
            if (ok) restored++
        }
        for (marker in markers) {
            runCatching { marker.delete() }
        }
        return restored
    }

    private fun parseGi41Rows(jsonText: String): List<Gi41Row> {
        return runCatching {
            val root = JSONObject(jsonText)
            val arr = root.optJSONArray("rows") ?: JSONArray()
            val out = ArrayList<Gi41Row>(arr.length())
            for (i in 0 until arr.length()) {
                val row = arr.optJSONArray(i) ?: continue
                if (row.length() < 4) continue
                val pos = asciiLower(row.optString(0, "").trim())
                val oldVb = asciiLower(row.optString(1, "").trim())
                val newVb = asciiLower(row.optString(2, "").trim())
                val name = row.optString(3, "").trim()
                if (newVb.isEmpty() || (oldVb.isEmpty() && pos.isEmpty())) continue
                out.add(Gi41Row(pos, oldVb, newVb, name))
            }
            out
        }.getOrElse { emptyList() }
    }

    private fun parseGi72Data(jsonText: String): Pair<List<Gi72Group>, List<Gi72Remap>> {
        return runCatching {
            val root = JSONObject(jsonText)
            val groupsArr = root.optJSONArray("groups") ?: JSONArray()
            val groups = ArrayList<Gi72Group>(groupsArr.length())
            for (i in 0 until groupsArr.length()) {
                val obj = groupsArr.optJSONObject(i) ?: continue
                val version = obj.optString("version", "").trim()
                val rowsArr = obj.optJSONArray("rows") ?: JSONArray()
                val rows = ArrayList<Gi72Hash>(rowsArr.length())
                for (j in 0 until rowsArr.length()) {
                    val r = rowsArr.optJSONArray(j) ?: continue
                    if (r.length() < 2) continue
                    val oldH = r.optString(0, "").trim()
                    val newH = r.optString(1, "").trim()
                    val name = if (r.length() >= 3) r.optString(2, "").trim() else ""
                    if (oldH.isNotEmpty() && newH.isNotEmpty()) {
                        rows.add(Gi72Hash(oldH, newH, name))
                    }
                }
                groups.add(Gi72Group(version, rows))
            }

            val remapsArr = root.optJSONArray("remaps") ?: JSONArray()
            val remaps = ArrayList<Gi72Remap>(remapsArr.length())
            for (i in 0 until remapsArr.length()) {
                val obj = remapsArr.optJSONObject(i) ?: continue
                val trigger = asciiLower(obj.optString("trigger", "").trim())
                val name = obj.optString("name", "").trim()
                val mapArr = obj.optJSONArray("map") ?: continue
                val map = IntArray(mapArr.length())
                for (j in 0 until mapArr.length()) {
                    map[j] = mapArr.optInt(j, j)
                }
                if (trigger.isNotEmpty() && map.isNotEmpty()) {
                    remaps.add(Gi72Remap(trigger, name, map))
                }
            }
            groups to remaps
        }.getOrElse { emptyList<Gi72Group>() to emptyList() }
    }

    private fun collectAllInis(modDir: File): List<File> {
        val out = mutableListOf<File>()
        fun walk(dir: File, depth: Int) {
            if (depth > 8) return
            val children = dir.listFiles()?.sortedBy { it.name.lowercase(Locale.ROOT) } ?: return
            for (f in children) {
                val n = f.name
                if (f.isDirectory) {
                    if (!n.equals(FIX_BACKUP_DIR, ignoreCase = true) &&
                        !n.equals("__MACOSX", ignoreCase = true) &&
                        !n.startsWith(".")
                    ) {
                        walk(f, depth + 1)
                    }
                } else if (f.isFile) {
                    val ln = n.lowercase(Locale.ROOT)
                    if (ln.endsWith(".ini") && !ln.endsWith(BAK_SUFFIX)) {
                        out.add(f)
                    }
                }
            }
        }
        walk(modDir, 0)
        return out
    }

    private fun count41FixSections(text: String): Int {
        var count = 0
        for (line in text.lineSequence()) {
            val trimmed = line.trim().lowercase(Locale.ROOT)
            if (trimmed.startsWith("[textureoverride41fixvertexlimitraise")) {
                count++
            }
        }
        return count
    }

    private fun countLines(text: String): Int {
        if (text.isEmpty()) return 1
        var count = 1
        for (i in text.indices) {
            if (text[i] == '\n') count++
        }
        return count
    }

    private fun lineNumberAt(text: String, pos: Int): Int {
        var line = 1
        val limit = if (pos < text.length) pos else text.length
        for (i in 0 until limit) {
            if (text[i] == '\n') line++
        }
        return line
    }

    private fun relativeUnixPath(root: File, file: File): String {
        return file.relativeTo(root).path.replace('\\', '/')
    }

    private fun asciiLower(s: String): String {
        val out = CharArray(s.length)
        for (i in s.indices) {
            val c = s[i]
            out[i] = if (c in 'A'..'Z') (c.code - 'A'.code + 'a'.code).toChar() else c
        }
        return String(out)
    }

    private fun isUtf16LeBom(bytes: ByteArray): Boolean {
        return bytes.size >= 2 && bytes[0] == 0xFF.toByte() && bytes[1] == 0xFE.toByte()
    }

    private fun isUtf8Bom(bytes: ByteArray): Boolean {
        return bytes.size >= 3 &&
            bytes[0] == 0xEF.toByte() &&
            bytes[1] == 0xBB.toByte() &&
            bytes[2] == 0xBF.toByte()
    }

    private fun readIntLE(buf: ByteArray, offset: Int): Int {
        return (buf[offset].toInt() and 0xFF) or
            ((buf[offset + 1].toInt() and 0xFF) shl 8) or
            ((buf[offset + 2].toInt() and 0xFF) shl 16) or
            ((buf[offset + 3].toInt() and 0xFF) shl 24)
    }

    private fun writeIntLE(buf: ByteArray, offset: Int, value: Int) {
        buf[offset] = (value and 0xFF).toByte()
        buf[offset + 1] = ((value ushr 8) and 0xFF).toByte()
        buf[offset + 2] = ((value ushr 16) and 0xFF).toByte()
        buf[offset + 3] = ((value ushr 24) and 0xFF).toByte()
    }
}
