package com.yomiproject.gamemodlauncher

import com.yomiproject.gamemodlauncher.core.ArchiveExtractor
import com.yomiproject.gamemodlauncher.core.ArchiveType
import com.yomiproject.gamemodlauncher.core.BaBundleHashKind
import com.yomiproject.gamemodlauncher.core.ModIniTools
import com.yomiproject.gamemodlauncher.data.ExtFileDef
import com.yomiproject.gamemodlauncher.data.ExtHashFix
import com.yomiproject.gamemodlauncher.data.ExtensionRepository
import com.yomiproject.gamemodlauncher.data.ExtensionStore
import com.yomiproject.gamemodlauncher.data.ModItem
import com.yomiproject.gamemodlauncher.data.ModRepository
import com.yomiproject.gamemodlauncher.data.SearchRepository
import com.yomiproject.gamemodlauncher.data.SearchSortOrder
import com.yomiproject.gamemodlauncher.data.UpdateChecker
import com.yomiproject.gamemodlauncher.ext.gi.GiModFixer
import com.yomiproject.gamemodlauncher.ui.MenuModsCatalog
import kotlinx.coroutines.runBlocking
import org.apache.commons.compress.archivers.tar.TarArchiveEntry
import org.apache.commons.compress.archivers.tar.TarArchiveOutputStream
import org.apache.commons.compress.compressors.bzip2.BZip2CompressorOutputStream
import org.apache.commons.compress.compressors.xz.XZCompressorOutputStream
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNotNull
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test
import java.io.ByteArrayOutputStream
import java.io.File
import java.io.FileOutputStream
import java.io.IOException
import java.nio.file.Files
import java.util.zip.ZipEntry
import java.util.zip.ZipOutputStream

class YomiUnitTest {

    @Test
    fun menuModsHasExact51ItemsIn7Groups() {
        assertEquals(7, MenuModsCatalog.groups.size)
        assertEquals(listOf(7, 7, 8, 5, 11, 9, 4), MenuModsCatalog.groups.map { it.items.size })
        assertEquals(51, MenuModsCatalog.allSlots().size)
        assertEquals(35, MenuModsCatalog.supportedCount())
    }

