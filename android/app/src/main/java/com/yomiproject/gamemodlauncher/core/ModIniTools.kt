package com.yomiproject.gamemodlauncher.core

import com.yomiproject.gamemodlauncher.data.ExtHashFix
import com.yomiproject.gamemodlauncher.data.ExtensionStore
import java.io.File
import java.text.SimpleDateFormat
import java.util.Date
import java.util.Locale

data class ModKeyBind(
    val section: String,
    val varName: String,
    val currentKey: String,
    val defaultVal: String,
    val filePath: String
)

data class ModHashConflictEntry(
    val modName: String,
    val fileRelPath: String,
    val sectionName: String
)

data class ModHashConflict(
    val hash: String,
    val entries: List<ModHashConflictEntry>
)

data class EndfieldCompatReport(
    val modName: String,
    val iniFilesScanned: Int,
    val referencedFilesChecked: Int,
    val missingFiles: List<String>,
    val emptySections: List<String>,
    val invalidSections: List<String>,
    val warnings: List<String>
) {
    val isCompatible: Boolean
        get() = iniFilesScanned > 0 &&
            missingFiles.isEmpty() &&
            emptySections.isEmpty() &&
            invalidSections.isEmpty()
}

enum class BaBundleHashKind {
    DECIMAL_CRC,
    UNITY6_HEX32,
    UNKNOWN
}

data class BaBundleHashInfo(
    val kind: BaBundleHashKind,
    val token: String
)

data class IniOptimizeResult(
    val filesScanned: Int,
    val filesOptimized: Int,
    val linesRemoved: Int,
    val bytesSaved: Long
)

object ModIniTools {
    private const val BAK_SUFFIX = ".yomi.bak"
    private const val FIX_BACKUP_DIR = "_yomi_fix_backup"
    private const val ORFIX_RUN = "run = CommandList\\global\\ORFix\\ORFix"
    private const val NNFIX_RUN = "run = CommandList\\global\\ORFix\\NNFix"

    private val NON_CHARACTER_TOKENS = setOf(
        "face", "weapon", "gun", "sword", "icon", "outline", "shadow",
        "particle", "weaponfx", "effect", "eyebrow", "pupil", "glow", "fix"
    )
    private val SEMANTIC_KINDS = listOf("normalmap", "diffuse", "lightmap", "metalmap", "shadowramp")
    private val DRAW_KEYS = setOf(
        "draw", "drawindexed", "drawindexedinstanced", "drawinstanced",
        "drawauto", "drawindexedinstancedindirect", "drawinstancedindirect"
    )
    private val ENDFIELD_REF_EXTS = listOf(".buf", ".ib", ".vb", ".dds")
    private val UNITY6_BUNDLE_HEX32_REGEX = Regex(
        "^(?:.*[_-])?([0-9a-fA-F]{32})(?:\\.(?:bundle|unity3d))?$",
        RegexOption.IGNORE_CASE
    )
    private val LEGACY_BUNDLE_CRC_REGEX = Regex(
        "^(?:.*[_-])?(\\d{6,12})(?:\\.(?:bundle|unity3d))?$"
    )

    fun readKeyBinds(modDir: File): List<ModKeyBind> {
        if (!modDir.isDirectory) return emptyList()
        val result = mutableListOf<ModKeyBind>()
        val iniFiles = collectActiveIniFiles(modDir, maxDepth = 4)

        for (ini in iniFiles) {
            val raw = runCatching { ini.readText(Charsets.UTF_8) }.getOrNull() ?: continue
            val text = stripBom(raw)
            val constants = HashMap<String, String>()

            data class RawKeySec(
                val section: String,
                var key: String = "",
                var varName: String = "",
                var hasKey: Boolean = false
            )

            val keySections = mutableListOf<RawKeySec>()
            var currentSec = ""
            var curKeySec: RawKeySec? = null

            for (line in text.lineSequence()) {
                val active = stripCommentAndTrim(line)
                if (active.isEmpty()) continue

                val secName = parseSectionHeader(active)
                if (secName != null) {
                    currentSec = secName
                    curKeySec = null
                    if (secName.startsWith("Key", ignoreCase = true)) {
                        val sec = RawKeySec(secName)
                        keySections.add(sec)
                        curKeySec = sec
                    }
                    continue
                }

                if (currentSec.equals("Constants", ignoreCase = true)) {
                    val parsedVar = parseGlobalVarLine(active)
                    if (parsedVar != null) {
                        constants[parsedVar.first.lowercase(Locale.ROOT)] = parsedVar.second
                    }
                    continue
                }

                val target = curKeySec ?: continue
                val eq = active.indexOf('=')
                if (eq <= 0) continue
                val lhs = active.substring(0, eq).trim()
                val rhs = active.substring(eq + 1).trim()
                if (lhs.equals("key", ignoreCase = true)) {
                    target.key = rhs
                    target.hasKey = true
                } else if (target.varName.isEmpty() && lhs.length >= 2 && lhs[0] == '$') {
                    target.varName = lhs
                }
            }

            for (ks in keySections) {
                if (!ks.hasKey || ks.varName.isEmpty()) continue
                val defVal = constants[ks.varName.lowercase(Locale.ROOT)] ?: ""
                result.add(
                    ModKeyBind(
                        section = ks.section,
                        varName = ks.varName,
                        currentKey = ks.key,
                        defaultVal = defVal,
                        filePath = ini.absolutePath
                    )
                )
            }
        }
        return result
    }

