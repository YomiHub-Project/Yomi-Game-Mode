package com.yomiproject.gamemodlauncher.core

import com.github.junrar.Junrar
import org.apache.commons.compress.archivers.sevenz.SevenZFile
import org.apache.commons.compress.archivers.tar.TarArchiveInputStream
import org.apache.commons.compress.archivers.zip.ZipArchiveInputStream
import org.apache.commons.compress.compressors.bzip2.BZip2CompressorInputStream
import org.apache.commons.compress.compressors.gzip.GzipCompressorInputStream
import org.apache.commons.compress.compressors.xz.XZCompressorInputStream
import java.io.BufferedInputStream
import java.io.File
import java.io.FileInputStream
import java.io.FileOutputStream
import java.io.IOException
import java.util.Locale

enum class ArchiveType {
    ZIP, SEVEN_Z, RAR, TAR_GZ, TAR_XZ, TAR_BZ2, TAR, SPLIT_FIRST, SPLIT_LATER, UNKNOWN
}

object ArchiveExtractor {

    private val SPLIT_LATER_NUMBERED = Regex("""\.(00[2-9]|0[1-9]\d|[1-9]\d\d)$""")
    private val SPLIT_FIRST_PART_RAR = Regex("""\.part0*1\.rar$""")
    private val SPLIT_LATER_PART_RAR = Regex("""\.part(0*[2-9]|[1-9]\d+)\.rar$""")
    private val SPLIT_LATER_R_VOL = Regex("""\.r\d{2}$""")

    private fun isSplitFirstName(lower: String): Boolean {
        return lower.endsWith(".001") || SPLIT_FIRST_PART_RAR.containsMatchIn(lower)
    }

    private fun isSplitLaterName(lower: String): Boolean {
        return SPLIT_LATER_NUMBERED.containsMatchIn(lower) ||
            SPLIT_LATER_PART_RAR.containsMatchIn(lower) ||
            SPLIT_LATER_R_VOL.containsMatchIn(lower)
    }

    fun detectFormat(header: ByteArray): ArchiveType {
        if (header.size >= 4 &&
            header[0] == 0x50.toByte() && header[1] == 0x4B.toByte() &&
            (header[2] == 0x03.toByte() || header[2] == 0x05.toByte() || header[2] == 0x07.toByte())
        ) return ArchiveType.ZIP

        if (header.size >= 6 &&
            header[0] == 0x37.toByte() && header[1] == 0x7A.toByte() &&
            header[2] == 0xBC.toByte() && header[3] == 0xAF.toByte() &&
            header[4] == 0x27.toByte() && header[5] == 0x1C.toByte()
        ) return ArchiveType.SEVEN_Z

        if (header.size >= 4 &&
            header[0] == 0x52.toByte() && header[1] == 0x61.toByte() &&
            header[2] == 0x72.toByte() && header[3] == 0x21.toByte()
        ) return ArchiveType.RAR

        if (header.size >= 2 && header[0] == 0x1F.toByte() && header[1] == 0x8B.toByte()) {
            return ArchiveType.TAR_GZ
        }

        if (header.size >= 6 &&
            header[0] == 0xFD.toByte() && header[1] == 0x37.toByte() &&
            header[2] == 0x7A.toByte() && header[3] == 0x58.toByte() &&
            header[4] == 0x5A.toByte() && header[5] == 0x00.toByte()
        ) return ArchiveType.TAR_XZ

        if (header.size >= 3 &&
            header[0] == 0x42.toByte() && header[1] == 0x5A.toByte() &&
            header[2] == 0x68.toByte()
        ) return ArchiveType.TAR_BZ2

        if (header.size >= 263 &&
            header[257] == 'u'.code.toByte() && header[258] == 's'.code.toByte() &&
            header[259] == 't'.code.toByte() && header[260] == 'a'.code.toByte() &&
            header[261] == 'r'.code.toByte()
        ) return ArchiveType.TAR

        return ArchiveType.UNKNOWN
    }

    fun detectFormat(file: File): ArchiveType {
        val lower = file.name.lowercase(Locale.US)
        if (isSplitFirstName(lower)) return ArchiveType.SPLIT_FIRST
        if (isSplitLaterName(lower)) return ArchiveType.SPLIT_LATER
        if (!file.isFile || file.length() < 2) return ArchiveType.UNKNOWN
        val buf = ByteArray(minOf(512, file.length().toInt()))
        FileInputStream(file).use { it.read(buf) }
        val byMagic = detectFormat(buf)
        if (byMagic != ArchiveType.UNKNOWN) return byMagic
        return when {
            lower.endsWith(".zip") || lower.endsWith(".fantome") -> ArchiveType.ZIP
            lower.endsWith(".7z") -> ArchiveType.SEVEN_Z
            lower.endsWith(".rar") -> ArchiveType.RAR
            lower.endsWith(".tar.gz") || lower.endsWith(".tgz") -> ArchiveType.TAR_GZ
            lower.endsWith(".tar.xz") || lower.endsWith(".txz") -> ArchiveType.TAR_XZ
            lower.endsWith(".tar.bz2") || lower.endsWith(".tbz2") || lower.endsWith(".tbz") -> ArchiveType.TAR_BZ2
            lower.endsWith(".tar") -> ArchiveType.TAR
            else -> ArchiveType.UNKNOWN
        }
    }

