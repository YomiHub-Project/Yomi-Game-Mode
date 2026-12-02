package com.yomiproject.gamemodlauncher

import com.yomiproject.gamemodlauncher.core.ArchiveExtractor
import com.yomiproject.gamemodlauncher.core.ArchiveType
import com.yomiproject.gamemodlauncher.data.ExtensionRepository
import com.yomiproject.gamemodlauncher.data.UpdateChecker
import com.yomiproject.gamemodlauncher.ui.MenuModsCatalog
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Test
import java.io.File
import java.io.FileOutputStream
import java.nio.file.Files
import java.util.zip.ZipEntry
import java.util.zip.ZipOutputStream

class YomiUnitTest {

    @Test
    fun menuModsHasExact51ItemsIn7Groups() {
        assertEquals(7, MenuModsCatalog.groups.size)
        assertEquals(listOf(7, 7, 8, 5, 11, 9, 4), MenuModsCatalog.groups.map { it.items.size })
        assertEquals(51, MenuModsCatalog.allSlots().size)
    }

    @Test
    fun archiveFormatMagicDetection() {
        assertEquals(ArchiveType.ZIP, ArchiveExtractor.detectFormat(byteArrayOf(0x50, 0x4B, 0x03, 0x04)))
        assertEquals(ArchiveType.SEVEN_Z, ArchiveExtractor.detectFormat(byteArrayOf(0x37, 0x7A, 0xBC.toByte(), 0xAF.toByte(), 0x27, 0x1C)))
        assertEquals(ArchiveType.RAR, ArchiveExtractor.detectFormat(byteArrayOf(0x52, 0x61, 0x72, 0x21)))
        assertEquals("FurinaSkin", ArchiveExtractor.stripArchiveExtension("FurinaSkin.tar.gz"))
        assertEquals("Skin_Áo_Hè", ArchiveExtractor.stripArchiveExtension("Skin_Áo_Hè.7z"))
    }

    @Test
    fun archiveExtractorUnpacksZipAndBlocksZipSlip() {
        val tmp = Files.createTempDirectory("yomi_test_zip").toFile()
        try {
            val zipFile = File(tmp, "test.zip")
            ZipOutputStream(FileOutputStream(zipFile)).use { zos ->
                zos.putNextEntry(ZipEntry("SkinA/mod.ini"))
                zos.write("[TextureOverrideTest]\nhash = deadbeef\n".toByteArray())
                zos.closeEntry()
            }
            val outDir = File(tmp, "out")
            val count = ArchiveExtractor.extract(zipFile, outDir)
            assertEquals(1, count)
            assertTrue(File(outDir, "SkinA/mod.ini").isFile)

            var blocked = false
            try {
                ArchiveExtractor.safeChild(outDir, "../../evil.txt")
            } catch (_: SecurityException) {
                blocked = true
            }
            assertTrue("Zip-slip must throw SecurityException", blocked)
        } finally {
            tmp.deleteRecursively()
        }
    }

    @Test
    fun extensionCatalogAndVersionCompare() {
        val catalogJson = """
            {
              "schema": 1,
              "extensions": [
                {
                  "id": "gi",
                  "repo": "YomiHub-Project/Genshin-Impact-Mod-Tool-Yomi",
                  "version": "1.0.3",
                  "name": {"vi": "Genshin Impact", "en": "Genshin Impact"},
                  "icon": "icons/gi.png",
                  "nsfw": false
                }
              ]
            }
        """.trimIndent()
        val list = ExtensionRepository.parseCatalogJson(
            catalogJson,
            "https://yomihub-project.github.io/Yomi-Website/game-mod/extensions.json"
        )
        assertEquals(1, list.size)
        assertEquals("https://yomihub-project.github.io/Yomi-Website/game-mod/icons/gi.png", list[0].iconUrl)
        assertTrue(ExtensionRepository.compareVersions("1.0.3", "1.0.2") > 0)
        assertFalse(ExtensionRepository.compareVersions("0.0.9", "0.0.9") > 0)
    }

    @Test
    fun updateCheckerPicksCorrectAbi() {
        val assets = listOf(
            "YomiGameModLauncher-0.0.9-armeabi-v7a.apk",
            "YomiGameModLauncher-0.0.9-arm64-v8a.apk",
            "YomiGameModLauncher-0.0.9-x86_64.apk"
        )
        assertEquals("YomiGameModLauncher-0.0.9-arm64-v8a.apk", UpdateChecker.pickBestAbiAsset(assets, listOf("arm64-v8a", "armeabi-v7a")))
        assertEquals("YomiGameModLauncher-0.0.9-x86_64.apk", UpdateChecker.pickBestAbiAsset(assets, listOf("x86_64", "x86")))
    }
}