    fun writeKeyBind(bind: ModKeyBind, newKey: String?, newDefaultVal: String?): Boolean {
        val file = File(bind.filePath)
        if (!file.isFile) return false

        val cleanKey = newKey?.trim().orEmpty()
        val cleanDefault = newDefaultVal?.trim().orEmpty()
        if (cleanKey.isNotEmpty() && !isValidKeyValue(cleanKey)) return false
        if (cleanDefault.isNotEmpty() && cleanDefault.any { it.code < 32 }) return false
        if (cleanKey.isEmpty() && (cleanDefault.isEmpty() || bind.varName.isEmpty())) return true

        val bytes = runCatching { file.readBytes() }.getOrNull() ?: return false
        val hasBom = bytes.size >= 3 &&
            bytes[0] == 0xEF.toByte() &&
            bytes[1] == 0xBB.toByte() &&
            bytes[2] == 0xBF.toByte()
        val bodyText = String(bytes, if (hasBom) 3 else 0, bytes.size - if (hasBom) 3 else 0, Charsets.UTF_8)
        val eol = if (bodyText.contains("\r\n")) "\r\n" else "\n"
        val lines = splitLinesPreserveEmpty(bodyText).toMutableList()

        var currentSec = ""
        var editedKey = false

        for (i in lines.indices) {
            val active = stripCommentAndTrim(lines[i])
            if (active.isEmpty()) continue

            val secName = parseSectionHeader(active)
            if (secName != null) {
                currentSec = secName
                continue
            }

            if (cleanKey.isNotEmpty() && !editedKey && currentSec.equals(bind.section, ignoreCase = true)) {
                val eq = active.indexOf('=')
                if (eq > 0 && active.substring(0, eq).trim().equals("key", ignoreCase = true)) {
                    lines[i] = replaceValueAfterEquals(lines[i], cleanKey)
                    editedKey = true
                }
            } else if (cleanDefault.isNotEmpty() && bind.varName.isNotEmpty() && currentSec.equals("Constants", ignoreCase = true)) {
                val gv = parseGlobalVarLine(active)
                if (gv != null && gv.first.equals(bind.varName, ignoreCase = true)) {
                    lines[i] = replaceValueAfterEquals(lines[i], cleanDefault)
                }
            }
        }

        val outBody = lines.joinToString(eol)
        val outBytes = if (hasBom) {
            byteArrayOf(0xEF.toByte(), 0xBB.toByte(), 0xBF.toByte()) + outBody.toByteArray(Charsets.UTF_8)
        } else {
            outBody.toByteArray(Charsets.UTF_8)
        }

        if (outBytes.contentEquals(bytes)) return true

        val bakFile = File(file.absolutePath + BAK_SUFFIX)
        if (!bakFile.exists()) {
            runCatching { file.copyTo(bakFile, overwrite = false) }.onFailure { return false }
        }
        return runCatching {
            file.writeBytes(outBytes)
            true
        }.getOrElse { false }
    }

    fun restoreIniBackups(modDir: File): Int {
        if (!modDir.isDirectory) return 0
        var restored = 0
        val baks = mutableListOf<File>()
        collectBakFiles(modDir, depth = 0, maxDepth = 6, out = baks)
        for (bak in baks) {
            val path = bak.absolutePath
            if (!path.endsWith(BAK_SUFFIX)) continue
            val orig = File(path.substring(0, path.length - BAK_SUFFIX.length))
            val ok = runCatching {
                bak.copyTo(orig, overwrite = true)
                bak.delete()
                true
            }.getOrElse { false }
            if (ok) restored++
        }
        return restored
    }

    fun applyHashFixes(modDir: File, rules: List<ExtHashFix>): Pair<Int, Int> {
        if (!modDir.isDirectory || rules.isEmpty()) return 0 to 0
        val fixMap = HashMap<String, String>()
        for (r in rules) {
            val oldH = r.oldHash.trim()
            val newH = r.newHash.trim()
            if (!isValidHashToken(oldH) || !isValidHashToken(newH)) continue
            if (oldH.equals(newH, ignoreCase = true)) continue
            fixMap[oldH.lowercase(Locale.ROOT)] = newH
        }
        if (fixMap.isEmpty()) return 0 to 0

        var filesChanged = 0
        var totalReplaced = 0
        val iniFiles = collectActiveIniFiles(modDir, maxDepth = 5)

        for (ini in iniFiles) {
            val bytes = runCatching { ini.readBytes() }.getOrNull() ?: continue
            val hasBom = bytes.size >= 3 &&
                bytes[0] == 0xEF.toByte() &&
                bytes[1] == 0xBB.toByte() &&
                bytes[2] == 0xBF.toByte()
            val bodyText = String(bytes, if (hasBom) 3 else 0, bytes.size - if (hasBom) 3 else 0, Charsets.UTF_8)
            val eol = if (bodyText.contains("\r\n")) "\r\n" else "\n"
            val lines = splitLinesPreserveEmpty(bodyText).toMutableList()
            var fileReplaced = 0

            for (i in lines.indices) {
                val active = stripCommentAndTrim(lines[i])
                if (active.isEmpty()) continue
                val eq = active.indexOf('=')
                if (eq <= 0) continue
                val lhs = active.substring(0, eq).trim()
                if (!lhs.equals("hash", ignoreCase = true)) continue
                val rhs = active.substring(eq + 1).trim()
                val replacement = fixMap[rhs.lowercase(Locale.ROOT)] ?: continue
                if (rhs.equals(replacement, ignoreCase = true)) continue
                lines[i] = replaceValueAfterEquals(lines[i], replacement)
                fileReplaced++
            }

            if (fileReplaced > 0) {
                val outBody = lines.joinToString(eol)
                val outBytes = if (hasBom) {
                    byteArrayOf(0xEF.toByte(), 0xBB.toByte(), 0xBF.toByte()) + outBody.toByteArray(Charsets.UTF_8)
                } else {
                    outBody.toByteArray(Charsets.UTF_8)
                }
                val bakFile = File(ini.absolutePath + BAK_SUFFIX)
                if (!bakFile.exists()) {
                    if (runCatching { ini.copyTo(bakFile, overwrite = false) }.isFailure) continue
                }
                if (runCatching { ini.writeBytes(outBytes) }.isSuccess) {
                    filesChanged++
                    totalReplaced += fileReplaced
                }
            }
        }
        return filesChanged to totalReplaced
    }