    @Test
    fun archiveFormatMagicAndSplitDetection() {
        assertEquals(ArchiveType.ZIP, ArchiveExtractor.detectFormat(byteArrayOf(0x50, 0x4B, 0x03, 0x04)))
        assertEquals(ArchiveType.SEVEN_Z, ArchiveExtractor.detectFormat(byteArrayOf(0x37, 0x7A, 0xBC.toByte(), 0xAF.toByte(), 0x27, 0x1C)))
        assertEquals(ArchiveType.RAR, ArchiveExtractor.detectFormat(byteArrayOf(0x52, 0x61, 0x72, 0x21)))
        assertEquals(ArchiveType.TAR_GZ, ArchiveExtractor.detectFormat(byteArrayOf(0x1F, 0x8B.toByte())))
        assertEquals(ArchiveType.TAR_XZ, ArchiveExtractor.detectFormat(byteArrayOf(0xFD.toByte(), 0x37, 0x7A, 0x58, 0x5A, 0x00)))
        assertEquals(ArchiveType.TAR_BZ2, ArchiveExtractor.detectFormat(byteArrayOf(0x42, 0x5A, 0x68)))

        val tmp = Files.createTempDirectory("yomi_test_split_detect").toFile()
        try {
            val f001 = File(tmp, "ModPack.7z.001").apply { writeBytes(byteArrayOf(0x37, 0x7A, 0xBC.toByte(), 0xAF.toByte(), 0x27, 0x1C)) }
            val f002 = File(tmp, "ModPack.7z.002").apply { writeBytes(byteArrayOf(1, 2, 3)) }
            val f999 = File(tmp, "ModPack.7z.999").apply { writeBytes(byteArrayOf(1, 2, 3)) }
            val fPart1 = File(tmp, "ModPack.part1.rar").apply { writeBytes(byteArrayOf(0x52, 0x61, 0x72, 0x21)) }
            val fPart2 = File(tmp, "ModPack.part2.rar").apply { writeBytes(byteArrayOf(1, 2, 3)) }
            val fR00 = File(tmp, "ModPack.r00").apply { writeBytes(byteArrayOf(1, 2, 3)) }

            assertEquals(ArchiveType.SPLIT_FIRST, ArchiveExtractor.detectFormat(f001))
            assertEquals(ArchiveType.SPLIT_FIRST, ArchiveExtractor.detectFormat(fPart1))
            assertEquals(ArchiveType.SPLIT_LATER, ArchiveExtractor.detectFormat(f002))
            assertEquals(ArchiveType.SPLIT_LATER, ArchiveExtractor.detectFormat(f999))
            assertEquals(ArchiveType.SPLIT_LATER, ArchiveExtractor.detectFormat(fPart2))
            assertEquals(ArchiveType.SPLIT_LATER, ArchiveExtractor.detectFormat(fR00))
        } finally {
            tmp.deleteRecursively()
        }

        assertEquals("FurinaSkin", ArchiveExtractor.stripArchiveExtension("FurinaSkin.tar.gz"))
        assertEquals("FurinaSkin", ArchiveExtractor.stripArchiveExtension("FurinaSkin.tar.xz"))
        assertEquals("FurinaSkin", ArchiveExtractor.stripArchiveExtension("FurinaSkin.tar.bz2"))
        assertEquals("FurinaSkin", ArchiveExtractor.stripArchiveExtension("FurinaSkin.txz"))
        assertEquals("FurinaSkin", ArchiveExtractor.stripArchiveExtension("FurinaSkin.tbz2"))
        assertEquals("FurinaSkin", ArchiveExtractor.stripArchiveExtension("FurinaSkin.001"))
        assertEquals("FurinaSkin", ArchiveExtractor.stripArchiveExtension("FurinaSkin.7z.001"))
        assertEquals("FurinaSkin", ArchiveExtractor.stripArchiveExtension("FurinaSkin.part1.rar"))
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
    fun archiveExtractorTarXzTarBz2SplitAndNested() {
        val tmp = Files.createTempDirectory("yomi_test_archives").toFile()
        try {
            val payload = "[TextureOverrideTest]\nhash = 12345678\n".toByteArray()

            // .tar.xz
            val txzFile = File(tmp, "mod.tar.xz")
            XZCompressorOutputStream(FileOutputStream(txzFile)).use { xzos ->
                TarArchiveOutputStream(xzos).use { tos ->
                    val entry = TarArchiveEntry("SkinXZ/mod.ini").apply { size = payload.size.toLong() }
                    tos.putArchiveEntry(entry)
                    tos.write(payload)
                    tos.closeArchiveEntry()
                }
            }
            val outXz = File(tmp, "out_xz")
            assertEquals(1, ArchiveExtractor.extract(txzFile, outXz))
            assertTrue(File(outXz, "SkinXZ/mod.ini").isFile)

            // .tar.bz2
            val tbzFile = File(tmp, "mod.tar.bz2")
            BZip2CompressorOutputStream(FileOutputStream(tbzFile)).use { bzos ->
                TarArchiveOutputStream(bzos).use { tos ->
                    val entry = TarArchiveEntry("SkinBZ2/mod.ini").apply { size = payload.size.toLong() }
                    tos.putArchiveEntry(entry)
                    tos.write(payload)
                    tos.closeArchiveEntry()
                }
            }
            val outBz2 = File(tmp, "out_bz2")
            assertEquals(1, ArchiveExtractor.extract(tbzFile, outBz2))
            assertTrue(File(outBz2, "SkinBZ2/mod.ini").isFile)

            // Split .001 + .002
            val rawZipBytes = ByteArrayOutputStream().use { baos ->
                ZipOutputStream(baos).use { zos ->
                    zos.putNextEntry(ZipEntry("SplitSkin/mod.ini"))
                    zos.write(payload)
                    zos.closeEntry()
                }
                baos.toByteArray()
            }
            val mid = rawZipBytes.size / 2
            val part1 = File(tmp, "SplitMod.zip.001").apply { writeBytes(rawZipBytes.copyOfRange(0, mid)) }
            val part2 = File(tmp, "SplitMod.zip.002").apply { writeBytes(rawZipBytes.copyOfRange(mid, rawZipBytes.size)) }
            val outSplit = File(tmp, "out_split")
            assertEquals(1, ArchiveExtractor.extract(part1, outSplit))
            assertTrue(File(outSplit, "SplitSkin/mod.ini").isFile)

            var laterRejected = false
            try {
                ArchiveExtractor.extract(part2, File(tmp, "out_split_later"))
            } catch (_: IOException) {
                laterRejected = true
            }
            assertTrue("SPLIT_LATER must throw IOException", laterRejected)

            // 1-level nested archive
            val outerZip = File(tmp, "outer.zip")
            ZipOutputStream(FileOutputStream(outerZip)).use { zos ->
                zos.putNextEntry(ZipEntry("inner.zip"))
                zos.write(rawZipBytes)
                zos.closeEntry()
            }
            val outNested = File(tmp, "out_nested")
            assertEquals(1, ArchiveExtractor.extract(outerZip, outNested))
            assertFalse(File(outNested, "inner.zip").exists())
            assertTrue(File(outNested, "SplitSkin/mod.ini").isFile)
        } finally {
            tmp.deleteRecursively()
        }
    }

    @Test
    fun extensionStoreDedupGcAndSchemaCompat() = runBlocking {
        val tmp = Files.createTempDirectory("yomi_test_extstore").toFile()
        try {
            val storeRoot = File(tmp, "extensions")
            val fixtures = File(tmp, "fixtures").apply { mkdirs() }
            val sharedBytes = "shared-hashdb-payload-0123456789".toByteArray(Charsets.UTF_8)
            val uniqueBytes = "unique-fix-payload-abcdef".toByteArray(Charsets.UTF_8)

            val sharedSrc = File(fixtures, "shared.json").apply { writeBytes(sharedBytes) }
            val uniqueSrc = File(fixtures, "unique.json").apply { writeBytes(uniqueBytes) }

            ExtensionStore.initDir(storeRoot)
            val sharedSha = ExtensionStore.sha256Hex(sharedSrc)
            val uniqueSha = ExtensionStore.sha256Hex(uniqueSrc)

            val sharedDef = ExtFileDef(
                path = "data/hashdb.json",
                sha256 = sharedSha,
                url = sharedSrc.toURI().toString(),
                role = "hashdb",
                size = sharedBytes.size.toLong()
            )
            val uniqueDef = ExtFileDef(
                path = "data/fix.json",
                sha256 = uniqueSha,
                url = uniqueSrc.toURI().toString(),
                role = "fix",
                size = uniqueBytes.size.toLong()
            )

            ExtensionStore.installFiles("exta", listOf(sharedDef, uniqueDef))
            ExtensionStore.installFiles("extb", listOf(sharedDef.copy(url = "https://invalid.example.invalid/should_not_download")))

            val stats = ExtensionStore.getStats()
            assertEquals(2, stats.objects)
            assertEquals(3, stats.references)
            assertEquals(1, stats.shared)
            assertEquals(sharedBytes.size.toLong(), stats.savedBytes)
            assertNotNull(ExtensionStore.filePath("exta", "data/hashdb.json"))
            assertEquals(
                ExtensionStore.filePath("exta", "data/hashdb.json"),
                ExtensionStore.filePath("extb", "data/hashdb.json")
            )

            ExtensionStore.uninstallIndex("exta")
            val deleted = ExtensionStore.gc()
            assertEquals(1, deleted)
            assertNull(ExtensionStore.filePath("exta", "data/hashdb.json"))
            assertNotNull(ExtensionStore.filePath("extb", "data/hashdb.json"))
            assertEquals(1, ExtensionStore.getStats().objects)

            // Schema 1 & Schema 2 manifest compatibility
            val schema1 = ExtensionRepository.parseExtensionJson(
                """{"id":"gi","version":"1.0.0","name":{"vi":"GI","en":"GI"}}"""
            )
            assertEquals(1, schema1.schema)
            assertTrue(schema1.files.isEmpty())

            val schema2 = ExtensionRepository.parseExtensionJson(
                """
                {
                  "schema": 2,
                  "id": "gi",
                  "version": "1.1.0",
                  "name": {"vi": "GI", "en": "GI"},
                  "files": [{"path":"data/hashdb.json","sha256":"$sharedSha","url":"data/hashdb.json","role":"hashdb","size":${sharedBytes.size}}],
                  "toolLinks": [{"name":"Tool","url":"https://example.com"}],
                  "hashFixes": [{"oldHash":"aaaaaaaa","newHash":"bbbbbbbb","note":"4.1"}]
                }
                """.trimIndent(),
                "https://raw.githubusercontent.com/YomiHub-Project/Genshin-Impact-Mod-Tool-Yomi/main/extension.json"
            )
            assertEquals(2, schema2.schema)
            assertEquals(1, schema2.files.size)
            assertEquals(1, schema2.toolLinks.size)
            assertEquals(1, schema2.hashFixes.size)
            assertEquals(
                "https://raw.githubusercontent.com/YomiHub-Project/Genshin-Impact-Mod-Tool-Yomi/main/data/hashdb.json",
                schema2.files[0].url
            )
        } finally {
            tmp.deleteRecursively()
        }
    }

    @Test
    fun modIniToolsKeybindsBackupHashFixAndCharacterDetect() {
        val tmp = Files.createTempDirectory("yomi_test_ini").toFile()
        try {
            val modDir = File(tmp, "FurinaMod").apply { mkdirs() }
            val iniFile = File(modDir, "mod.ini")
            val originalIni = """
                [Constants]
                global persist ${'$'}swapvar = 0

                [KeySwap]
                key = vk_f8
                ${'$'}swapvar = 0,1

                [KeyOnlyRun]
                key = vk_f9
                run = CommandListReset

                [TextureOverrideFurinaBody]
                hash = a1b2c3d4
                ps-t0 = ResourceFurinaDiffuse
                ps-t1 = ResourceFurinaNormalMap
            """.trimIndent() + "\n"
            iniFile.writeText(originalIni, Charsets.UTF_8)

            val binds = ModIniTools.readKeyBinds(modDir)
            assertEquals(1, binds.size)
            assertEquals("KeySwap", binds[0].section)
            assertEquals("\$swapvar", binds[0].varName)
            assertEquals("vk_f8", binds[0].currentKey)
            assertEquals("0", binds[0].defaultVal)

            assertTrue(ModIniTools.writeKeyBind(binds[0], "vk_f6", "1"))
            val bakFile = File(iniFile.absolutePath + ".yomi.bak")
            assertTrue(bakFile.isFile)

            val updatedBinds = ModIniTools.readKeyBinds(modDir)
            assertEquals("vk_f6", updatedBinds[0].currentKey)
            assertEquals("1", updatedBinds[0].defaultVal)

            val restoredCount = ModIniTools.restoreIniBackups(modDir)
            assertEquals(1, restoredCount)
            assertFalse(bakFile.exists())
            assertEquals(originalIni, iniFile.readText(Charsets.UTF_8))

            // Hash fix + character detect
            assertEquals("Furina", ModIniTools.detectCharacter(modDir, mapOf("a1b2c3d4" to "Furina")))
            val (filesChanged, replacements) = ModIniTools.applyHashFixes(
                modDir,
                listOf(ExtHashFix(oldHash = "a1b2c3d4", newHash = "deadbeef", note = "test"))
            )
            assertEquals(1, filesChanged)
            assertEquals(1, replacements)
            assertTrue(iniFile.readText(Charsets.UTF_8).contains("hash = deadbeef"))
            assertTrue(bakFile.isFile)
        } finally {
            tmp.deleteRecursively()
        }
    }

    @Test
    fun searchSortOrderEnumAndGameBananaUrls() {
        assertEquals(
            listOf(SearchSortOrder.UPDATED, SearchSortOrder.NEWEST, SearchSortOrder.BEST_MATCH),
            SearchSortOrder.entries
        )
        assertEquals("updated", SearchSortOrder.UPDATED.key)
        assertEquals("newest", SearchSortOrder.NEWEST.key)
        assertEquals("best_match", SearchSortOrder.BEST_MATCH.key)

        val updatedUrl = SearchRepository.buildGameBananaSearchUrl(8552L, "", 1, SearchSortOrder.UPDATED)
        val newestUrl = SearchRepository.buildGameBananaSearchUrl(8552L, "", 1, SearchSortOrder.NEWEST)
        val bestMatchUrl = SearchRepository.buildGameBananaSearchUrl(8552L, "furina", 1, SearchSortOrder.BEST_MATCH)
        assertTrue(updatedUrl.contains("_sSort=Generic_LatestModified"))
        assertTrue(newestUrl.contains("_sSort=Generic_Newest"))
        assertTrue(bestMatchUrl.contains("_sOrder=best_match"))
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

    @Test
    fun giModFixer41ViaExtensionStoreAndRestore() = runBlocking {
        val tmp = Files.createTempDirectory("yomi_test_gi41").toFile()
        try {
            val storeRoot = File(tmp, "extensions")
            val fixtures = File(tmp, "fixtures").apply { mkdirs() }
            ExtensionStore.initDir(storeRoot)

            val gi41Json = """
                {
                  "rows": [
                    ["df65bb00", "8747eaa2", "0ea2c585", "Albedo"],
                    ["3ef08385", "70f00d36", "f9152211", "Alhaitham"]
                  ]
                }
            """.trimIndent()
            val gi41File = File(fixtures, "fix_gi41.json").apply { writeText(gi41Json, Charsets.UTF_8) }
            ExtensionStore.installFiles(
                "gi",
                listOf(
                    ExtFileDef(
                        path = "data/fix_gi41.json",
                        sha256 = ExtensionStore.sha256Hex(gi41File),
                        url = gi41File.toURI().toString(),
                        role = "fix_gi41",
                        size = gi41File.length()
                    )
                )
            )
            assertTrue(GiModFixer.isGi41Available())

            val modDir = File(tmp, "TestMod").apply { mkdirs() }
            val ini1 = File(modDir, "albedo.ini")
            val ini2 = File(modDir, "sub/alhaitham.ini").apply { parentFile?.mkdirs() }
            val orig1 = "[TextureOverrideAlbedo]\nhash = 8747eaa2\n"
            val orig2 = "[TextureOverrideAlhaithamPosition]\nhash = 3ef08385\n"
            ini1.writeText(orig1, Charsets.UTF_8)
            ini2.writeText(orig2, Charsets.UTF_8)

            val preview = GiModFixer.runGi41(modDir, dryRun = true)
            assertEquals(2, preview.filesScanned)
            assertEquals(2, preview.filesChanged)
            assertEquals(2, preview.changes.size)
            assertFalse(File(ini1.absolutePath + ".yomi.bak").exists())
            assertEquals(orig1, ini1.readText(Charsets.UTF_8))

            val applied = GiModFixer.runGi41(modDir, dryRun = false)
            assertEquals(2, applied.filesChanged)
            assertEquals(2, applied.changes.size)
            val txt1 = ini1.readText(Charsets.UTF_8)
            val txt2 = ini2.readText(Charsets.UTF_8)
            assertTrue(txt1.contains("[TextureOverride41FixVertexLimitRaise0]"))
            assertTrue(txt1.contains("hash = 0ea2c585"))
            assertTrue(txt2.contains("[TextureOverride41FixVertexLimitRaise0]"))
            assertTrue(txt2.contains("hash = f9152211"))
            assertTrue(File(ini1.absolutePath + ".yomi.bak").isFile)
            assertTrue(File(ini2.absolutePath + ".yomi.bak").isFile)

            val rerun = GiModFixer.runGi41(modDir, dryRun = false)
            assertEquals(0, rerun.filesChanged)
            assertTrue(rerun.changes.isEmpty())
            assertTrue(rerun.notes.isNotEmpty())

            val restored = GiModFixer.restoreGiBackups(modDir)
            assertEquals(2, restored)
            assertFalse(File(ini1.absolutePath + ".yomi.bak").exists())
            assertFalse(File(ini2.absolutePath + ".yomi.bak").exists())
            assertEquals(orig1, ini1.readText(Charsets.UTF_8))
            assertEquals(orig2, ini2.readText(Charsets.UTF_8))
        } finally {
            tmp.deleteRecursively()
        }
    }

    @Test
    fun giModFixer72ViaExtensionStoreVgRemapAndRestore() = runBlocking {
        val tmp = Files.createTempDirectory("yomi_test_gi72").toFile()
        try {
            val storeRoot = File(tmp, "extensions")
            val fixtures = File(tmp, "fixtures").apply { mkdirs() }
            ExtensionStore.initDir(storeRoot)

            val gi72Json = """
                {
                  "groups": [
                    {
                      "version": "4.1",
                      "rows": [
                        ["870a7499", "caddc4c6", "Amber"]
                      ]
                    },
                    {
                      "version": "4.3",
                      "rows": [
                        ["3f71a2db", "3f71a2db", "Already43"],
                        ["11112222", "33334444", "AfterStop"]
                      ]
                    },
                    {
                      "version": "7.2",
                      "rows": [
                        ["1ef5195e", "6e92bf69", "Odette"]
                      ]
                    }
                  ],
                  "remaps": [
                    {
                      "trigger": "caddc4c6",
                      "name": "Amber Global",
                      "map": [7, 6, 9, 10]
                    }
                  ]
                }
            """.trimIndent()
            val gi72File = File(fixtures, "fix_gi72.json").apply { writeText(gi72Json, Charsets.UTF_8) }
            ExtensionStore.installFiles(
                "gi",
                listOf(
                    ExtFileDef(
                        path = "data/fix_gi72.json",
                        sha256 = ExtensionStore.sha256Hex(gi72File),
                        url = gi72File.toURI().toString(),
                        role = "fix_gi72",
                        size = gi72File.length()
                    )
                )
            )
            assertTrue(GiModFixer.isGi72Available())

            val modDir = File(tmp, "AmberMod").apply { mkdirs() }
            val iniFile = File(modDir, "amber.ini")
            val origIni = """
                [TextureOverrideAmber]
                hash = 870A7499
                [TextureOverrideCheck43]
                hash = 3f71a2db
                [TextureOverrideShouldNotChange]
                hash = 11112222
                [TextureOverride72]
                hash = 1ef5195e
            """.trimIndent() + "\n"
            iniFile.writeText(origIni, Charsets.UTF_8)

            // Two 32-byte vertex blend records: 4 LE float32 weights + 4 LE uint32 indices
            val blendFile = File(modDir, "AmberBodyBlend.buf")
            val origBlend = ByteArray(64)
            writeBlendRecord(origBlend, 0, floatArrayOf(1.0f, 0.5f, 0.0f, 0.25f), intArrayOf(0, 1, 2, 3))
            writeBlendRecord(origBlend, 32, floatArrayOf(0.75f, 0.0f, 0.0f, 0.0f), intArrayOf(3, 0, 1, 2))
            blendFile.writeBytes(origBlend)

            val rep = GiModFixer.runGi72(modDir, dryRun = false)
            assertEquals(1, rep.filesScanned)
            assertEquals(2, rep.filesChanged)
            val updatedIni = iniFile.readText(Charsets.UTF_8)
            assertTrue(updatedIni.contains("hash = caddc4c6"))
            assertTrue(updatedIni.contains("hash = 6e92bf69"))
            assertTrue("Group 4.3 must stop when old == new", updatedIni.contains("hash = 11112222"))
            assertFalse(updatedIni.contains("33334444"))

            val updatedBlend = blendFile.readBytes()
            // Record 0: weights [1.0, 0.5, 0.0, 0.25] -> indices [7, 6, 2 (unchanged because w==0), 10]
            assertEquals(7, readIntLE(updatedBlend, 16))
            assertEquals(6, readIntLE(updatedBlend, 20))
            assertEquals(2, readIntLE(updatedBlend, 24))
            assertEquals(10, readIntLE(updatedBlend, 28))
            // Record 1: weights [0.75, 0.0, 0.0, 0.0] -> indices [10, 0, 1, 2]
            assertEquals(10, readIntLE(updatedBlend, 48))
            assertEquals(0, readIntLE(updatedBlend, 52))
            assertEquals(1, readIntLE(updatedBlend, 56))
            assertEquals(2, readIntLE(updatedBlend, 60))

            assertTrue(File(iniFile.absolutePath + ".yomi.bak").isFile)
            assertTrue(File(blendFile.absolutePath + ".yomi.bak").isFile)
            val markerFile = File(modDir, GiModFixer.GI72_REMAP_MARKER)
            assertTrue(markerFile.isFile)

            // Re-run must skip VG remap due to _yomi_gi72_remap.txt
            val rerun = GiModFixer.runGi72(modDir, dryRun = false)
            assertEquals(0, rerun.filesChanged)
            assertTrue(rerun.notes.any { it.contains("đã ánh xạ VG") })

            val restored = GiModFixer.restoreGiBackups(modDir)
            assertEquals(2, restored)
            assertEquals(origIni, iniFile.readText(Charsets.UTF_8))
            assertTrue(origBlend.contentEquals(blendFile.readBytes()))
            assertFalse(File(iniFile.absolutePath + ".yomi.bak").exists())
            assertFalse(File(blendFile.absolutePath + ".yomi.bak").exists())
            assertFalse(markerFile.exists())
        } finally {
            tmp.deleteRecursively()
        }
    }

    @Test
    fun modIniToolsLoadsHashFixCsvFromExtensionStore() = runBlocking {
        val tmp = Files.createTempDirectory("yomi_test_hashcsv").toFile()
        try {
            val storeRoot = File(tmp, "extensions")
            val fixtures = File(tmp, "fixtures").apply { mkdirs() }
            ExtensionStore.initDir(storeRoot)

            val csvContent = """
                # HSR hash fixes
                aaaaaaaa,bbbbbbbb,Robin body
                
                12345678,87654321,Firefly hair
            """.trimIndent() + "\n"
            val csvFile = File(fixtures, "hashfix.csv").apply { writeText(csvContent, Charsets.UTF_8) }
            ExtensionStore.installFiles(
                "hsr",
                listOf(
                    ExtFileDef(
                        path = "data/hashfix.csv",
                        sha256 = ExtensionStore.sha256Hex(csvFile),
                        url = csvFile.toURI().toString(),
                        role = "hashfix",
                        size = csvFile.length()
                    )
                )
            )

            val manifestFixes = listOf(
                ExtHashFix("aaaaaaaa", "bbbbbbbb", "duplicate from manifest"),
                ExtHashFix("deadbeef", "cafebabe", "manifest extra")
            )
            val merged = ModIniTools.loadRulesFromExtensionStore("hsr", manifestFixes)
            assertEquals(3, merged.size)
            assertEquals("aaaaaaaa", merged[0].oldHash)
            assertEquals("12345678", merged[1].oldHash)
            assertEquals("deadbeef", merged[2].oldHash)

            val modDir = File(tmp, "RobinMod").apply { mkdirs() }
            val iniFile = File(modDir, "mod.ini").apply {
                writeText("[TextureOverrideRobin]\nhash = 12345678\n", Charsets.UTF_8)
            }
            val (filesChanged, replCount) = ModIniTools.applyHashFixes(modDir, merged)
            assertEquals(1, filesChanged)
            assertEquals(1, replCount)
            assertTrue(iniFile.readText(Charsets.UTF_8).contains("hash = 87654321"))
            assertTrue(File(iniFile.absolutePath + ".yomi.bak").isFile)
        } finally {
            tmp.deleteRecursively()
        }
    }

    @Test
    fun textureImageFilterAndMultiPreviewDeterministicOrder() {
        assertTrue(ModRepository.isLikelyTextureImage("FurinaDiffuse.png"))
        assertTrue(ModRepository.isLikelyTextureImage("Body_NormalMap.png"))
        assertTrue(ModRepository.isLikelyTextureImage("HeadLightMap.jpg"))
        assertTrue(ModRepository.isLikelyTextureImage("DressMetalMap.png"))
        assertTrue(ModRepository.isLikelyTextureImage("CharShadowRamp.png"))
        assertTrue(ModRepository.isLikelyTextureImage("char_shadow_ramp.png"))
        assertTrue(ModRepository.isLikelyTextureImage("Texcoord.png"))
        assertTrue(ModRepository.isLikelyTextureImage("BodyPosition.png"))
        assertTrue(ModRepository.isLikelyTextureImage("Blend.png"))
        assertTrue(ModRepository.isLikelyTextureImage("Head_ib.png"))
        assertTrue(ModRepository.isLikelyTextureImage("Body_vb.png"))
        assertTrue(ModRepository.isLikelyTextureImage("color_lut.png"))
        assertTrue(ModRepository.isLikelyTextureImage("charLut.png"))
        assertTrue(ModRepository.isLikelyTextureImage("BodyDiffuse.dds"))

        assertFalse(ModRepository.isLikelyTextureImage("preview.png"))
        assertFalse(ModRepository.isLikelyTextureImage("thumb.jpg"))
        assertFalse(ModRepository.isLikelyTextureImage("cover.webp"))
        assertFalse(ModRepository.isLikelyTextureImage("showcase_01.png"))
        assertFalse(ModRepository.isLikelyTextureImage("high_resolution.png"))

        val tmp = Files.createTempDirectory("yomi_test_previews").toFile()
        try {
            val modDir = File(tmp, "SkinMod").apply { mkdirs() }
            File(modDir, "BodyDiffuse.png").writeBytes(byteArrayOf(1))
            File(modDir, "Head_NormalMap.jpg").writeBytes(byteArrayOf(1))
            File(modDir, "ShadowRamp.dds").writeBytes(byteArrayOf(1))
            File(modDir, "z_gallery.png").writeBytes(byteArrayOf(1))
            File(modDir, "cover.webp").writeBytes(byteArrayOf(1))
            File(modDir, "thumb.jpg").writeBytes(byteArrayOf(1))
            File(modDir, "preview.png").writeBytes(byteArrayOf(1))
            File(modDir, "sub").apply { mkdirs() }.let { sub ->
                File(sub, "preview_alt.png").writeBytes(byteArrayOf(1))
                File(sub, "lut.png").writeBytes(byteArrayOf(1))
            }

            val paths = ModRepository.collectPreviewPaths(modDir)
            val names = paths.map { File(it).name }
            assertEquals(listOf("preview.png", "thumb.jpg", "cover.webp", "preview_alt.png", "z_gallery.png"), names)

            val filteredUrls = SearchRepository.filterPreviewUrls(
                listOf(
                    "https://images.gamebanana.com/img/ss/mods/CharDiffuse.png",
                    "https://images.gamebanana.com/img/ss/mods/preview_1.jpg",
                    "https://images.gamebanana.com/img/ss/mods/preview_1.jpg",
                    "https://images.gamebanana.com/img/ss/mods/Body_NormalMap.webp",
                    "https://images.gamebanana.com/img/ss/mods/showcase_2.png"
                )
            )
            assertEquals(
                listOf(
                    "https://images.gamebanana.com/img/ss/mods/preview_1.jpg",
                    "https://images.gamebanana.com/img/ss/mods/showcase_2.png"
                ),
                filteredUrls
            )
        } finally {
            tmp.deleteRecursively()
        }
    }

    @Test
    fun optimizeModInisPreservesBomCrlfBackupAndIsIdempotent() {
        val tmp = Files.createTempDirectory("yomi_test_opt_ini").toFile()
        try {
            val modDir = File(tmp, "OptMod").apply { mkdirs() }
            val iniFile = File(modDir, "mod.ini")
            val bom = byteArrayOf(0xEF.toByte(), 0xBB.toByte(), 0xBF.toByte())
            val origBody = "[TextureOverrideBody]   \r\nhash = 12345678\t  \r\n\r\n\r\n\r\nps-t0 = ResourceBody   \r\n"
            val origBytes = bom + origBody.toByteArray(Charsets.UTF_8)
            iniFile.writeBytes(origBytes)

            val cleanIni = File(modDir, "clean.ini")
            cleanIni.writeText("[Constants]\nglobal \$x = 0\n", Charsets.UTF_8)

            val res1 = ModIniTools.optimizeModInis(modDir)
            assertEquals(2, res1.filesScanned)
            assertEquals(1, res1.filesOptimized)
            assertEquals(1, res1.linesRemoved)
            assertTrue(res1.bytesSaved > 0L)

            val optimizedBytes = iniFile.readBytes()
            assertTrue("UTF-8 BOM must be preserved", optimizedBytes.size >= 3 && optimizedBytes[0] == bom[0] && optimizedBytes[1] == bom[1] && optimizedBytes[2] == bom[2])
            val optimizedBody = String(optimizedBytes, 3, optimizedBytes.size - 3, Charsets.UTF_8)
            assertTrue("CRLF must be preserved", optimizedBody.contains("\r\n"))
            assertEquals("[TextureOverrideBody]\r\nhash = 12345678\r\n\r\n\r\nps-t0 = ResourceBody\r\n", optimizedBody)

            val bakFile = File(iniFile.absolutePath + ".yomi.bak")
            assertTrue(bakFile.isFile)
            assertTrue("Original .yomi.bak must match original bytes", bakFile.readBytes().contentEquals(origBytes))
            assertFalse("Unchanged INI must not create .yomi.bak", File(cleanIni.absolutePath + ".yomi.bak").exists())

            // Idempotent second run
            val res2 = ModIniTools.optimizeModInis(modDir)
            assertEquals(2, res2.filesScanned)
            assertEquals(0, res2.filesOptimized)
            assertEquals(0, res2.linesRemoved)
            assertEquals(0L, res2.bytesSaved)
            assertTrue(".yomi.bak must remain original", bakFile.readBytes().contentEquals(origBytes))

            val restored = ModIniTools.restoreIniBackups(modDir)
            assertEquals(1, restored)
            assertTrue(iniFile.readBytes().contentEquals(origBytes))
        } finally {
            tmp.deleteRecursively()
        }
    }

    @Test
    fun conflictDetectionFiltersFalsePositivesAndDetectsRealConflicts() {
        val tmp = Files.createTempDirectory("yomi_test_conflicts").toFile()
        try {
            val modsRoot = File(tmp, "Mods").apply { mkdirs() }

            // Mod A: real override on aaaaaaaa, plus commented-out bbbbbbbb and empty section on cccccccc
            val modA = File(modsRoot, "ModA").apply { mkdirs() }
            File(modA, "a.ini").writeText(
                """
                [TextureOverrideReal]
                hash = aaaaaaaa
                ps-t0 = ResourceModADiffuse

                [TextureOverrideCommented]
                ; hash = bbbbbbbb
                ; ps-t0 = ResourceCommented

                [TextureOverrideEmptyMeta]
                hash = cccccccc
                match_priority = 0
                """.trimIndent() + "\n",
                Charsets.UTF_8
            )

            // Mod B: real override on aaaaaaaa (CONFLICT) and real override on bbbbbbbb (NO conflict because ModA commented it)
            val modB = File(modsRoot, "ModB").apply { mkdirs() }
            File(modB, "b.ini").writeText(
                """
                [TextureOverrideRealB]
                hash = AAAAAAAA
                handling = skip

                [TextureOverrideB2]
                hash = bbbbbbbb
                ib = ResourceB_IB
                """.trimIndent() + "\n",
                Charsets.UTF_8
            )

            // Mod C: DISABLED folder with cccccccc & aaaaaaaa (must be ignored)
            val modDisabled = File(modsRoot, "DISABLED_ModC").apply { mkdirs() }
            File(modDisabled, "c.ini").writeText("[TextureOverrideC]\nhash = aaaaaaaa\nhandling = skip\n", Charsets.UTF_8)

            // Mod D: enabled folder, but DISABLED_file.ini and empty section on cccccccc (must be ignored)
            val modD = File(modsRoot, "ModD").apply { mkdirs() }
            File(modD, "DISABLED_old.ini").writeText("[TextureOverrideOld]\nhash = bbbbbbbb\nhandling = skip\n", Charsets.UTF_8)
            File(modD, "d.ini").writeText("[TextureOverrideEmptyD]\nhash = cccccccc\n", Charsets.UTF_8)

            val conflicts = ModIniTools.detectHashConflicts(modsRoot)
            assertEquals(1, conflicts.size)
            assertEquals("aaaaaaaa", conflicts[0].hash)
            assertEquals(listOf("ModA", "ModB"), conflicts[0].entries.map { it.modName })
        } finally {
            tmp.deleteRecursively()
        }
    }

    @Test
    fun endfieldCompatibilityCheckIsReadOnlyAndDetectsIssues() {
        val tmp = Files.createTempDirectory("yomi_test_endfield").toFile()
        try {
            val badMod = File(tmp, "EndfieldBad").apply { mkdirs() }
            File(badMod, "Textures").mkdirs()
            File(badMod, "Textures/BodyDiffuse.dds").writeBytes(byteArrayOf(1, 2, 3))
            val iniFile = File(badMod, "endfield.ini")
            val iniText = """
                [TextureOverrideChar]
                hash = 1234abcd
                ps-t0 = ResourceBodyDiffuse

                [TextureOverrideEmpty]

                [BrokenSectionHeader
                hash = deadbeef

                [ResourceBodyDiffuse]
                filename = Textures/BodyDiffuse.dds

                [ResourceMissingIB]
                filename = Meshes/Char.ib
            """.trimIndent() + "\n"
            iniFile.writeText(iniText, Charsets.UTF_8)

            val report = ModIniTools.checkEndfieldCompatibility(badMod)
            assertFalse(report.isCompatible)
            assertEquals(1, report.iniFilesScanned)
            assertEquals(2, report.referencedFilesChecked)
            assertEquals(1, report.missingFiles.size)
            assertTrue(report.missingFiles[0].contains("Meshes/Char.ib"))
            assertEquals(1, report.emptySections.size)
            assertTrue(report.emptySections[0].contains("TextureOverrideEmpty"))
            assertEquals(1, report.invalidSections.size)
            // Must remain strictly read-only
            assertEquals(iniText, iniFile.readText(Charsets.UTF_8))
            assertFalse(File(iniFile.absolutePath + ".yomi.bak").exists())

            val goodMod = File(tmp, "EndfieldGood").apply { mkdirs() }
            File(goodMod, "Meshes").mkdirs()
            File(goodMod, "Meshes/Body.vb").writeBytes(byteArrayOf(4, 5, 6))
            File(goodMod, "good.ini").writeText(
                "[ResourceBodyVB]\nfilename = Meshes/Body.vb\n",
                Charsets.UTF_8
            )
            val goodReport = ModIniTools.checkEndfieldCompatibility(goodMod)
            assertTrue(goodReport.isCompatible)
            assertTrue(goodReport.missingFiles.isEmpty())
            assertTrue(goodReport.emptySections.isEmpty())
            assertTrue(goodReport.invalidSections.isEmpty())
        } finally {
            tmp.deleteRecursively()
        }
    }

    @Test
    fun blueArchiveUnity6Hex32AndLegacyCrcRecognition() {
        val hex32 = "0123456789abcdef0123456789abcdef"
        assertTrue(ModIniTools.isUnity6BundleHashName("$hex32.bundle"))
        assertTrue(ModIniTools.isUnity6BundleHashName("assets-_mx-characters-hina_${hex32.uppercase()}.bundle"))
        assertTrue(ModIniTools.isUnity6BundleHashName(hex32))

        assertFalse(ModIniTools.isUnity6BundleHashName("assets-_mx-characters-hina_1234567890.bundle"))
        assertFalse(ModIniTools.isUnity6BundleHashName("0123456789abcdef0123456789abcde.bundle")) // 31 chars
        assertFalse(ModIniTools.isUnity6BundleHashName("0123456789abcdef0123456789abcdef0.bundle")) // 33 chars
        assertFalse(ModIniTools.isUnity6BundleHashName("zzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzz.bundle"))

        val unity6Info = ModIniTools.classifyBlueArchiveBundleHash("char_$hex32.bundle")
        assertEquals(BaBundleHashKind.UNITY6_HEX32, unity6Info.kind)
        assertEquals(hex32, unity6Info.token)

        val legacyInfo = ModIniTools.classifyBlueArchiveBundleHash("assets-_mx-characters-hina_3892104512.bundle")
        assertEquals(BaBundleHashKind.DECIMAL_CRC, legacyInfo.kind)
        assertEquals("3892104512", legacyInfo.token)

        assertTrue(ModIniTools.isBlueArchiveBundleName("char_$hex32.bundle"))
        assertTrue(ModIniTools.isBlueArchiveBundleName("3892104512.bundle"))
        assertFalse(ModIniTools.isBlueArchiveBundleName("readme.txt"))
    }

    @Test
    fun gameBananaBatchUpdateDeduplicatesAndBoundsConcurrency() = runBlocking {
        ModRepository.clearUpdateCache()
        val fetchCounts = java.util.concurrent.ConcurrentHashMap<String, Int>()
        val activeCalls = java.util.concurrent.atomic.AtomicInteger(0)
        val maxConcurrent = java.util.concurrent.atomic.AtomicInteger(0)

        val mod1 = ModItem("Mod1", "Mod1", "/tmp/Mod1", true, 1, 2, 100L, sourceModId = "1001")
        val mod2 = ModItem("Mod2", "Mod2", "/tmp/Mod2", true, 1, 2, 100L, sourceModId = "1001")
        val mod3 = ModItem("Mod3", "Mod3", "/tmp/Mod3", true, 1, 2, 100L, sourceModId = "1002")
        val candidates = listOf(
            ModRepository.ModUpdateCandidate(mod1, "1001", installedTime = 1000L, installedFile = "v1.zip"),
            ModRepository.ModUpdateCandidate(mod2, "1001", installedTime = 1000L, installedFile = "v1.zip"),
            ModRepository.ModUpdateCandidate(mod3, "1002", installedTime = 9_000_000L, installedFile = "latest.zip")
        )

        val updates = ModRepository.checkGameBananaUpdatesBatch(candidates, useCache = true) { modId ->
            val cur = activeCalls.incrementAndGet()
            while (true) {
                val prev = maxConcurrent.get()
                if (cur <= prev || maxConcurrent.compareAndSet(prev, cur)) break
            }
            kotlinx.coroutines.delay(25)
            fetchCounts[modId] = (fetchCounts[modId] ?: 0) + 1
            activeCalls.decrementAndGet()
            if (modId == "1001") {
                """{"_aFiles":[{"_sFile":"v2.zip","_sDownloadUrl":"https://gb.example/v2.zip","_tsDateAdded":2000,"_nFilesize":2048}]}"""
            } else {
                """{"_aFiles":[{"_sFile":"latest.zip","_sDownloadUrl":"https://gb.example/latest.zip","_tsDateAdded":1000,"_nFilesize":1024}]}"""
            }
        }

        assertTrue("Concurrency must stay <= 4", maxConcurrent.get() <= 4)
        assertEquals(1, fetchCounts["1001"])
        assertEquals(1, fetchCounts["1002"])
        assertEquals(2, updates.size)
        assertEquals("Mod1", updates[0].first.displayName)
        assertEquals("v2.zip", updates[0].second.name)
        assertEquals("Mod2", updates[1].first.displayName)
        assertEquals("v2.zip", updates[1].second.name)

        // Second call hits batch/TTL cache without re-fetching
        val cachedUpdates = ModRepository.checkGameBananaUpdatesBatch(candidates, useCache = true) {
            throw AssertionError("Should have served from cache")
        }
        assertEquals(2, cachedUpdates.size)
        ModRepository.clearUpdateCache()
    }

    private fun writeBlendRecord(buf: ByteArray, offset: Int, weights: FloatArray, indices: IntArray) {
        for (x in 0..3) {
            writeIntLE(buf, offset + x * 4, java.lang.Float.floatToIntBits(weights[x]))
            writeIntLE(buf, offset + 16 + x * 4, indices[x])
        }
    }

    private fun writeIntLE(buf: ByteArray, offset: Int, v: Int) {
        buf[offset] = (v and 0xFF).toByte()
        buf[offset + 1] = ((v ushr 8) and 0xFF).toByte()
        buf[offset + 2] = ((v ushr 16) and 0xFF).toByte()
        buf[offset + 3] = ((v ushr 24) and 0xFF).toByte()
    }

    private fun readIntLE(buf: ByteArray, offset: Int): Int {
        return (buf[offset].toInt() and 0xFF) or
            ((buf[offset + 1].toInt() and 0xFF) shl 8) or
            ((buf[offset + 2].toInt() and 0xFF) shl 16) or
            ((buf[offset + 3].toInt() and 0xFF) shl 24)
    }
}
