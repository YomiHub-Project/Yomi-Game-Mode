package com.yomiproject.gamemodlauncher.core

import com.github.junrar.Junrar
import org.apache.commons.compress.archivers.sevenz.SevenZFile
import org.apache.commons.compress.archivers.tar.TarArchiveInputStream
import org.apache.commons.compress.archivers.zip.ZipArchiveInputStream
import org.apache.commons.compress.compressors.gzip.GzipCompressorInputStream
import java.io.BufferedInputStream
import java.io.File
import java.io.FileInputStream
import java.io.FileOutputStream
import java.io.IOException

enum class ArchiveType {
    ZIP, SEVEN_Z, RAR, TAR_GZ, TAR, UNKNOWN
}

object ArchiveExtractor {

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

        if (header.size >= 263 &&
            header[257] == 'u'.code.toByte() && header[258] == 's'.code.toByte() &&
            header[259] == 't'.code.toByte() && header[260] == 'a'.code.toByte() &&
            header[261] == 'r'.code.toByte()
        ) return ArchiveType.TAR

        return ArchiveType.UNKNOWN
    }

    fun detectFormat(file: File): ArchiveType {
        if (!file.isFile || file.length() < 2) return ArchiveType.UNKNOWN
        val buf = ByteArray(minOf(512, file.length().toInt()))
        FileInputStream(file).use { it.read(buf) }
        val byMagic = detectFormat(buf)
        if (byMagic != ArchiveType.UNKNOWN) return byMagic
        val lower = file.name.lowercase()
        return when {
            lower.endsWith(".zip") || lower.endsWith(".fantome") -> ArchiveType.ZIP
            lower.endsWith(".7z") -> ArchiveType.SEVEN_Z
            lower.endsWith(".rar") -> ArchiveType.RAR
            lower.endsWith(".tar.gz") || lower.endsWith(".tgz") -> ArchiveType.TAR_GZ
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
        return when (fmt) {
            ArchiveType.ZIP -> extractZip(archiveFile, destDir)
            ArchiveType.SEVEN_Z -> extract7z(archiveFile, destDir)
            ArchiveType.RAR -> extractRar(archiveFile, destDir)
            ArchiveType.TAR_GZ -> extractTarGz(archiveFile, destDir)
            ArchiveType.TAR -> extractTar(archiveFile, destDir)
            ArchiveType.UNKNOWN -> throw IOException("Unsupported or corrupted archive: ${archiveFile.name}")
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
        val lower = fileName.lowercase()
        for (ext in listOf(".tar.gz", ".tar.xz", ".tar.bz2", ".zip", ".7z", ".rar", ".tgz", ".tar", ".fantome")) {
            if (lower.endsWith(ext)) return fileName.dropLast(ext.length)
        }
        val dot = fileName.lastIndexOf('.')
        return if (dot > 0) fileName.substring(0, dot) else fileName
    }
}