    fun parseHashFixCsv(text: String): List<ExtHashFix> {
        val out = mutableListOf<ExtHashFix>()
        for (line in text.lineSequence()) {
            val trimmed = line.trim()
            if (trimmed.isEmpty() || trimmed.startsWith("#") || trimmed.startsWith(";")) continue
            val parts = if (trimmed.contains('\t')) trimmed.split('\t') else trimmed.split(',')
            if (parts.size < 2) continue
            val oldH = parts[0].trim()
            val newH = parts[1].trim()
            if (!isValidHashToken(oldH) || !isValidHashToken(newH)) continue
            val note = if (parts.size >= 3) parts[2].trim() else ""
            out.add(ExtHashFix(oldH, newH, note))
        }
        return out
    }

    fun loadRulesFromExtensionStore(
        extId: String,
        manifestFixes: List<ExtHashFix> = emptyList()
    ): List<ExtHashFix> {
        val csvText = ExtensionStore.readText(extId, "data/hashfix.csv")
            ?: ExtensionStore.fileByRole(extId, "hashfix")?.let { path ->
                runCatching { File(path).readText(Charsets.UTF_8) }.getOrNull()
            }
        val csvRules = if (!csvText.isNullOrBlank()) parseHashFixCsv(csvText) else emptyList()
        val merged = LinkedHashMap<String, ExtHashFix>()
        for (r in csvRules) {
            val oldH = r.oldHash.trim()
            val newH = r.newHash.trim()
            if (!isValidHashToken(oldH) || !isValidHashToken(newH)) continue
            if (oldH.equals(newH, ignoreCase = true)) continue
            val key = "${oldH.lowercase(Locale.ROOT)}->${newH.lowercase(Locale.ROOT)}"
            if (!merged.containsKey(key)) {
                merged[key] = ExtHashFix(oldH, newH, r.note.trim())
            }
        }
        for (r in manifestFixes) {
            val oldH = r.oldHash.trim()
            val newH = r.newHash.trim()
            if (!isValidHashToken(oldH) || !isValidHashToken(newH)) continue
            if (oldH.equals(newH, ignoreCase = true)) continue
            val key = "${oldH.lowercase(Locale.ROOT)}->${newH.lowercase(Locale.ROOT)}"
            if (!merged.containsKey(key)) {
                merged[key] = ExtHashFix(oldH, newH, r.note.trim())
            }
        }
        return merged.values.toList()
    }