    fun safeChild(destDir: File, entryName: String): File {
        val clean = entryName.replace('\\', '/').trimStart('/')
        if (clean.contains("..") && clean.split('/').any { it == ".." }) {
            throw SecurityException("Zip-slip blocked: $entryName")
        }
        val destCanon = destDir.canonicalPath
        val out = File(destDir, clean)
        val outCanon = out.canonicalPath
        if (outCanon != destCanon && !outCanon.startsWith(destCanon + File.separator)) {
            throw SecurityException("Zip-slip path traversal blocked: $entryName")
        }
        return out
    }

    fun extract(archiveFile: File, destDir: File): Int {
        if (!destDir.exists() && !destDir.mkdirs()) {
            throw IOException("Cannot create destination directory: ${destDir.absolutePath}")
        }
        val fmt = detectFormat(archiveFile)
        val count = when (fmt) {
            ArchiveType.SPLIT_LATER -> throw IOException(
                "Đây là phần sau của tệp chia phần — hãy chọn phần đầu .001 / .part1.rar " +
                    "(This is a later split volume — please select the first volume .001 / .part1.rar)"
            )
            ArchiveType.SPLIT_FIRST -> extractSplitFirst(archiveFile, destDir)
            else -> extractSingle(archiveFile, destDir, fmt)
        }

        // 1-level nested archive extraction: if no .ini and exactly 1 nested archive file exists, unpack it into destDir
        val files = destDir.walkTopDown()
            .filter { f ->
                f.isFile && !f.relativeTo(destDir).path.replace('\\', '/').startsWith("__MACOSX")
            }
            .toList()
        if (files.size == 1 && !files[0].name.endsWith(".ini", ignoreCase = true)) {
            val inner = files[0]
            val innerFmt = detectFormat(inner)
            if (innerFmt != ArchiveType.UNKNOWN && innerFmt != ArchiveType.SPLIT_LATER && innerFmt != ArchiveType.SPLIT_FIRST) {
                val innerParent = inner.parentFile
                val innerCount = extractSingle(inner, destDir, innerFmt)
                inner.delete()
                if (innerParent != null && innerParent != destDir && innerParent.listFiles()?.isEmpty() == true) {
                    innerParent.delete()
                }
                return innerCount
            }
        }
        return count
    }

    private fun extractSingle(file: File, destDir: File, fmt: ArchiveType = detectFormat(file)): Int {
        return when (fmt) {
            ArchiveType.ZIP -> extractZip(file, destDir)
            ArchiveType.SEVEN_Z -> extract7z(file, destDir)
            ArchiveType.RAR -> extractRar(file, destDir)
            ArchiveType.TAR_GZ -> extractTarGz(file, destDir)
            ArchiveType.TAR_XZ -> extractTarXz(file, destDir)
            ArchiveType.TAR_BZ2 -> extractTarBz2(file, destDir)
            ArchiveType.TAR -> extractTar(file, destDir)
            ArchiveType.SPLIT_FIRST, ArchiveType.SPLIT_LATER -> throw IOException("Nested split archive is not supported: ${file.name}")
            ArchiveType.UNKNOWN -> throw IOException("Unsupported or corrupted archive: ${file.name}")
        }
    }

    private fun extractSplitFirst(archiveFile: File, destDir: File): Int {
        val lower = archiveFile.name.lowercase(Locale.US)
        if (SPLIT_FIRST_PART_RAR.containsMatchIn(lower)) {
            return extractRar(archiveFile, destDir)
        }
        val parent = archiveFile.parentFile
        val prefix = archiveFile.name.dropLast(4)
        val assembled = File.createTempFile("yomi_split_", ".bin", parent ?: destDir)
        try {
            FileOutputStream(assembled).use { fos ->
                var partNum = 1
                while (true) {
                    val part = if (parent != null) {
                        File(parent, "%s.%03d".format(Locale.US, prefix, partNum))
                    } else if (partNum == 1) {
                        archiveFile
                    } else {
                        break
                    }
                    if (!part.isFile) break
                    FileInputStream(part).use { fis -> fis.copyTo(fos, 65536) }
                    partNum++
                }
            }
            val innerFmt = detectFormat(assembled)
            return extractSingle(assembled, destDir, innerFmt)
        } finally {
            assembled.delete()
        }
    }