    fun runOrFixNnFix(modDir: File, dryRun: Boolean): Pair<Int, String> {
        if (!modDir.isDirectory) return 0 to "Mod folder not found"
        val iniFiles = collectActiveIniFiles(modDir, maxDepth = 6)
        if (iniFiles.isEmpty()) return 0 to "No .ini files found"

        data class Bind(val lineIdx: Int, val slot: Int, val ref: String)
        data class PendingFileEdit(
            val file: File,
            val relPath: String,
            val origBytes: ByteArray,
            val outBytes: ByteArray
        )

        var totalChanges = 0
        val reportLines = mutableListOf<String>()
        val pendingEdits = mutableListOf<PendingFileEdit>()

        for (ini in iniFiles) {
            val bytes = runCatching { ini.readBytes() }.getOrNull() ?: continue
            if (bytes.size >= 2 && bytes[0] == 0xFF.toByte() && bytes[1] == 0xFE.toByte()) continue
            val hasBom = bytes.size >= 3 &&
                bytes[0] == 0xEF.toByte() &&
                bytes[1] == 0xBB.toByte() &&
                bytes[2] == 0xBF.toByte()
            val bodyText = String(bytes, if (hasBom) 3 else 0, bytes.size - if (hasBom) 3 else 0, Charsets.UTF_8)
            val eol = if (bodyText.contains("\r\n")) "\r\n" else "\n"
            val lines = splitLinesPreserveEmpty(bodyText)

            if (isLibraryIni(lines)) continue

            data class SectionSpan(val name: String, val start: Int, val end: Int)
            val spans = mutableListOf<SectionSpan>()
            var openName: String? = null
            var openStart = 0
            for (i in lines.indices) {
                val sec = parseSectionHeader(lines[i].trim())
                if (sec != null) {
                    if (openName != null) {
                        spans.add(SectionSpan(openName, openStart, i))
                    }
                    openName = sec
                    openStart = i
                }
            }
            if (openName != null) {
                spans.add(SectionSpan(openName, openStart, lines.size))
            }

            val insertAfter = HashMap<Int, MutableList<String>>()
            val relPath = ini.relativeTo(modDir).path.replace('\\', '/')

            for (sec in spans) {
                if (!isCharacterTextureSection(sec.name)) continue

                val group = mutableListOf<Bind>()
                var hasFix = false
                var inserted = false

                fun flushGroup() {
                    if (group.isEmpty()) return
                    val fixLine = classifyFixLine(group.map { it.slot to it.ref })
                    if (fixLine != null && !hasFix && !inserted) {
                        val anchor = group.last().lineIdx
                        val indent = leadingWhitespace(lines[group.first().lineIdx])
                        val existingList = insertAfter[anchor] ?: mutableListOf<String>().also { insertAfter[anchor] = it }
                        existingList.add("$indent$fixLine")
                        totalChanges++
                        inserted = true
                        val kindLabel = if (fixLine == ORFIX_RUN) "ORFix" else "NNFix"
                        reportLines.add("$relPath [${sec.name}] L${anchor + 1}: + $kindLabel")
                    }
                    group.clear()
                    hasFix = false
                }

                for (i in (sec.start + 1) until sec.end) {
                    val code = stripCommentAndTrim(lines[i])
                    if (code.isEmpty()) continue
                    if (isBranchKeyword(code)) {
                        flushGroup()
                        inserted = false
                        continue
                    }
                    if (isFixRunLine(code)) {
                        hasFix = true
                        continue
                    }
                    val bind = parsePsBind(code)
                    if (bind != null) {
                        if (!isResourceRef(bind.second)) {
                            group.clear()
                            hasFix = false
                            continue
                        }
                        if (bind.first == 0 && group.isNotEmpty()) {
                            flushGroup()
                            inserted = false
                        }
                        group.add(Bind(i, bind.first, bind.second))
                        hasFix = false
                        continue
                    }
                    val eq = code.indexOf('=')
                    if (eq > 0) {
                        val k = code.substring(0, eq).trim().lowercase(Locale.ROOT)
                        if (k == "run" || k in DRAW_KEYS) {
                            flushGroup()
                        }
                    }
                }
                flushGroup()
            }

            if (insertAfter.isNotEmpty()) {
                val outLines = ArrayList<String>(lines.size + insertAfter.size)
                for (i in lines.indices) {
                    outLines.add(lines[i])
                    val extra = insertAfter[i]
                    if (extra != null) {
                        outLines.addAll(extra)
                    }
                }
                val outBody = outLines.joinToString(eol)
                val outBytes = if (hasBom) {
                    byteArrayOf(0xEF.toByte(), 0xBB.toByte(), 0xBF.toByte()) + outBody.toByteArray(Charsets.UTF_8)
                } else {
                    outBody.toByteArray(Charsets.UTF_8)
                }
                pendingEdits.add(PendingFileEdit(ini, relPath, bytes, outBytes))
            }
        }

        if (!dryRun && pendingEdits.isNotEmpty()) {
            val stamp = SimpleDateFormat("yyyyMMdd-HHmmss-SSS", Locale.US).format(Date())
            val backupRoot = File(modDir, FIX_BACKUP_DIR)
            var batchDir = File(backupRoot, stamp)
            var suffix = 1
            while (batchDir.exists() && suffix < 1000) {
                batchDir = File(backupRoot, "$stamp-$suffix")
                suffix++
            }
            batchDir.mkdirs()

            for (edit in pendingEdits) {
                val bakTarget = File(batchDir, edit.relPath)
                bakTarget.parentFile?.mkdirs()
                bakTarget.writeBytes(edit.origBytes)
            }
            File(batchDir, "_files.txt").writeText(
                pendingEdits.joinToString("\n") { it.relPath },
                Charsets.UTF_8
            )
            for (edit in pendingEdits) {
                edit.file.writeBytes(edit.outBytes)
            }
        }

        val summary = if (reportLines.isEmpty()) {
            "No missing ORFix/NNFix found (${iniFiles.size} INI scanned)"
        } else {
            reportLines.joinToString("\n")
        }
        return totalChanges to summary
    }

    fun rollbackModFix(modDir: File): Boolean {
        val backupRoot = File(modDir, FIX_BACKUP_DIR)
        if (!backupRoot.isDirectory) return false
        val batches = backupRoot.listFiles()
            ?.filter { it.isDirectory }
            ?.sortedByDescending { it.name }
            ?: return false
        val newest = batches.firstOrNull() ?: return false

        var restoredAny = false
        newest.walkTopDown().forEach { f ->
            if (f.isFile && f.name != "_files.txt") {
                val rel = f.relativeTo(newest).path
                val target = File(modDir, rel)
                target.parentFile?.mkdirs()
                runCatching {
                    f.copyTo(target, overwrite = true)
                    restoredAny = true
                }
            }
        }
        if (restoredAny) {
            newest.deleteRecursively()
            if (backupRoot.listFiles()?.isEmpty() == true) {
                backupRoot.delete()
            }
        }
        return restoredAny
    }

    fun detectCharacter(modDir: File, hashDb: Map<String, String>): String {
        if (!modDir.isDirectory || hashDb.isEmpty()) return ""
        val iniFiles = collectActiveIniFiles(modDir, maxDepth = 4)
        for (ini in iniFiles) {
            val text = runCatching { ini.readText(Charsets.UTF_8) }.getOrNull() ?: continue
            for (line in text.lineSequence()) {
                val active = stripCommentAndTrim(line)
                if (active.isEmpty()) continue
                val eq = active.indexOf('=')
                if (eq <= 0) continue
                val lhs = active.substring(0, eq).trim()
                if (!lhs.equals("hash", ignoreCase = true)) continue
                val rhs = active.substring(eq + 1).trim().lowercase(Locale.ROOT)
                val match = hashDb[rhs]
                if (!match.isNullOrBlank()) return match
            }
        }
        return ""
    }

    fun detectHashConflicts(modsRootDir: File): List<ModHashConflict> {
        if (!modsRootDir.isDirectory) return emptyList()
        val enabledModDirs = modsRootDir.listFiles()
            ?.filter { it.isDirectory && !shouldSkipDir(it.name) }
            ?.sortedBy { it.name.lowercase(Locale.ROOT) }
            ?: return emptyList()

        val byHash = LinkedHashMap<String, MutableList<ModHashConflictEntry>>()

        for (modDir in enabledModDirs) {
            val iniFiles = collectActiveIniFiles(modDir, maxDepth = 5)
            for (ini in iniFiles) {
                val raw = runCatching { ini.readText(Charsets.UTF_8) }.getOrNull() ?: continue
                val lines = splitLinesPreserveEmpty(stripBom(raw))
                if (isLibraryIni(lines)) continue
                val relPath = ini.relativeTo(modDir).path.replace('\\', '/')

                var currentSec: String? = null
                val sectionActiveLines = mutableListOf<String>()

                fun flushSection() {
                    val secName = currentSec ?: return
                    if (sectionActiveLines.isEmpty()) return
                    if (!hasRealOverrideDeclaration(sectionActiveLines)) return

                    val seenInSection = HashSet<String>()
                    for (code in sectionActiveLines) {
                        val eq = code.indexOf('=')
                        if (eq <= 0) continue
                        val lhs = code.substring(0, eq).trim()
                        if (!lhs.equals("hash", ignoreCase = true)) continue
                        val rhs = code.substring(eq + 1).trim().lowercase(Locale.ROOT)
                        if (!isValidHashToken(rhs)) continue
                        if (seenInSection.add(rhs)) {
                            val list = byHash.getOrPut(rhs) { mutableListOf() }
                            list.add(ModHashConflictEntry(modDir.name, relPath, secName))
                        }
                    }
                }

                for (line in lines) {
                    val active = stripCommentAndTrim(line)
                    if (active.isEmpty()) continue
                    val sec = parseSectionHeader(active)
                    if (sec != null) {
                        flushSection()
                        currentSec = sec
                        sectionActiveLines.clear()
                    } else if (currentSec != null) {
                        sectionActiveLines.add(active)
                    }
                }
                flushSection()
            }
        }

        val conflicts = mutableListOf<ModHashConflict>()
        for ((hash, entries) in byHash) {
            val distinctMods = entries.map { it.modName }.distinct()
            if (distinctMods.size >= 2) {
                conflicts.add(ModHashConflict(hash, entries))
            }
        }
        conflicts.sortBy { it.hash }
        return conflicts
    }

    private fun hasRealOverrideDeclaration(activeLines: List<String>): Boolean {
        for (code in activeLines) {
            if (isBranchKeyword(code)) continue
            val eq = code.indexOf('=')
            if (eq <= 0) {
                val lowNoEq = code.lowercase(Locale.ROOT)
                if (lowNoEq in DRAW_KEYS || lowNoEq.startsWith("checktextureoverride")) {
                    return true
                }
                continue
            }
            val rawLhs = code.substring(0, eq).trim().lowercase(Locale.ROOT)
            val lhs = rawLhs.removePrefix("pre ").removePrefix("post ").trim()
            val rhs = code.substring(eq + 1).trim().lowercase(Locale.ROOT)
            if (lhs == "hash" || lhs.startsWith("match_") || lhs == "allow_duplicate_hash") {
                continue
            }
            if (lhs in DRAW_KEYS ||
                lhs == "handling" ||
                lhs == "run" ||
                lhs == "checktextureoverride" ||
                lhs == "filter_index" ||
                lhs == "ib" ||
                lhs == "this" ||
                lhs.startsWith("vb") ||
                lhs.startsWith("ps-") ||
                lhs.startsWith("vs-") ||
                lhs.startsWith("gs-") ||
                lhs.startsWith("hs-") ||
                lhs.startsWith("ds-") ||
                lhs.startsWith("cs-") ||
                lhs.startsWith("om-") ||
                lhs.startsWith("so-") ||
                lhs.startsWith("$") ||
                lhs.startsWith("local ") ||
                rhs.startsWith("resource") ||
                rhs.startsWith("commandlist")
            ) {
                return true
            }
        }
        return false
    }

    fun checkEndfieldCompatibility(modDir: File): EndfieldCompatReport {
        if (!modDir.isDirectory) {
            return EndfieldCompatReport(
                modName = modDir.name,
                iniFilesScanned = 0,
                referencedFilesChecked = 0,
                missingFiles = emptyList(),
                emptySections = emptyList(),
                invalidSections = emptyList(),
                warnings = listOf("Mod folder not found")
            )
        }
        val iniFiles = collectActiveIniFiles(modDir, maxDepth = 6)
        if (iniFiles.isEmpty()) {
            return EndfieldCompatReport(
                modName = modDir.name,
                iniFilesScanned = 0,
                referencedFilesChecked = 0,
                missingFiles = emptyList(),
                emptySections = emptyList(),
                invalidSections = emptyList(),
                warnings = listOf("No active .ini files found")
            )
        }

        var refsChecked = 0
        val missingFiles = mutableListOf<String>()
        val emptySections = mutableListOf<String>()
        val invalidSections = mutableListOf<String>()
        val warnings = mutableListOf<String>()

        for (ini in iniFiles) {
            val relIni = ini.relativeTo(modDir).path.replace('\\', '/')
            val bytes = runCatching { ini.readBytes() }.getOrNull()
            if (bytes == null) {
                warnings.add("$relIni: unreadable file")
                continue
            }
            if (isUtf16Bom(bytes)) {
                warnings.add("$relIni: UTF-16 encoding skipped")
                continue
            }
            val hasBom = isUtf8Bom(bytes)
            val text = String(bytes, if (hasBom) 3 else 0, bytes.size - if (hasBom) 3 else 0, Charsets.UTF_8)
            val lines = splitLinesPreserveEmpty(text)
            val baseDir = ini.parentFile ?: modDir

            var currentSec: String? = null
            var secStartLine = 0
            var secHasBody = false

            fun flushSec() {
                val s = currentSec ?: return
                if (!secHasBody) {
                    emptySections.add("$relIni [$s] (L$secStartLine)")
                }
            }

            for (idx in lines.indices) {
                val lineNum = idx + 1
                val active = stripCommentAndTrim(lines[idx])
                if (active.isEmpty()) continue

                if (active.startsWith("[")) {
                    flushSec()
                    val parsed = parseSectionHeader(active)
                    if (parsed.isNullOrBlank()) {
                        invalidSections.add("$relIni L$lineNum: $active")
                        currentSec = null
                    } else {
                        currentSec = parsed
                        secStartLine = lineNum
                        secHasBody = false
                    }
                    continue
                }

                if (currentSec != null) {
                    secHasBody = true
                }

                val eq = active.indexOf('=')
                if (eq > 0) {
                    val lhs = active.substring(0, eq).trim().lowercase(Locale.ROOT)
                    val rhsRaw = active.substring(eq + 1).trim().trim('"').trim('\'')
                    val rhsLow = rhsRaw.lowercase(Locale.ROOT)
                    val isRefExt = ENDFIELD_REF_EXTS.any { rhsLow.endsWith(it) }
                    if ((lhs == "filename" || lhs == "file" || isRefExt) &&
                        rhsRaw.isNotEmpty() &&
                        !rhsLow.startsWith("http://") &&
                        !rhsLow.startsWith("https://") &&
                        !rhsRaw.contains('*') &&
                        (isRefExt || rhsRaw.contains('/') || rhsRaw.contains('\\'))
                    ) {
                        refsChecked++
                        val (exactExists, ciExists) = checkRelativeFileExists(baseDir, rhsRaw)
                        if (!ciExists) {
                            missingFiles.add("$relIni L$lineNum: $rhsRaw")
                        } else if (!exactExists) {
                            warnings.add("$relIni L$lineNum: case mismatch for $rhsRaw")
                        }
                    }
                }
            }
            flushSec()
        }

        return EndfieldCompatReport(
            modName = modDir.name,
            iniFilesScanned = iniFiles.size,
            referencedFilesChecked = refsChecked,
            missingFiles = missingFiles,
            emptySections = emptySections,
            invalidSections = invalidSections,
            warnings = warnings
        )
    }