    private fun extractZip(file: File, destDir: File): Int {
        var count = 0
        ZipArchiveInputStream(BufferedInputStream(FileInputStream(file)), "UTF-8", true, true).use { zis ->
            var entry = zis.nextEntry
            while (entry != null) {
                if (entry.name.isNotBlank()) {
                    val target = safeChild(destDir, entry.name)
                    if (entry.isDirectory) {
                        target.mkdirs()
                    } else {
                        target.parentFile?.mkdirs()
                        FileOutputStream(target).use { fos ->
                            zis.copyTo(fos, 65536)
                        }
                        count++
                    }
                }
                entry = zis.nextEntry
            }
        }
        return count
    }

    private fun extract7z(file: File, destDir: File): Int {
        var count = 0
        SevenZFile.builder().setFile(file).get().use { sz ->
            var entry = sz.nextEntry
            val buf = ByteArray(65536)
            while (entry != null) {
                if (!entry.name.isNullOrBlank()) {
                    val target = safeChild(destDir, entry.name)
                    if (entry.isDirectory) {
                        target.mkdirs()
                    } else {
                        target.parentFile?.mkdirs()
                        FileOutputStream(target).use { fos ->
                            while (true) {
                                val r = sz.read(buf)
                                if (r <= 0) break
                                fos.write(buf, 0, r)
                            }
                        }
                        count++
                    }
                }
                entry = sz.nextEntry
            }
        }
        return count
    }

    private fun extractRar(file: File, destDir: File): Int {
        val extracted = Junrar.extract(file, destDir)
        val destCanon = destDir.canonicalPath
        for (f in extracted) {
            if (!f.canonicalPath.startsWith(destCanon + File.separator) && f.canonicalPath != destCanon) {
                f.deleteRecursively()
                throw SecurityException("Zip-slip blocked in RAR: ${f.name}")
            }
        }
        return extracted.count { it.isFile }
    }

    private fun extractTarGz(file: File, destDir: File): Int {
        var count = 0
        GzipCompressorInputStream(BufferedInputStream(FileInputStream(file))).use { gzis ->
            TarArchiveInputStream(gzis).use { tis ->
                count = drainTar(tis, destDir)
            }
        }
        return count
    }

    private fun extractTarXz(file: File, destDir: File): Int {
        var count = 0
        XZCompressorInputStream(BufferedInputStream(FileInputStream(file))).use { xzis ->
            TarArchiveInputStream(xzis).use { tis ->
                count = drainTar(tis, destDir)
            }
        }
        return count
    }

    private fun extractTarBz2(file: File, destDir: File): Int {
        var count = 0
        BZip2CompressorInputStream(BufferedInputStream(FileInputStream(file))).use { bzis ->
            TarArchiveInputStream(bzis).use { tis ->
                count = drainTar(tis, destDir)
            }
        }
        return count
    }

    private fun extractTar(file: File, destDir: File): Int {
        var count = 0
        TarArchiveInputStream(BufferedInputStream(FileInputStream(file))).use { tis ->
            count = drainTar(tis, destDir)
        }
        return count
    }

    private fun drainTar(tis: TarArchiveInputStream, destDir: File): Int {
        var count = 0
        var entry = tis.nextEntry
        while (entry != null) {
            if (entry.name.isNotBlank()) {
                val target = safeChild(destDir, entry.name)
                if (entry.isDirectory) {
                    target.mkdirs()
                } else {
                    target.parentFile?.mkdirs()
                    FileOutputStream(target).use { fos ->
                        tis.copyTo(fos, 65536)
                    }
                    count++
                }
            }
            entry = tis.nextEntry
        }
        return count
    }

    fun stripArchiveExtension(fileName: String): String {
        val lower = fileName.lowercase(Locale.US)
        if (lower.endsWith(".001")) {
            val rest = fileName.dropLast(4)
            val restLower = rest.lowercase(Locale.US)
            for (innerExt in listOf(".tar.gz", ".tar.xz", ".tar.bz2", ".zip", ".7z", ".rar", ".tgz", ".txz", ".tbz2", ".tar")) {
                if (restLower.endsWith(innerExt)) return rest.dropLast(innerExt.length)
            }
            return rest
        }
        val partRar = SPLIT_FIRST_PART_RAR.find(lower)
        if (partRar != null) {
            return fileName.dropLast(partRar.value.length)
        }
        for (ext in listOf(".tar.gz", ".tar.xz", ".tar.bz2", ".zip", ".7z", ".rar", ".tgz", ".txz", ".tbz2", ".tar", ".fantome")) {
            if (lower.endsWith(ext)) return fileName.dropLast(ext.length)
        }
        val dot = fileName.lastIndexOf('.')
        return if (dot > 0) fileName.substring(0, dot) else fileName
    }
}