    private fun checkRelativeFileExists(baseDir: File, relPath: String): Pair<Boolean, Boolean> {
        val norm = relPath.replace('\\', '/').trim().trimStart('/')
        if (norm.isEmpty()) return false to false
        val exact = File(baseDir, norm)
        if (exact.isFile) return true to true

        val parts = norm.split('/').filter { it.isNotEmpty() && it != "." }
        var cur: File = baseDir
        for (i in parts.indices) {
            val seg = parts[i]
            if (seg == "..") {
                cur = cur.parentFile ?: return false to false
                continue
            }
            val direct = File(cur, seg)
            if (direct.exists()) {
                cur = direct
                continue
            }
            val match = cur.listFiles()?.firstOrNull { it.name.equals(seg, ignoreCase = true) }
                ?: return false to false
            cur = match
        }
        return false to cur.isFile
    }

    fun isUnity6BundleHashName(name: String): Boolean {
        val fileName = name.substringAfterLast('/').substringAfterLast('\\').trim()
        if (fileName.isEmpty()) return false
        return UNITY6_BUNDLE_HEX32_REGEX.matches(fileName)
    }

    fun classifyBlueArchiveBundleHash(name: String): BaBundleHashInfo {
        val fileName = name.substringAfterLast('/').substringAfterLast('\\').trim()
        if (fileName.isEmpty()) return BaBundleHashInfo(BaBundleHashKind.UNKNOWN, "")
        UNITY6_BUNDLE_HEX32_REGEX.matchEntire(fileName)?.let { m ->
            return BaBundleHashInfo(BaBundleHashKind.UNITY6_HEX32, m.groupValues[1].lowercase(Locale.ROOT))
        }
        LEGACY_BUNDLE_CRC_REGEX.matchEntire(fileName)?.let { m ->
            return BaBundleHashInfo(BaBundleHashKind.DECIMAL_CRC, m.groupValues[1])
        }
        return BaBundleHashInfo(BaBundleHashKind.UNKNOWN, "")
    }

    fun isBlueArchiveBundleName(name: String): Boolean {
        return classifyBlueArchiveBundleHash(name).kind != BaBundleHashKind.UNKNOWN
    }

    fun optimizeModInis(modDir: File): IniOptimizeResult {
        if (!modDir.isDirectory) return IniOptimizeResult(0, 0, 0, 0L)
        val iniFiles = collectActiveIniFiles(modDir, maxDepth = 6)
        if (iniFiles.isEmpty()) return IniOptimizeResult(0, 0, 0, 0L)

        var filesOptimized = 0
        var linesRemoved = 0
        var bytesSaved = 0L

        for (ini in iniFiles) {
            val bytes = runCatching { ini.readBytes() }.getOrNull() ?: continue
            if (isUtf16Bom(bytes)) continue
            val hasBom = isUtf8Bom(bytes)
            val bodyText = String(bytes, if (hasBom) 3 else 0, bytes.size - if (hasBom) 3 else 0, Charsets.UTF_8)
            val eol = if (bodyText.contains("\r\n")) "\r\n" else "\n"
            val lines = splitLinesPreserveEmpty(bodyText)

            val outLines = ArrayList<String>(lines.size)
            var blankRun = 0
            var removedInFile = 0

            for (i in lines.indices) {
                val trimmed = lines[i].trimEnd { it == ' ' || it == '\t' }
                val isLastTrailingEmpty = (i == lines.lastIndex) && trimmed.isEmpty() && bodyText.endsWith("\n")
                if (trimmed.isEmpty() && !isLastTrailingEmpty) {
                    blankRun++
                    if (blankRun <= 2) {
                        outLines.add("")
                    } else {
                        removedInFile++
                    }
                } else {
                    if (!isLastTrailingEmpty) {
                        blankRun = 0
                    }
                    outLines.add(trimmed)
                }
            }

            val outBody = outLines.joinToString(eol)
            val outBytes = if (hasBom) {
                byteArrayOf(0xEF.toByte(), 0xBB.toByte(), 0xBF.toByte()) + outBody.toByteArray(Charsets.UTF_8)
            } else {
                outBody.toByteArray(Charsets.UTF_8)
            }

            if (outBytes.contentEquals(bytes)) continue

            val bakFile = File(ini.absolutePath + BAK_SUFFIX)
            if (!bakFile.exists()) {
                if (runCatching { ini.copyTo(bakFile, overwrite = false) }.isFailure) continue
            }
            if (runCatching { ini.writeBytes(outBytes) }.isSuccess) {
                filesOptimized++
                linesRemoved += removedInFile
                val delta = (bytes.size - outBytes.size).toLong()
                if (delta > 0L) bytesSaved += delta
            }
        }

        return IniOptimizeResult(
            filesScanned = iniFiles.size,
            filesOptimized = filesOptimized,
            linesRemoved = linesRemoved,
            bytesSaved = bytesSaved
        )
    }

    private fun isUtf8Bom(bytes: ByteArray): Boolean {
        return bytes.size >= 3 &&
            bytes[0] == 0xEF.toByte() &&
            bytes[1] == 0xBB.toByte() &&
            bytes[2] == 0xBF.toByte()
    }

    private fun isUtf16Bom(bytes: ByteArray): Boolean {
        if (bytes.size < 2) return false
        val le = bytes[0] == 0xFF.toByte() && bytes[1] == 0xFE.toByte()
        val be = bytes[0] == 0xFE.toByte() && bytes[1] == 0xFF.toByte()
        return le || be
    }

    private fun collectActiveIniFiles(modDir: File, maxDepth: Int): List<File> {
        val out = mutableListOf<File>()
        fun walk(dir: File, depth: Int) {
            if (depth > maxDepth) return
            val children = dir.listFiles()?.sortedBy { it.name.lowercase(Locale.ROOT) } ?: return
            for (f in children) {
                val n = f.name
                if (f.isDirectory) {
                    if (!shouldSkipDir(n)) walk(f, depth + 1)
                } else if (f.isFile &&
                    n.endsWith(".ini", ignoreCase = true) &&
                    !n.startsWith("DISABLED", ignoreCase = true) &&
                    !n.endsWith(BAK_SUFFIX, ignoreCase = true)
                ) {
                    out.add(f)
                }
            }
        }
        walk(modDir, 0)
        return out
    }

    private fun collectBakFiles(dir: File, depth: Int, maxDepth: Int, out: MutableList<File>) {
        if (depth > maxDepth) return
        val children = dir.listFiles() ?: return
        for (f in children) {
            if (f.isDirectory) {
                if (!f.name.equals(FIX_BACKUP_DIR, ignoreCase = true) &&
                    !f.name.equals("__MACOSX", ignoreCase = true)
                ) {
                    collectBakFiles(f, depth + 1, maxDepth, out)
                }
            } else if (f.isFile && f.name.endsWith(".ini$BAK_SUFFIX", ignoreCase = true)) {
                out.add(f)
            }
        }
    }

    private fun shouldSkipDir(name: String): Boolean {
        return name.equals(FIX_BACKUP_DIR, ignoreCase = true) ||
            name.equals("__MACOSX", ignoreCase = true) ||
            name.startsWith("DISABLED", ignoreCase = true) ||
            name.startsWith(".")
    }

    private fun stripBom(s: String): String = if (s.startsWith("\uFEFF")) s.substring(1) else s

    private fun stripCommentAndTrim(line: String): String {
        val semi = line.indexOf(';')
        val code = if (semi >= 0) line.substring(0, semi) else line
        return code.trim()
    }

    private fun parseSectionHeader(active: String): String? {
        if (active.length < 3 || active[0] != '[') return null
        val close = active.indexOf(']')
        if (close <= 1) return null
        val rest = active.substring(close + 1).trim()
        if (rest.isNotEmpty() && !rest.startsWith(";")) return null
        return active.substring(1, close).trim()
    }

    private fun parseGlobalVarLine(active: String): Pair<String, String>? {
        val eq = active.indexOf('=')
        if (eq <= 0) return null
        val lhs = active.substring(0, eq).trim()
        val rhs = active.substring(eq + 1).trim()
        val tokens = lhs.split(Regex("\\s+"))
        if (tokens.isEmpty() || !tokens[0].equals("global", ignoreCase = true)) return null
        val varToken = tokens.lastOrNull { it.startsWith("$") && it.length >= 2 } ?: return null
        return varToken to rhs
    }

    private fun replaceValueAfterEquals(rawLine: String, newValue: String): String {
        val semi = rawLine.indexOf(';')
        val codePart = if (semi >= 0) rawLine.substring(0, semi) else rawLine
        val commentPart = if (semi >= 0) rawLine.substring(semi) else ""
        val eq = codePart.indexOf('=')
        if (eq < 0) return rawLine
        val afterEq = codePart.substring(eq + 1)
        val leadingWsLen = afterEq.indexOfFirst { !it.isWhitespace() }.let { if (it < 0) 0 else it }
        val leadingWs = if (leadingWsLen > 0) afterEq.substring(0, leadingWsLen) else " "
        val trimmedCode = codePart.trimEnd()
        val trailingWsStart = if (trimmedCode.length < codePart.length) trimmedCode.length else codePart.length
        val trailingWs = if (commentPart.isNotEmpty() && trailingWsStart < codePart.length) {
            codePart.substring(trailingWsStart)
        } else if (commentPart.isNotEmpty()) {
            " "
        } else {
            ""
        }
        return codePart.substring(0, eq + 1) + leadingWs + newValue + trailingWs + commentPart
    }

    private fun splitLinesPreserveEmpty(text: String): List<String> {
        val list = mutableListOf<String>()
        var start = 0
        while (true) {
            val nl = text.indexOf('\n', start)
            if (nl < 0) {
                list.add(text.substring(start).trimEnd('\r'))
                break
            } else {
                list.add(text.substring(start, nl).trimEnd('\r'))
                start = nl + 1
            }
        }
        return list
    }

    private fun isValidKeyValue(key: String): Boolean {
        if (key.isEmpty() || key.length > 64) return false
        return key.none { it.code < 32 || it == ';' || it == '=' || it == '[' || it == ']' }
    }

    private fun isValidHashToken(h: String): Boolean {
        if (h.length !in 4..32) return false
        return h.all { (it in '0'..'9') || (it in 'a'..'f') || (it in 'A'..'F') }
    }

    private fun isLibraryIni(lines: List<String>): Boolean {
        for (line in lines) {
            val code = stripCommentAndTrim(line)
            if (code.isEmpty()) continue
            if (code.startsWith("[")) break
            val eq = code.indexOf('=')
            if (eq > 0 && code.substring(0, eq).trim().equals("namespace", ignoreCase = true)) {
                val ns = code.substring(eq + 1).trim().lowercase(Locale.ROOT)
                return ns == "texfx" || ns == "gimi" || ns == "orfix" ||
                    ns.startsWith("global\\") || ns.contains("shaderfix")
            }
        }
        return false
    }

    private fun isCharacterTextureSection(sectionName: String): Boolean {
        if (!sectionName.startsWith("TextureOverride", ignoreCase = true)) return false
        val tokens = splitNameTokens(sectionName)
        return tokens.none { it in NON_CHARACTER_TOKENS }
    }

    private fun splitNameTokens(s: String): List<String> {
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

    private fun isBranchKeyword(code: String): Boolean {
        val low = code.lowercase(Locale.ROOT)
        fun isWord(w: String): Boolean {
            if (!low.startsWith(w)) return false
            return low.length == w.length || low[w.length] == ' ' || low[w.length] == '\t' || low[w.length] == '('
        }
        return isWord("if") || isWord("else") || isWord("elif") || isWord("endif") || low.startsWith("else if")
    }

    private fun isFixRunLine(code: String): Boolean {
        val eq = code.indexOf('=')
        if (eq <= 0) return false
        val k = code.substring(0, eq).trim()
        if (!k.equals("run", ignoreCase = true)) return false
        val v = code.substring(eq + 1).trim().lowercase(Locale.ROOT)
        return v == "commandlist\\global\\orfix\\orfix" || v == "commandlist\\global\\orfix\\nnfix"
    }

    private fun parsePsBind(code: String): Pair<Int, String>? {
        val eq = code.indexOf('=')
        if (eq <= 0) return null
        val k = code.substring(0, eq).trim().lowercase(Locale.ROOT)
        if (!k.startsWith("ps-t") || k.length < 5) return null
        val slotStr = k.substring(4)
        if (!slotStr.all { it.isDigit() }) return null
        val slot = slotStr.toIntOrNull() ?: return null
        val ref = code.substring(eq + 1).trim()
        return slot to ref
    }

    private fun isResourceRef(v: String): Boolean {
        if (!v.startsWith("resource", ignoreCase = true) || v.length <= 8) return false
        if (v.contains('\\')) return false
        return v.all { it.isLetterOrDigit() || it == '_' || it == '.' || it == '-' }
    }

    private fun extractTextureKind(ref: String): Triple<String, String, String>? {
        var r = ref.lowercase(Locale.ROOT)
        var end = r.length
        while (end > 0 && r[end - 1].isDigit()) end--
        if (end < r.length && end > 0 && (r[end - 1] == '.' || r[end - 1] == '_' || r[end - 1] == '-')) end--
        val suffix = r.substring(end)
        r = r.substring(0, end)
        for (kind in SEMANTIC_KINDS) {
            if (r.endsWith(kind) && r.length > kind.length) {
                val stem = r.substring(0, r.length - kind.length)
                return Triple(stem, kind, suffix)
            }
        }
        return null
    }

    private fun classifyFixLine(binds: List<Pair<Int, String>>): String? {
        val slots = HashMap<Int, String>()
        for ((slot, ref) in binds) {
            if (slots.containsKey(slot)) return null
            slots[slot] = ref
        }
        val layout: List<String> = when {
            slots.size == 2 && slots.containsKey(0) && slots.containsKey(1) -> {
                val k0 = extractTextureKind(slots[0] ?: "")?.second
                val k1 = extractTextureKind(slots[1] ?: "")?.second
                if ((k0 == "diffuse" && k1 == "normalmap") || (k0 == "normalmap" && k1 == "diffuse")) {
                    return ORFIX_RUN
                }
                listOf("diffuse", "lightmap")
            }
            slots.size == 3 && slots.containsKey(0) && slots.containsKey(1) && slots.containsKey(2) ->
                listOf("normalmap", "diffuse", "lightmap")
            slots.size == 4 && slots.containsKey(0) && slots.containsKey(1) && slots.containsKey(2) && slots.containsKey(3) ->
                listOf("diffuse", "lightmap", "metalmap", "shadowramp")
            else -> return null
        }
        var stem0 = ""
        var suf0 = ""
        for (i in layout.indices) {
            val info = extractTextureKind(slots[i] ?: "") ?: return null
            if (info.second != layout[i]) return null
            if (i == 0) {
                stem0 = info.first
                suf0 = info.third
            } else if (info.first != stem0 || info.third != suf0) {
                return null
            }
        }
        return if (layout.size == 3) ORFIX_RUN else NNFIX_RUN
    }

    private fun leadingWhitespace(line: String): String {
        val idx = line.indexOfFirst { it != ' ' && it != '\t' }
        return if (idx <= 0) "" else line.substring(0, idx)
    }
}
