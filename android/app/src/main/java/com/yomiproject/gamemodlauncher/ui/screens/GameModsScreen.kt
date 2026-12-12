package com.yomiproject.gamemodlauncher.ui.screens

import android.content.Intent
import android.net.Uri
import android.os.Build
import android.widget.Toast
import androidx.activity.compose.rememberLauncherForActivityResult
import androidx.activity.result.contract.ActivityResultContracts
import androidx.compose.foundation.BorderStroke
import androidx.compose.foundation.background
import androidx.compose.foundation.clickable
import androidx.compose.foundation.horizontalScroll
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.ExperimentalLayoutApi
import androidx.compose.foundation.layout.FlowRow
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.heightIn
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.items
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.verticalScroll
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.filled.Delete
import androidx.compose.material.icons.filled.Search
import androidx.compose.material.icons.filled.Share
import androidx.compose.material3.AlertDialog
import androidx.compose.material3.Button
import androidx.compose.material3.Checkbox
import androidx.compose.material3.CircularProgressIndicator
import androidx.compose.material3.FilterChip
import androidx.compose.material3.HorizontalDivider
import androidx.compose.material3.Icon
import androidx.compose.material3.IconButton
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.OutlinedButton
import androidx.compose.material3.OutlinedTextField
import androidx.compose.material3.Surface
import androidx.compose.material3.Switch
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.collectAsState
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableIntStateOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.rememberCoroutineScope
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.alpha
import androidx.compose.ui.draw.clip
import androidx.compose.ui.focus.FocusRequester
import androidx.compose.ui.focus.focusRequester
import androidx.compose.ui.layout.ContentScale
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.dp
import androidx.core.content.FileProvider
import androidx.core.content.pm.ShortcutInfoCompat
import androidx.core.content.pm.ShortcutManagerCompat
import androidx.core.graphics.drawable.IconCompat
import androidx.documentfile.provider.DocumentFile
import coil.compose.AsyncImage
import com.yomiproject.gamemodlauncher.MainActivity
import com.yomiproject.gamemodlauncher.R
import com.yomiproject.gamemodlauncher.core.AppLang
import com.yomiproject.gamemodlauncher.core.AppPrefs
import com.yomiproject.gamemodlauncher.core.ArchiveExtractor
import com.yomiproject.gamemodlauncher.core.BaBundleHashKind
import com.yomiproject.gamemodlauncher.core.ModIniTools
import com.yomiproject.gamemodlauncher.core.ModKeyBind
import com.yomiproject.gamemodlauncher.data.CatalogRepository
import com.yomiproject.gamemodlauncher.data.ExtHashFix
import com.yomiproject.gamemodlauncher.data.ExtensionDef
import com.yomiproject.gamemodlauncher.data.HttpClientProvider
import com.yomiproject.gamemodlauncher.data.ModItem
import com.yomiproject.gamemodlauncher.data.ModRepository
import com.yomiproject.gamemodlauncher.data.ModSearchFile
import com.yomiproject.gamemodlauncher.data.PresetItem
import com.yomiproject.gamemodlauncher.data.YomiDownloadManager
import com.yomiproject.gamemodlauncher.ext.gi.GiFixReport
import com.yomiproject.gamemodlauncher.ext.gi.GiModFixer
import com.yomiproject.gamemodlauncher.ui.MenuModsCatalog
import com.yomiproject.gamemodlauncher.ui.MenuSlotDef
import com.yomiproject.gamemodlauncher.ui.components.formatBytes
import com.yomiproject.gamemodlauncher.ui.theme.parseHexColor
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.launch
import kotlinx.coroutines.withContext
import okhttp3.Request
import org.json.JSONObject
import java.io.File
import java.io.FileOutputStream

private const val MIMI_DOCS_URL = "https://github.com/StarBobis/MIMITools"

@OptIn(ExperimentalLayoutApi::class)
@Composable
fun GameModsScreen(
    ext: ExtensionDef,
    lang: AppLang,
    onOpenSearchForGame: () -> Unit,
    modifier: Modifier = Modifier
) {
    val ctx = LocalContext.current
    val scope = rememberCoroutineScope()
    val vi = lang == AppLang.VI
    val prefs by AppPrefs.state.collectAsState()
    val catalogSnap by CatalogRepository.snapshot.collectAsState()

    var mods by remember(ext.id) { mutableStateOf<List<ModItem>>(emptyList()) }
    var presets by remember(ext.id) { mutableStateOf<List<PresetItem>>(emptyList()) }
    var selectedPreset by remember(ext.id) { mutableStateOf<PresetItem?>(null) }
    var query by remember(ext.id) { mutableStateOf("") }
    var selectedCharacter by remember(ext.id) { mutableStateOf<String?>(null) }
    var activeModTab by remember(ext.id) { mutableStateOf("all") }
    var selectedFolders by remember(ext.id) { mutableStateOf<Set<String>>(emptySet()) }
    var openGroup by remember(ext.id) { mutableIntStateOf(4) } // Danh sách mod open by default
    var statusText by remember(ext.id) { mutableStateOf("") }
    var iconVersion by remember(ext.id) { mutableIntStateOf(0) }

    var showPresetSaveDialog by remember { mutableStateOf(false) }
    var showPresetListDialog by remember { mutableStateOf(false) }
    var showPlaylistDialog by remember { mutableStateOf(false) }
    var showDeleteConfirm by remember { mutableStateOf<List<ModItem>?>(null) }
    var showFolderInfoDialog by remember { mutableStateOf(false) }
    var showGameToolsDialog by remember { mutableStateOf(false) }
    var showImporterDialog by remember { mutableStateOf(false) }
    var importerBusy by remember { mutableStateOf(false) }
    var importerStatus by remember { mutableStateOf("") }
    var modMenuTarget by remember { mutableStateOf<ModItem?>(null) }
    var showHashFixDialog by remember { mutableStateOf(false) }
    var customHashFixes by remember(ext.id) { mutableStateOf<List<ExtHashFix>>(emptyList()) }
    var showModFixDialog by remember { mutableStateOf(false) }
    var modFixTarget by remember { mutableStateOf<ModItem?>(null) }
    var pickModForAction by remember { mutableStateOf<String?>(null) }
    var showModUpdatesDialog by remember { mutableStateOf(false) }
    var modUpdatesLoading by remember { mutableStateOf(false) }
    var availableUpdates by remember(ext.id) { mutableStateOf<List<Pair<ModItem, ModSearchFile>>>(emptyList()) }
    var showCleanCheckDialog by remember { mutableStateOf(false) }
    var previewViewerTarget by remember { mutableStateOf<Pair<ModItem, Int>?>(null) }

    val filterFocusRequester = remember { FocusRequester() }

    suspend fun reload() {
        val scanned = ModRepository.scanMods(ctx, ext.id)
        val hashDb = CatalogRepository.getCachedHashDb(ctx, ext.id)
        mods = if (hashDb.isNotEmpty() && scanned.any { it.character.isBlank() }) {
            withContext(Dispatchers.IO) {
                scanned.map { item ->
                    if (item.character.isNotBlank()) item
                    else item.copy(character = ModIniTools.detectCharacter(File(item.path), hashDb))
                }
            }
        } else {
            scanned
        }
        presets = ModRepository.listPresets(ctx, ext.id)
        if (selectedPreset == null || presets.none { it.name == selectedPreset?.name }) {
            selectedPreset = presets.firstOrNull()
        }
    }

    LaunchedEffect(ext.id) {
        reload()
    }

    val importArchiveLauncher = rememberLauncherForActivityResult(ActivityResultContracts.OpenMultipleDocuments()) { uris ->
        if (uris.isNotEmpty()) {
            scope.launch {
                var okCount = 0
                for (u in uris) {
                    val name = DocumentFile.fromSingleUri(ctx, u)?.name ?: "mod.zip"
                    val res = ModRepository.importArchiveFromUri(ctx, ext.id, u, name)
                    if (res.isSuccess) okCount++
                    else statusText = res.exceptionOrNull()?.message ?: "Import error"
                }
                reload()
                Toast.makeText(
                    ctx,
                    if (vi) "Đã nhập $okCount/${uris.size} mod" else "Imported $okCount/${uris.size} mod(s)",
                    Toast.LENGTH_SHORT
                ).show()
            }
        }
    }

    val importFolderLauncher = rememberLauncherForActivityResult(ActivityResultContracts.OpenDocumentTree()) { uri ->
        if (uri != null) {
            scope.launch {
                val res = ModRepository.importFolderFromUri(ctx, ext.id, uri)
                reload()
                val msg = if (res.isSuccess) {
                    if (vi) "Đã nhập thư mục: ${res.getOrNull()}" else "Imported folder: ${res.getOrNull()}"
                } else res.exceptionOrNull()?.message ?: "Error"
                Toast.makeText(ctx, msg, Toast.LENGTH_SHORT).show()
            }
        }
    }

    val changeIconLauncher = rememberLauncherForActivityResult(ActivityResultContracts.OpenDocument()) { uri ->
        if (uri != null) {
            scope.launch {
                val ok = withContext(Dispatchers.IO) {
                    runCatching {
                        val iconDir = File(ctx.filesDir, "game_icons").apply { mkdirs() }
                        val dst = File(iconDir, "${ext.id}.img")
                        ctx.contentResolver.openInputStream(uri)?.use { ins ->
                            FileOutputStream(dst).use { out -> ins.copyTo(out, 32768) }
                        } ?: return@runCatching false
                        true
                    }.getOrElse { false }
                }
                if (ok) {
                    iconVersion++
                    Toast.makeText(ctx, if (vi) "Đã đổi icon" else "Icon updated", Toast.LENGTH_SHORT).show()
                }
            }
        }
    }

    val pickHashCsvLauncher = rememberLauncherForActivityResult(ActivityResultContracts.OpenDocument()) { uri ->
        if (uri != null) {
            scope.launch {
                val parsed = withContext(Dispatchers.IO) {
                    runCatching {
                        ctx.contentResolver.openInputStream(uri)?.bufferedReader(Charsets.UTF_8)?.use {
                            ModIniTools.parseHashFixCsv(it.readText())
                        } ?: emptyList()
                    }.getOrElse { emptyList() }
                }
                customHashFixes = parsed
                Toast.makeText(
                    ctx,
                    if (vi) "Đã nạp ${parsed.size} quy tắc hash từ tệp" else "Loaded ${parsed.size} hash rule(s) from file",
                    Toast.LENGTH_SHORT
                ).show()
            }
        }
    }

    fun openUrlInBrowser(url: String) {
        if (url.isBlank()) return
        runCatching {
            ctx.startActivity(Intent(Intent.ACTION_VIEW, Uri.parse(url)))
        }.onFailure {
            Toast.makeText(ctx, it.message ?: "Cannot open URL", Toast.LENGTH_SHORT).show()
        }
    }

    fun requestPinnedShortcut() {
        if (!ShortcutManagerCompat.isRequestPinShortcutSupported(ctx)) {
            Toast.makeText(
                ctx,
                if (vi) "Android ${Build.VERSION.SDK_INT}: Launcher không hỗ trợ ghim shortcut tự động"
                else "Android ${Build.VERSION.SDK_INT}: Pinned shortcuts not supported",
                Toast.LENGTH_SHORT
            ).show()
            return
        }
        val launchIntent = Intent(ctx, MainActivity::class.java).apply {
            action = Intent.ACTION_VIEW
            putExtra("gameId", ext.id)
        }
        val label = if (vi) ext.nameVi else ext.nameEn
        val shortcut = ShortcutInfoCompat.Builder(ctx, "yomi_game_${ext.id}")
            .setShortLabel(label.take(24))
            .setLongLabel(label)
            .setIcon(IconCompat.createWithResource(ctx, R.mipmap.ic_launcher))
            .setIntent(launchIntent)
            .build()
        ShortcutManagerCompat.requestPinShortcut(ctx, shortcut, null)
        Toast.makeText(
            ctx,
            if (vi) "Đã gửi yêu cầu tạo shortcut cho $label" else "Shortcut pin requested for $label",
            Toast.LENGTH_SHORT
        ).show()
    }

    fun handleSlotAction(slot: MenuSlotDef) {
        if (!slot.androidSupported) {
            Toast.makeText(
                ctx,
                if (vi) "${slot.titleVi}: Chỉ có trên Windows" else "${slot.titleEn}: Windows only",
                Toast.LENGTH_SHORT
            ).show()
            return
        }
        when (slot.id) {
            "open_mods_dir" -> showFolderInfoDialog = true
            "search_mods" -> onOpenSearchForGame()
            "shortcut" -> requestPinnedShortcut()
            "change_icon" -> changeIconLauncher.launch(arrayOf("image/*"))
            "reset_icon" -> {
                File(ctx.filesDir, "game_icons/${ext.id}.img").delete()
                iconVersion++
                Toast.makeText(ctx, if (vi) "Đã khôi phục icon mặc định" else "Default icon restored", Toast.LENGTH_SHORT).show()
            }
            "game_tools" -> showGameToolsDialog = true
            "mimi_docs" -> openUrlInBrowser(MIMI_DOCS_URL)
            "update_hashdb" -> scope.launch {
                statusText = if (vi) "Đang tải bảng nhân vật (${ext.id})..." else "Fetching character table (${ext.id})..."
                runCatching { CatalogRepository.fetchHashDb(ctx, ext.id) }
                    .onSuccess { db ->
                        reload()
                        statusText = if (vi) "Đã cập nhật bảng nhân vật: ${db.size} hash" else "Updated character table: ${db.size} hashes"
                        Toast.makeText(ctx, statusText, Toast.LENGTH_SHORT).show()
                    }
                    .onFailure { err ->
                        statusText = if (vi) "Chưa có/lỗi bảng nhân vật: ${err.message}" else "HashDB error: ${err.message}"
                        Toast.makeText(ctx, statusText, Toast.LENGTH_SHORT).show()
                    }
            }
            "install_importer" -> {
                importerStatus = ""
                showImporterDialog = true
            }
            "tab_3dmigoto" -> activeModTab = if (activeModTab == "3dmigoto") "all" else "3dmigoto"
            "tab_pak" -> activeModTab = if (activeModTab == "pak") "all" else "pak"
            "tab_asset" -> activeModTab = if (activeModTab == "asset") "all" else "asset"
            "tab_skin" -> activeModTab = if (activeModTab == "skin") "all" else "skin"
            "filter_mods" -> {
                runCatching { filterFocusRequester.requestFocus() }
                Toast.makeText(
                    ctx,
                    if (vi) "Nhập từ khoá vào ô lọc bên dưới" else "Enter keywords in the filter box below",
                    Toast.LENGTH_SHORT
                ).show()
            }
            "import_mod" -> importArchiveLauncher.launch(arrayOf("*/*"))
            "import_folder" -> importFolderLauncher.launch(null)
            "reapply_all" -> scope.launch {
                val count = ModRepository.reapplyAll(ctx, ext.id)
                reload()
                statusText = if (vi) "Đã áp dụng lại $count mod" else "Re-applied $count mod(s)"
            }
            "refresh", "refresh_local" -> scope.launch {
                reload()
                statusText = if (vi) "Đã làm mới (${mods.size} mod)" else "Refreshed (${mods.size} mods)"
            }
            "toggle_all" -> scope.launch {
                val allOn = mods.isNotEmpty() && mods.all { it.enabled }
                ModRepository.setAllEnabled(ctx, ext.id, !allOn)
                reload()
            }
            "enable_selected" -> scope.launch {
                mods.filter { it.folderName in selectedFolders }.forEach {
                    ModRepository.setModEnabled(ctx, ext.id, it, true)
                }
                reload()
            }
            "disable_selected" -> scope.launch {
                mods.filter { it.folderName in selectedFolders }.forEach {
                    ModRepository.setModEnabled(ctx, ext.id, it, false)
                }
                reload()
            }
            "delete_selected", "delete_mod" -> {
                val targets = mods.filter { it.folderName in selectedFolders }
                if (targets.isEmpty()) {
                    Toast.makeText(ctx, if (vi) "Chưa chọn mod nào" else "No mods selected", Toast.LENGTH_SHORT).show()
                } else {
                    showDeleteConfirm = targets
                }
            }
            "playlist" -> showPlaylistDialog = true
            "preset_select" -> showPresetListDialog = true
            "preset_save" -> showPresetSaveDialog = true
            "preset_apply" -> scope.launch {
                val p = selectedPreset
                if (p == null) {
                    Toast.makeText(ctx, if (vi) "Chưa có preset nào" else "No preset selected", Toast.LENGTH_SHORT).show()
                } else {
                    val ch = ModRepository.applyPreset(ctx, ext.id, p)
                    reload()
                    statusText = if (vi) "Đã áp dụng '${p.name}' ($ch thay đổi)" else "Applied '${p.name}' ($ch changes)"
                }
            }
            "preset_delete" -> {
                val p = selectedPreset
                if (p != null) {
                    ModRepository.deletePreset(ctx, ext.id, p.name)
                    scope.launch { reload() }
                }
            }
            "mod_menu_skin" -> {
                val selected = mods.filter { it.folderName in selectedFolders }
                when {
                    selected.size == 1 -> modMenuTarget = selected.first()
                    mods.size == 1 -> modMenuTarget = mods.first()
                    mods.isNotEmpty() -> pickModForAction = "mod_menu_skin"
                    else -> Toast.makeText(ctx, if (vi) "Chưa có mod nào" else "No mods available", Toast.LENGTH_SHORT).show()
                }
            }
            "hash_fix" -> {
                if (mods.isEmpty()) {
                    Toast.makeText(ctx, if (vi) "Chưa có mod nào" else "No mods available", Toast.LENGTH_SHORT).show()
                } else {
                    showHashFixDialog = true
                }
            }
            "mod_fix_tools" -> {
                val selected = mods.filter { it.folderName in selectedFolders }
                modFixTarget = selected.firstOrNull() ?: mods.firstOrNull()
                showModFixDialog = true
            }
            "cleanup_mods" -> {
                showCleanCheckDialog = true
            }
            "check_mod_updates" -> {
                showModUpdatesDialog = true
                scope.launch {
                    modUpdatesLoading = true
                    val updates = runCatching { ModRepository.checkGameBananaUpdates(ctx, ext.id) }.getOrElse { emptyList() }
                    availableUpdates = updates
                    modUpdatesLoading = false
                    statusText = if (vi) "Tìm thấy ${updates.size} mod có bản cập nhật" else "Found ${updates.size} mod update(s)"
                }
            }
            "update_all_mods" -> scope.launch {
                modUpdatesLoading = true
                val updates = availableUpdates.ifEmpty {
                    runCatching { ModRepository.checkGameBananaUpdates(ctx, ext.id) }.getOrElse { emptyList() }
                }
                availableUpdates = updates
                modUpdatesLoading = false
                if (updates.isEmpty()) {
                    Toast.makeText(ctx, if (vi) "Không có bản cập nhật mod nào" else "No mod updates found", Toast.LENGTH_SHORT).show()
                } else {
                    updates.forEach { (m, f) ->
                        YomiDownloadManager.enqueueModDownload(
                            context = ctx,
                            fileName = f.name,
                            url = f.url,
                            modPageUrl = m.sourceUrl,
                            gameId = ext.id,
                            modId = m.sourceModId,
                            sourceKey = "gamebanana"
                        )
                    }
                    statusText = if (vi) "Đã xếp hàng tải ${updates.size} bản cập nhật mod" else "Queued ${updates.size} mod update(s)"
                    Toast.makeText(ctx, statusText, Toast.LENGTH_SHORT).show()
                }
            }
            else -> {
                Toast.makeText(ctx, slot.title(lang), Toast.LENGTH_SHORT).show()
            }
        }
    }

    val accent = parseHexColor(ext.accentHex)
    val characters = remember(mods) {
        mods.map { it.character.trim() }
            .filter { it.isNotEmpty() }
            .distinct()
            .sortedBy { it.lowercase() }
    }
    val customIconFile = remember(ext.id, iconVersion) {
        File(ctx.filesDir, "game_icons/${ext.id}.img").takeIf { it.isFile }
    }

    val filteredMods = remember(mods, query, selectedCharacter, activeModTab, ext.modType) {
        val q = query.trim()
        mods.filter { mod ->
            val matchesQuery = q.isEmpty() ||
                mod.displayName.contains(q, true) ||
                mod.keysSummary.contains(q, true) ||
                mod.groupName.contains(q, true) ||
                mod.character.contains(q, true)
            val matchesChar = selectedCharacter == null ||
                mod.character.equals(selectedCharacter, ignoreCase = true)
            val matchesTab = when (activeModTab) {
                "3dmigoto" -> mod.modTypeTag.equals("3dmigoto", true) || (mod.modTypeTag.isBlank() && mod.iniCount > 0)
                "pak" -> mod.modTypeTag.equals("pak", true) || mod.folderName.endsWith(".pak", true)
                "asset" -> mod.modTypeTag.equals("asset", true) || (mod.modTypeTag.isBlank() && ext.modType.equals("asset", true))
                "skin" -> mod.modTypeTag.equals("skin", true) || mod.character.isNotBlank() || mod.keysSummary.isNotBlank()
                else -> true
            }
            matchesQuery && matchesChar && matchesTab
        }
    }

    LazyColumn(
        modifier = modifier
            .fillMaxSize()
            .padding(horizontal = 12.dp),
        verticalArrangement = Arrangement.spacedBy(8.dp)
    ) {
        // Header card
        item {
            Spacer(Modifier.height(4.dp))
            Surface(
                shape = RoundedCornerShape(16.dp),
                color = MaterialTheme.colorScheme.surface,
                border = BorderStroke(1.dp, accent.copy(alpha = 0.45f)),
                modifier = Modifier.fillMaxWidth()
            ) {
                Row(
                    modifier = Modifier.padding(12.dp),
                    verticalAlignment = Alignment.CenterVertically
                ) {
                    if (customIconFile != null) {
                        AsyncImage(
                            model = customIconFile,
                            contentDescription = ext.nameEn,
                            modifier = Modifier
                                .size(48.dp)
                                .clip(RoundedCornerShape(12.dp)),
                            contentScale = ContentScale.Crop
                        )
                    } else if (ext.iconUrl.isNotBlank()) {
                        AsyncImage(
                            model = ext.iconUrl,
                            contentDescription = ext.nameEn,
                            modifier = Modifier
                                .size(48.dp)
                                .clip(RoundedCornerShape(12.dp)),
                            contentScale = ContentScale.Crop
                        )
                    } else {
                        Box(
                            modifier = Modifier
                                .size(48.dp)
                                .clip(RoundedCornerShape(12.dp))
                                .background(accent),
                            contentAlignment = Alignment.Center
                        ) {
                            Text(
                                text = ext.id.uppercase().take(3),
                                color = androidx.compose.ui.graphics.Color.White,
                                fontWeight = FontWeight.Bold
                            )
                        }
                    }
                    Spacer(Modifier.width(12.dp))
                    Column(modifier = Modifier.weight(1f)) {
                        Text(
                            text = if (vi) ext.nameVi else ext.nameEn,
                            style = MaterialTheme.typography.titleMedium,
                            fontWeight = FontWeight.Bold
                        )
                        Text(
                            text = "v${ext.version} • ${ext.modType.uppercase()} • ${mods.size} mod",
                            style = MaterialTheme.typography.bodySmall,
                            color = MaterialTheme.colorScheme.onSurfaceVariant
                        )
                        val note = if (vi) ext.contentNoteVi else ext.contentNoteEn
                        if (note.isNotBlank()) {
                            Text(
                                text = note,
                                style = MaterialTheme.typography.labelSmall,
                                color = accent
                            )
                        }
                    }
                    Button(
                        onClick = { importArchiveLauncher.launch(arrayOf("*/*")) },
                        shape = RoundedCornerShape(12.dp)
                    ) {
                        Text(if (vi) "Nhập" else "Import")
                    }
                }
            }
        }

        if (ext.singlePlayerOnly) {
            item {
                Surface(
                    shape = RoundedCornerShape(12.dp),
                    color = MaterialTheme.colorScheme.errorContainer.copy(alpha = 0.7f),
                    modifier = Modifier.fillMaxWidth()
                ) {
                    Text(
                        text = if (vi) "Lưu ý: Chỉ dùng mod ở chế độ chơi đơn / ngoại tuyến." else "Note: Use mods in single-player / offline mode only.",
                        style = MaterialTheme.typography.labelMedium,
                        modifier = Modifier.padding(10.dp)
                    )
                }
            }
        }

        // 7-group Menu Mods (51 exact slots matching Windows, 35/51 Android)
        item {
            Column(verticalArrangement = Arrangement.spacedBy(6.dp)) {
                val activeCount = MenuModsCatalog.supportedCount()
                val totalCount = MenuModsCatalog.allSlots().size
                Text(
                    text = if (vi) "Menu Mods (7 nhóm · $activeCount/$totalCount khả dụng)" else "Menu Mods (7 groups · $activeCount/$totalCount active)",
                    style = MaterialTheme.typography.labelLarge,
                    fontWeight = FontWeight.SemiBold
                )
                Row(
                    modifier = Modifier
                        .fillMaxWidth()
                        .horizontalScroll(rememberScrollState()),
                    horizontalArrangement = Arrangement.spacedBy(6.dp)
                ) {
                    MenuModsCatalog.groups.forEach { grp ->
                        FilterChip(
                            selected = openGroup == grp.index,
                            onClick = { openGroup = if (openGroup == grp.index) -1 else grp.index },
                            label = { Text("${grp.title(lang)} (${grp.items.size})") },
                            shape = RoundedCornerShape(12.dp)
                        )
                    }
                }

                val expandedGrp = MenuModsCatalog.groups.firstOrNull { it.index == openGroup }
                if (expandedGrp != null) {
                    Surface(
                        shape = RoundedCornerShape(14.dp),
                        color = MaterialTheme.colorScheme.surfaceVariant.copy(alpha = 0.55f),
                        modifier = Modifier.fillMaxWidth()
                    ) {
                        FlowRow(
                            modifier = Modifier.padding(8.dp),
                            horizontalArrangement = Arrangement.spacedBy(6.dp),
                            verticalArrangement = Arrangement.spacedBy(6.dp)
                        ) {
                            expandedGrp.items.forEach { slot ->
                                val enabled = slot.androidSupported
                                val isActiveTab = (slot.id == "tab_$activeModTab")
                                Surface(
                                    shape = RoundedCornerShape(10.dp),
                                    color = when {
                                        isActiveTab -> accent.copy(alpha = 0.22f)
                                        enabled -> MaterialTheme.colorScheme.surface
                                        else -> MaterialTheme.colorScheme.surface.copy(alpha = 0.5f)
                                    },
                                    border = BorderStroke(
                                        1.dp,
                                        when {
                                            isActiveTab -> accent
                                            enabled -> MaterialTheme.colorScheme.outline
                                            else -> MaterialTheme.colorScheme.outline.copy(alpha = 0.35f)
                                        }
                                    ),
                                    modifier = Modifier
                                        .alpha(if (enabled) 1f else 0.45f)
                                        .clickable { handleSlotAction(slot) }
                                ) {
                                    Column(modifier = Modifier.padding(horizontal = 10.dp, vertical = 6.dp)) {
                                        Text(
                                            text = slot.title(lang),
                                            style = MaterialTheme.typography.labelMedium,
                                            fontWeight = FontWeight.Medium
                                        )
                                        if (!enabled) {
                                            Text(
                                                text = if (vi) "Chỉ có trên Windows" else "Windows only",
                                                style = MaterialTheme.typography.labelSmall,
                                                color = MaterialTheme.colorScheme.onSurfaceVariant
                                            )
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }

        // Search filter + Master toggle + Batch actions + Character/Tab filter chips
        item {
            Row(
                verticalAlignment = Alignment.CenterVertically,
                horizontalArrangement = Arrangement.spacedBy(8.dp),
                modifier = Modifier.fillMaxWidth()
            ) {
                OutlinedTextField(
                    value = query,
                    onValueChange = { query = it },
                    modifier = Modifier
                        .weight(1f)
                        .focusRequester(filterFocusRequester),
                    singleLine = true,
                    shape = RoundedCornerShape(14.dp),
                    leadingIcon = { Icon(Icons.Filled.Search, contentDescription = null) },
                    placeholder = {
                        Text(
                            if (vi) "Tìm mod theo tên, nhóm, phím..." else "Filter by name, group, keys...",
                            maxLines = 1,
                            overflow = TextOverflow.Ellipsis
                        )
                    }
                )
                Column(horizontalAlignment = Alignment.CenterHorizontally) {
                    val allEnabled = mods.isNotEmpty() && mods.all { it.enabled }
                    Switch(
                        checked = allEnabled,
                        onCheckedChange = { want ->
                            scope.launch {
                                ModRepository.setAllEnabled(ctx, ext.id, want)
                                reload()
                            }
                        },
                        enabled = mods.isNotEmpty()
                    )
                    Text(
                        text = if (vi) "Tất cả" else "All",
                        style = MaterialTheme.typography.labelSmall
                    )
                }
            }

            if (activeModTab != "all") {
                Row(
                    modifier = Modifier
                        .fillMaxWidth()
                        .padding(top = 6.dp),
                    horizontalArrangement = Arrangement.spacedBy(6.dp),
                    verticalAlignment = Alignment.CenterVertically
                ) {
                    Text(
                        text = if (vi) "Đang lọc loại:" else "Type filter:",
                        style = MaterialTheme.typography.labelSmall,
                        color = MaterialTheme.colorScheme.onSurfaceVariant
                    )
                    FilterChip(
                        selected = true,
                        onClick = { activeModTab = "all" },
                        label = { Text("${activeModTab.uppercase()} ✕") },
                        shape = RoundedCornerShape(10.dp)
                    )
                }
            }

            if (characters.isNotEmpty()) {
                Row(
                    modifier = Modifier
                        .fillMaxWidth()
                        .padding(top = 6.dp)
                        .horizontalScroll(rememberScrollState()),
                    horizontalArrangement = Arrangement.spacedBy(6.dp)
                ) {
                    FilterChip(
                        selected = selectedCharacter == null,
                        onClick = { selectedCharacter = null },
                        label = { Text(if (vi) "Tất cả nhân vật" else "All characters") },
                        shape = RoundedCornerShape(10.dp)
                    )
                    characters.forEach { charName ->
                        FilterChip(
                            selected = selectedCharacter == charName,
                            onClick = {
                                selectedCharacter = if (selectedCharacter == charName) null else charName
                            },
                            label = { Text(charName) },
                            shape = RoundedCornerShape(10.dp)
                        )
                    }
                }
            }

            if (statusText.isNotBlank()) {
                Text(
                    text = statusText,
                    style = MaterialTheme.typography.labelSmall,
                    color = accent,
                    modifier = Modifier.padding(top = 4.dp)
                )
            }
            if (selectedFolders.isNotEmpty()) {
                Row(
                    modifier = Modifier
                        .fillMaxWidth()
                        .padding(top = 6.dp),
                    horizontalArrangement = Arrangement.spacedBy(6.dp)
                ) {
                    OutlinedButton(
                        onClick = { handleSlotAction(MenuModsCatalog.allSlots().first { it.id == "enable_selected" }) },
                        shape = RoundedCornerShape(10.dp)
                    ) { Text(if (vi) "Bật (${selectedFolders.size})" else "Enable (${selectedFolders.size})") }
                    OutlinedButton(
                        onClick = { handleSlotAction(MenuModsCatalog.allSlots().first { it.id == "disable_selected" }) },
                        shape = RoundedCornerShape(10.dp)
                    ) { Text(if (vi) "Tắt" else "Disable") }
                    OutlinedButton(
                        onClick = { handleSlotAction(MenuModsCatalog.allSlots().first { it.id == "delete_selected" }) },
                        shape = RoundedCornerShape(10.dp)
                    ) { Text(if (vi) "Xoá" else "Delete") }
                }
            }
        }

        if (filteredMods.isEmpty()) {
            item {
                Surface(
                    shape = RoundedCornerShape(14.dp),
                    color = MaterialTheme.colorScheme.surfaceVariant.copy(alpha = 0.4f),
                    modifier = Modifier.fillMaxWidth()
                ) {
                    Column(
                        modifier = Modifier.padding(24.dp),
                        horizontalAlignment = Alignment.CenterHorizontally
                    ) {
                        Text(
                            text = if (vi) "Chưa có mod nào khớp bộ lọc" else "No mods match current filter",
                            style = MaterialTheme.typography.bodyMedium,
                            fontWeight = FontWeight.Medium
                        )
                        Spacer(Modifier.height(8.dp))
                        Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                            Button(
                                onClick = { importArchiveLauncher.launch(arrayOf("*/*")) },
                                shape = RoundedCornerShape(12.dp)
                            ) {
                                Text(if (vi) "Nhập .zip/.7z/.rar" else "Import archive")
                            }
                            OutlinedButton(
                                onClick = onOpenSearchForGame,
                                shape = RoundedCornerShape(12.dp)
                            ) {
                                Text(if (vi) "Tìm mod" else "Search mods")
                            }
                        }
                    }
                }
            }
        } else {
            items(filteredMods, key = { it.folderName }) { mod ->
                val isSelected = mod.folderName in selectedFolders
                Surface(
                    shape = RoundedCornerShape(14.dp),
                    color = MaterialTheme.colorScheme.surface,
                    border = BorderStroke(
                        1.dp,
                        if (isSelected) accent else MaterialTheme.colorScheme.outline.copy(alpha = 0.5f)
                    ),
                    modifier = Modifier.fillMaxWidth()
                ) {
                    Row(
                        modifier = Modifier.padding(10.dp),
                        verticalAlignment = Alignment.CenterVertically
                    ) {
                        Checkbox(
                            checked = isSelected,
                            onCheckedChange = { chk ->
                                selectedFolders = if (chk) selectedFolders + mod.folderName else selectedFolders - mod.folderName
                            }
                        )
                        val previewList = remember(mod.folderName, mod.previewPaths, mod.previewPath) {
                            mod.previewPaths.ifEmpty { listOfNotNull(mod.previewPath) }
                        }
                        var previewIdx by remember(mod.folderName, previewList) { mutableIntStateOf(0) }
                        val safePreviewIdx = if (previewList.isEmpty()) 0 else previewIdx.coerceIn(0, previewList.lastIndex)
                        if (previewList.isNotEmpty()) {
                            Column(
                                horizontalAlignment = Alignment.CenterHorizontally,
                                verticalArrangement = Arrangement.spacedBy(2.dp)
                            ) {
                                AsyncImage(
                                    model = File(previewList[safePreviewIdx]),
                                    contentDescription = mod.displayName,
                                    modifier = Modifier
                                        .size(52.dp)
                                        .clip(RoundedCornerShape(10.dp))
                                        .clickable { previewViewerTarget = mod to safePreviewIdx },
                                    contentScale = ContentScale.Crop
                                )
                                if (previewList.size > 1) {
                                    Row(
                                        verticalAlignment = Alignment.CenterVertically,
                                        horizontalArrangement = Arrangement.spacedBy(4.dp)
                                    ) {
                                        Text(
                                            text = "<",
                                            style = MaterialTheme.typography.labelSmall,
                                            fontWeight = FontWeight.Bold,
                                            color = accent,
                                            modifier = Modifier
                                                .clickable {
                                                    previewIdx = if (safePreviewIdx > 0) safePreviewIdx - 1 else previewList.lastIndex
                                                }
                                                .padding(horizontal = 4.dp, vertical = 1.dp)
                                        )
                                        Text(
                                            text = "${safePreviewIdx + 1}/${previewList.size}",
                                            style = MaterialTheme.typography.labelSmall,
                                            color = MaterialTheme.colorScheme.onSurfaceVariant
                                        )
                                        Text(
                                            text = ">",
                                            style = MaterialTheme.typography.labelSmall,
                                            fontWeight = FontWeight.Bold,
                                            color = accent,
                                            modifier = Modifier
                                                .clickable {
                                                    previewIdx = if (safePreviewIdx < previewList.lastIndex) safePreviewIdx + 1 else 0
                                                }
                                                .padding(horizontal = 4.dp, vertical = 1.dp)
                                        )
                                    }
                                }
                            }
                            Spacer(Modifier.width(10.dp))
                        }
                        Column(modifier = Modifier.weight(1f)) {
                            Text(
                                text = mod.displayName,
                                style = MaterialTheme.typography.bodyMedium,
                                fontWeight = FontWeight.SemiBold,
                                maxLines = 1,
                                overflow = TextOverflow.Ellipsis
                            )
                            val meta = buildString {
                                if (mod.character.isNotBlank()) append("${mod.character} · ")
                                append("${mod.iniCount} INI · ${mod.fileCount} files · ${formatBytes(mod.sizeBytes)}")
                                if (mod.keysSummary.isNotBlank()) append(" · [${mod.keysSummary}]")
                            }
                            Text(
                                text = meta,
                                style = MaterialTheme.typography.labelSmall,
                                color = MaterialTheme.colorScheme.onSurfaceVariant,
                                maxLines = 1,
                                overflow = TextOverflow.Ellipsis
                            )
                            if (mod.sourceUrl.isNotBlank()) {
                                Text(
                                    text = mod.sourceUrl,
                                    style = MaterialTheme.typography.labelSmall,
                                    color = accent,
                                    maxLines = 1,
                                    overflow = TextOverflow.Ellipsis
                                )
                            }
                        }
                        IconButton(onClick = {
                            scope.launch {
                                ModRepository.exportModToZip(ctx, mod).onSuccess { zipFile ->
                                    val uri = FileProvider.getUriForFile(ctx, "${ctx.packageName}.fileprovider", zipFile)
                                    val send = Intent(Intent.ACTION_SEND).apply {
                                        type = "application/zip"
                                        putExtra(Intent.EXTRA_STREAM, uri)
                                        addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION)
                                    }
                                    ctx.startActivity(Intent.createChooser(send, mod.displayName))
                                }.onFailure {
                                    Toast.makeText(ctx, it.message ?: "Export error", Toast.LENGTH_SHORT).show()
                                }
                            }
                        }) {
                            Icon(Icons.Filled.Share, contentDescription = "Share/Export")
                        }
                        Switch(
                            checked = mod.enabled,
                            onCheckedChange = { enable ->
                                scope.launch {
                                    ModRepository.setModEnabled(ctx, ext.id, mod, enable)
                                    reload()
                                }
                            }
                        )
                        IconButton(onClick = { showDeleteConfirm = listOf(mod) }) {
                            Icon(Icons.Filled.Delete, contentDescription = "Delete")
                        }
                    }
                }
            }
        }

        item { Spacer(Modifier.height(84.dp)) }
    }

    // --- Dialogs ---

    if (showPresetSaveDialog) {
        var presetName by remember { mutableStateOf("") }
        AlertDialog(
            onDismissRequest = { showPresetSaveDialog = false },
            title = { Text(if (vi) "Lưu preset mới" else "Save new preset") },
            text = {
                OutlinedTextField(
                    value = presetName,
                    onValueChange = { presetName = it },
                    singleLine = true,
                    shape = RoundedCornerShape(12.dp),
                    placeholder = { Text(if (vi) "Tên preset..." else "Preset name...") }
                )
            },
            confirmButton = {
                Button(onClick = {
                    val n = presetName.trim()
                    if (n.isNotEmpty()) {
                        scope.launch {
                            val saved = ModRepository.savePreset(ctx, ext.id, n)
                            selectedPreset = saved
                            reload()
                            showPresetSaveDialog = false
                        }
                    }
                }) { Text(if (vi) "Lưu" else "Save") }
            },
            dismissButton = {
                TextButton(onClick = { showPresetSaveDialog = false }) { Text(if (vi) "Huỷ" else "Cancel") }
            }
        )
    }

    if (showPresetListDialog) {
        AlertDialog(
            onDismissRequest = { showPresetListDialog = false },
            title = { Text(if (vi) "Chọn Preset" else "Select Preset") },
            text = {
                if (presets.isEmpty()) {
                    Text(if (vi) "Chưa có preset nào." else "No presets saved yet.")
                } else {
                    Column(verticalArrangement = Arrangement.spacedBy(6.dp)) {
                        presets.forEach { p ->
                            Surface(
                                shape = RoundedCornerShape(10.dp),
                                color = if (selectedPreset?.name == p.name) MaterialTheme.colorScheme.primaryContainer else MaterialTheme.colorScheme.surfaceVariant,
                                modifier = Modifier
                                    .fillMaxWidth()
                                    .clickable {
                                        selectedPreset = p
                                        showPresetListDialog = false
                                    }
                            ) {
                                Text(
                                    text = "${p.name} (${p.modNames.size} mod)",
                                    modifier = Modifier.padding(12.dp)
                                )
                            }
                        }
                    }
                }
            },
            confirmButton = {
                TextButton(onClick = { showPresetListDialog = false }) { Text(if (vi) "Đóng" else "Close") }
            }
        )
    }

    if (showPlaylistDialog) {
        var plName by remember { mutableStateOf("Playlist_${System.currentTimeMillis() / 1000}") }
        val playlists = remember(showPlaylistDialog) { ModRepository.listPlaylists(ctx, ext.id) }
        AlertDialog(
            onDismissRequest = { showPlaylistDialog = false },
            title = { Text("Playlist (.yomiplaylist.json)") },
            text = {
                Column(verticalArrangement = Arrangement.spacedBy(8.dp)) {
                    OutlinedTextField(
                        value = plName,
                        onValueChange = { plName = it },
                        singleLine = true,
                        shape = RoundedCornerShape(12.dp),
                        label = { Text(if (vi) "Tên playlist mới" else "New playlist name") }
                    )
                    Button(
                        onClick = {
                            scope.launch {
                                val f = ModRepository.exportPlaylistJson(ctx, ext.id, plName)
                                statusText = if (vi) "Đã lưu playlist ${f.name}" else "Saved playlist ${f.name}"
                                showPlaylistDialog = false
                            }
                        },
                        shape = RoundedCornerShape(10.dp)
                    ) { Text(if (vi) "Lưu playlist hiện tại" else "Save current playlist") }

                    if (playlists.isNotEmpty()) {
                        Text(if (vi) "Playlist đã lưu:" else "Saved playlists:", fontWeight = FontWeight.SemiBold)
                        playlists.forEach { pf ->
                            OutlinedButton(
                                onClick = {
                                    scope.launch {
                                        val (ch, missing) = ModRepository.applyPlaylist(ctx, ext.id, pf)
                                        reload()
                                        statusText = if (vi) "Nạp ${pf.name}: $ch đổi, thiếu ${missing.size}" else "Loaded ${pf.name}: $ch changed, ${missing.size} missing"
                                        showPlaylistDialog = false
                                    }
                                },
                                shape = RoundedCornerShape(10.dp)
                            ) { Text(pf.name) }
                        }
                    }
                }
            },
            confirmButton = {
                TextButton(onClick = { showPlaylistDialog = false }) { Text(if (vi) "Đóng" else "Close") }
            }
        )
    }

    showDeleteConfirm?.let { targets ->
        AlertDialog(
            onDismissRequest = { showDeleteConfirm = null },
            title = { Text(if (vi) "Xác nhận xoá mod" else "Confirm delete") },
            text = {
                Text(
                    if (vi) "Xoá ${targets.size} mod đã chọn khỏi bộ nhớ?" else "Delete ${targets.size} selected mod(s)?"
                )
            },
            confirmButton = {
                Button(onClick = {
                    scope.launch {
                        targets.forEach { ModRepository.deleteMod(ctx, ext.id, it) }
                        selectedFolders = emptySet()
                        showDeleteConfirm = null
                        reload()
                    }
                }) { Text(if (vi) "Xoá" else "Delete") }
            },
            dismissButton = {
                TextButton(onClick = { showDeleteConfirm = null }) { Text(if (vi) "Huỷ" else "Cancel") }
            }
        )
    }

    if (showFolderInfoDialog) {
        val dir = ModRepository.getGameModsDir(ctx, ext.id)
        val safUri = prefs.storageTreeUri
        AlertDialog(
            onDismissRequest = { showFolderInfoDialog = false },
            title = { Text(if (vi) "Thư mục Mods (${ext.id})" else "Mods Folder (${ext.id})") },
            text = {
                Column(verticalArrangement = Arrangement.spacedBy(6.dp)) {
                    Text(if (vi) "Đường dẫn nội bộ:" else "Internal path:", fontWeight = FontWeight.SemiBold)
                    Text(dir.absolutePath, style = MaterialTheme.typography.bodySmall)
                    if (!safUri.isNullOrBlank()) {
                        Text("SAF URI:", fontWeight = FontWeight.SemiBold)
                        Text(safUri, style = MaterialTheme.typography.bodySmall)
                    }
                    Text(
                        if (vi) "Mẹo: Dùng nút Chia sẻ trên từng mod để xuất file .zip chép sang máy tính."
                        else "Tip: Use the Share button on any mod to export a .zip file for your PC.",
                        style = MaterialTheme.typography.labelSmall
                    )
                }
            },
            confirmButton = {
                TextButton(onClick = { showFolderInfoDialog = false }) { Text("OK") }
            }
        )
    }

    if (showGameToolsDialog) {
        val catalogTools = remember(ext.id, catalogSnap) { CatalogRepository.toolsForGame(ext.id) }
        AlertDialog(
            onDismissRequest = { showGameToolsDialog = false },
            title = { Text(if (vi) "Công cụ (${ext.id.uppercase()})" else "Game Tools (${ext.id.uppercase()})") },
            text = {
                Column(
                    modifier = Modifier
                        .heightIn(max = 360.dp)
                        .verticalScroll(rememberScrollState()),
                    verticalArrangement = Arrangement.spacedBy(8.dp)
                ) {
                    if (ext.toolLinks.isEmpty() && catalogTools.isEmpty()) {
                        Text(if (vi) "Chưa có công cụ nào cho game này." else "No tools configured for this game.")
                    } else {
                        ext.toolLinks.forEach { link ->
                            Surface(
                                shape = RoundedCornerShape(10.dp),
                                color = MaterialTheme.colorScheme.surfaceVariant.copy(alpha = 0.55f),
                                modifier = Modifier
                                    .fillMaxWidth()
                                    .clickable { openUrlInBrowser(link.url) }
                            ) {
                                Column(modifier = Modifier.padding(10.dp)) {
                                    Text(link.name, fontWeight = FontWeight.SemiBold, style = MaterialTheme.typography.bodySmall)
                                    Text(link.url, style = MaterialTheme.typography.labelSmall, color = accent, maxLines = 1, overflow = TextOverflow.Ellipsis)
                                }
                            }
                        }
                        catalogTools.forEach { t ->
                            Surface(
                                shape = RoundedCornerShape(10.dp),
                                color = MaterialTheme.colorScheme.surfaceVariant.copy(alpha = 0.55f),
                                modifier = Modifier
                                    .fillMaxWidth()
                                    .clickable { openUrlInBrowser(t.source.ifBlank { t.url }) }
                            ) {
                                Column(modifier = Modifier.padding(10.dp)) {
                                    Text(if (vi) t.nameVi else t.nameEn, fontWeight = FontWeight.SemiBold, style = MaterialTheme.typography.bodySmall)
                                    Text("${t.author} · ${t.license}", style = MaterialTheme.typography.labelSmall, color = MaterialTheme.colorScheme.primary)
                                    val note = if (vi) t.noteVi else t.noteEn
                                    if (note.isNotBlank()) Text(note, style = MaterialTheme.typography.labelSmall)
                                }
                            }
                        }
                    }
                }
            },
            confirmButton = {
                TextButton(onClick = { showGameToolsDialog = false }) { Text(if (vi) "Đóng" else "Close") }
            }
        )
    }

    if (showImporterDialog) {
        val imp = remember(ext.id, ext.importer, catalogSnap) {
            CatalogRepository.importerFor(ext.importer.ifBlank { ext.id })
        }
        val importerDir = remember(ext.id) { File(ctx.filesDir, "YomiMods/${ext.id}/Importer") }
        AlertDialog(
            onDismissRequest = { if (!importerBusy) showImporterDialog = false },
            title = { Text(if (vi) "Cài/Cập nhật Model Importer" else "Install/Update Model Importer") },
            text = {
                Column(verticalArrangement = Arrangement.spacedBy(8.dp)) {
                    if (imp == null) {
                        Text(
                            if (vi) "Game '${ext.id}' chưa có gói Model Importer trong danh mục."
                            else "No Model Importer entry found for '${ext.id}'."
                        )
                    } else {
                        Text("${imp.name} (${imp.id})", fontWeight = FontWeight.SemiBold)
                        Text(
                            "${imp.pkg.owner}/${imp.pkg.repo} · ${imp.license}",
                            style = MaterialTheme.typography.labelSmall,
                            color = MaterialTheme.colorScheme.onSurfaceVariant
                        )
                        Text(
                            if (vi) "Thư mục đích: ${importerDir.absolutePath}" else "Target: ${importerDir.absolutePath}",
                            style = MaterialTheme.typography.labelSmall
                        )
                        if (importerBusy) {
                            Row(verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                                CircularProgressIndicator(modifier = Modifier.size(20.dp), strokeWidth = 2.dp)
                                Text(if (vi) "Đang tải & giải nén..." else "Downloading & extracting...", style = MaterialTheme.typography.bodySmall)
                            }
                        }
                        if (importerStatus.isNotBlank()) {
                            Text(importerStatus, style = MaterialTheme.typography.labelSmall, color = accent)
                        }
                    }
                }
            },
            confirmButton = {
                if (imp != null) {
                    Button(
                        enabled = !importerBusy,
                        onClick = {
                            scope.launch {
                                importerBusy = true
                                importerStatus = if (vi) "Đang kiểm tra phát hành mới nhất..." else "Fetching latest release..."
                                val res = withContext(Dispatchers.IO) {
                                    runCatching {
                                        val apiUrl = "https://api.github.com/repos/${imp.pkg.owner}/${imp.pkg.repo}/releases/latest"
                                        val releaseJson = JSONObject(HttpClientProvider.getText(apiUrl))
                                        val tag = releaseJson.optString("tag_name")
                                        val assets = releaseJson.optJSONArray("assets")
                                            ?: throw IllegalStateException("No release assets found")
                                        var assetUrl = ""
                                        var assetName = ""
                                        for (i in 0 until assets.length()) {
                                            val a = assets.optJSONObject(i) ?: continue
                                            val n = a.optString("name")
                                            if (n.endsWith(".zip", true) && (imp.pkg.asset.isBlank() || n.contains(imp.pkg.asset, true))) {
                                                assetUrl = a.optString("browser_download_url")
                                                assetName = n
                                                break
                                            }
                                        }
                                        if (assetUrl.isBlank()) {
                                            for (i in 0 until assets.length()) {
                                                val a = assets.optJSONObject(i) ?: continue
                                                val n = a.optString("name")
                                                if (n.endsWith(".zip", true)) {
                                                    assetUrl = a.optString("browser_download_url")
                                                    assetName = n
                                                    break
                                                }
                                            }
                                        }
                                        require(assetUrl.isNotBlank()) { "No .zip asset in latest release" }
                                        val tmpZip = File(ctx.cacheDir, "importer_${ext.id}_${System.currentTimeMillis()}.zip")
                                        try {
                                            val req = Request.Builder()
                                                .url(assetUrl)
                                                .header("User-Agent", HttpClientProvider.userAgent)
                                                .build()
                                            HttpClientProvider.client.newCall(req).execute().use { resp ->
                                                if (!resp.isSuccessful) throw IllegalStateException("HTTP ${resp.code}")
                                                val body = resp.body ?: throw IllegalStateException("Empty body")
                                                FileOutputStream(tmpZip).use { fos ->
                                                    body.byteStream().use { ins -> ins.copyTo(fos, 32768) }
                                                }
                                            }
                                            importerDir.mkdirs()
                                            val count = ArchiveExtractor.extract(tmpZip, importerDir)
                                            "$assetName ($tag) · $count files"
                                        } finally {
                                            tmpZip.delete()
                                        }
                                    }
                                }
                                importerBusy = false
                                res.onSuccess { info ->
                                    importerStatus = if (vi) "Đã cài xong: $info" else "Installed: $info"
                                    statusText = importerStatus
                                }.onFailure { err ->
                                    importerStatus = err.message ?: "Error"
                                }
                            }
                        }
                    ) { Text(if (vi) "Tải & Cài đặt" else "Download & Install") }
                }
            },
            dismissButton = {
                TextButton(enabled = !importerBusy, onClick = { showImporterDialog = false }) {
                    Text(if (vi) "Đóng" else "Close")
                }
            }
        )
    }

    pickModForAction?.let { actionId ->
        AlertDialog(
            onDismissRequest = { pickModForAction = null },
            title = { Text(if (vi) "Chọn mod" else "Select a mod") },
            text = {
                Column(
                    modifier = Modifier
                        .heightIn(max = 320.dp)
                        .verticalScroll(rememberScrollState()),
                    verticalArrangement = Arrangement.spacedBy(6.dp)
                ) {
                    mods.forEach { m ->
                        Surface(
                            shape = RoundedCornerShape(10.dp),
                            color = MaterialTheme.colorScheme.surfaceVariant.copy(alpha = 0.6f),
                            modifier = Modifier
                                .fillMaxWidth()
                                .clickable {
                                    pickModForAction = null
                                    if (actionId == "mod_menu_skin") modMenuTarget = m
                                }
                        ) {
                            Text(m.displayName, modifier = Modifier.padding(10.dp), style = MaterialTheme.typography.bodySmall)
                        }
                    }
                }
            },
            confirmButton = {
                TextButton(onClick = { pickModForAction = null }) { Text(if (vi) "Huỷ" else "Cancel") }
            }
        )
    }

    modMenuTarget?.let { target ->
        var binds by remember(target.path) { mutableStateOf<List<ModKeyBind>>(emptyList()) }
        var loadingBinds by remember(target.path) { mutableStateOf(true) }
        var menuMsg by remember(target.path) { mutableStateOf("") }

        LaunchedEffect(target.path) {
            loadingBinds = true
            binds = withContext(Dispatchers.IO) { ModIniTools.readKeyBinds(File(target.path)) }
            loadingBinds = false
        }

        AlertDialog(
            onDismissRequest = { modMenuTarget = null },
            title = { Text("Mod Menu: ${target.displayName}") },
            text = {
                Column(
                    modifier = Modifier
                        .heightIn(max = 380.dp)
                        .verticalScroll(rememberScrollState()),
                    verticalArrangement = Arrangement.spacedBy(8.dp)
                ) {
                    if (loadingBinds) {
                        CircularProgressIndicator(modifier = Modifier.size(24.dp))
                    } else if (binds.isEmpty()) {
                        Text(
                            if (vi) "Không tìm thấy phím tắt ([Key*] với biến $) trong mod này."
                            else "No editable [Key*] sections with $ variables found."
                        )
                    } else {
                        binds.forEach { b ->
                            var keyInput by remember(b) { mutableStateOf(b.currentKey) }
                            var defInput by remember(b) { mutableStateOf(b.defaultVal) }
                            Surface(
                                shape = RoundedCornerShape(10.dp),
                                color = MaterialTheme.colorScheme.surfaceVariant.copy(alpha = 0.5f),
                                modifier = Modifier.fillMaxWidth()
                            ) {
                                Column(modifier = Modifier.padding(8.dp), verticalArrangement = Arrangement.spacedBy(4.dp)) {
                                    Text("[${b.section}] · ${b.varName}", fontWeight = FontWeight.SemiBold, style = MaterialTheme.typography.bodySmall)
                                    Text(File(b.filePath).name, style = MaterialTheme.typography.labelSmall, color = MaterialTheme.colorScheme.onSurfaceVariant)
                                    OutlinedTextField(
                                        value = keyInput,
                                        onValueChange = { keyInput = it },
                                        singleLine = true,
                                        label = { Text(if (vi) "Phím (key)" else "Key") },
                                        modifier = Modifier.fillMaxWidth()
                                    )
                                    OutlinedTextField(
                                        value = defInput,
                                        onValueChange = { defInput = it },
                                        singleLine = true,
                                        label = { Text(if (vi) "Mặc định ([Constants])" else "Default ([Constants])") },
                                        modifier = Modifier.fillMaxWidth()
                                    )
                                    Button(
                                        onClick = {
                                            scope.launch {
                                                val ok = withContext(Dispatchers.IO) {
                                                    ModIniTools.writeKeyBind(b, keyInput, defInput)
                                                }
                                                if (ok) {
                                                    binds = withContext(Dispatchers.IO) { ModIniTools.readKeyBinds(File(target.path)) }
                                                    reload()
                                                    menuMsg = if (vi) "Đã lưu [${b.section}] (sao lưu .yomi.bak)" else "Saved [${b.section}] (.yomi.bak created)"
                                                } else {
                                                    menuMsg = if (vi) "Lỗi ghi tệp .ini hoặc phím không hợp lệ" else "Failed to write .ini or invalid key"
                                                }
                                            }
                                        },
                                        shape = RoundedCornerShape(8.dp)
                                    ) { Text(if (vi) "Lưu" else "Save") }
                                }
                            }
                        }
                    }
                    if (menuMsg.isNotBlank()) {
                        Text(menuMsg, style = MaterialTheme.typography.labelSmall, color = accent)
                    }
                }
            },
            confirmButton = {
                OutlinedButton(onClick = {
                    scope.launch {
                        val restored = withContext(Dispatchers.IO) { ModIniTools.restoreIniBackups(File(target.path)) }
                        binds = withContext(Dispatchers.IO) { ModIniTools.readKeyBinds(File(target.path)) }
                        reload()
                        menuMsg = if (vi) "Đã khôi phục $restored tệp .yomi.bak" else "Restored $restored .yomi.bak file(s)"
                    }
                }) { Text(if (vi) "Khôi phục .bak" else "Restore .bak") }
            },
            dismissButton = {
                TextButton(onClick = { modMenuTarget = null }) { Text(if (vi) "Đóng" else "Close") }
            }
        )
    }

    if (showHashFixDialog) {
        val targetMods = remember(mods, selectedFolders) {
            mods.filter { it.folderName in selectedFolders }.ifEmpty { mods }
        }
        val isGi = ext.id.equals("gi", ignoreCase = true)
        var storeRules by remember(ext.id, ext.hashFixes) { mutableStateOf(ext.hashFixes) }
        var gi41Ready by remember(ext.id) { mutableStateOf(false) }
        var gi72Ready by remember(ext.id) { mutableStateOf(false) }
        var fixMode by remember(ext.id) { mutableStateOf("csv") }
        var hashFixResult by remember { mutableStateOf("") }
        var giFixBusy by remember { mutableStateOf(false) }

        LaunchedEffect(ext.id, ext.hashFixes, showHashFixDialog) {
            withContext(Dispatchers.IO) {
                storeRules = ModIniTools.loadRulesFromExtensionStore(ext.id, ext.hashFixes)
                if (isGi) {
                    gi41Ready = GiModFixer.isGi41Available()
                    gi72Ready = GiModFixer.isGi72Available()
                }
            }
        }

        val activeRules = remember(storeRules, customHashFixes) {
            if (customHashFixes.isEmpty()) {
                storeRules
            } else {
                val merged = LinkedHashMap<String, ExtHashFix>()
                for (r in customHashFixes + storeRules) {
                    val key = "${r.oldHash.trim().lowercase()}->${r.newHash.trim().lowercase()}"
                    if (!merged.containsKey(key)) merged[key] = r
                }
                merged.values.toList()
            }
        }

        fun runGiBatch(useGi72: Boolean, dryRun: Boolean) {
            if (giFixBusy) return
            giFixBusy = true
            scope.launch {
                val reports = withContext(Dispatchers.IO) {
                    targetMods.map { m ->
                        val dir = File(m.path)
                        val rep = if (useGi72) GiModFixer.runGi72(dir, dryRun = dryRun) else GiModFixer.runGi41(dir, dryRun = dryRun)
                        m.displayName to rep
                    }
                }
                if (!dryRun) reload()
                val summary = formatGiFixSummary(reports, dryRun = dryRun, vi = vi)
                hashFixResult = summary
                if (!dryRun) {
                    val totalChanged = reports.sumOf { it.second.filesChanged }
                    val totalChanges = reports.sumOf { it.second.changes.size }
                    val label = if (useGi72) "GI 7.2" else "GI 4.1"
                    statusText = if (vi) "$label: $totalChanges thay đổi trong $totalChanged tệp" else "$label: $totalChanges change(s) in $totalChanged file(s)"
                }
                giFixBusy = false
            }
        }

        AlertDialog(
            onDismissRequest = { if (!giFixBusy) showHashFixDialog = false },
            title = { Text(if (vi) "Sửa skin sau cập nhật game" else "Fix skin after game update") },
            text = {
                Column(
                    modifier = Modifier
                        .heightIn(max = 420.dp)
                        .verticalScroll(rememberScrollState()),
                    verticalArrangement = Arrangement.spacedBy(8.dp)
                ) {
                    if (isGi) {
                        Row(
                            modifier = Modifier
                                .fillMaxWidth()
                                .horizontalScroll(rememberScrollState()),
                            horizontalArrangement = Arrangement.spacedBy(6.dp)
                        ) {
                            FilterChip(
                                selected = fixMode == "csv",
                                onClick = { fixMode = "csv"; hashFixResult = "" },
                                label = { Text("Hash CSV (${activeRules.size})") }
                            )
                            FilterChip(
                                selected = fixMode == "gi41",
                                onClick = { fixMode = "gi41"; hashFixResult = "" },
                                label = { Text("GI 4.1 Fix") }
                            )
                            FilterChip(
                                selected = fixMode == "gi72",
                                onClick = { fixMode = "gi72"; hashFixResult = "" },
                                label = { Text("GI 7.2 + VG") }
                            )
                        }
                    }

                    if (!isGi || fixMode == "csv") {
                        Text(
                            if (vi) "Áp dụng cho ${targetMods.size} mod · ${activeRules.size} quy tắc hash (ExtensionStore + CSV)."
                            else "Target: ${targetMods.size} mod(s) · ${activeRules.size} hash rule(s) (ExtensionStore + CSV).",
                            style = MaterialTheme.typography.bodySmall
                        )
                        OutlinedButton(
                            onClick = { pickHashCsvLauncher.launch(arrayOf("text/*", "*/*")) },
                            shape = RoundedCornerShape(10.dp)
                        ) {
                            Text(if (vi) "Chọn thêm file .csv/.txt (old,new)" else "Pick extra .csv/.txt (old,new)")
                        }
                        if (activeRules.isEmpty()) {
                            Text(
                                if (vi) "Extension chưa có data/hashfix.csv hoặc hashFixes. Hãy cập nhật extension hoặc chọn tệp .csv/.txt (oldHash,newHash)."
                                else "No data/hashfix.csv or manifest hashFixes. Update extension or pick a .csv/.txt file (oldHash,newHash).",
                                style = MaterialTheme.typography.labelSmall,
                                color = MaterialTheme.colorScheme.onSurfaceVariant
                            )
                        }
                    } else {
                        val useGi72 = fixMode == "gi72"
                        val dataReady = if (useGi72) gi72Ready else gi41Ready
                        val dataName = if (useGi72) GiModFixer.FIX_GI72_PATH else GiModFixer.FIX_GI41_PATH
                        Text(
                            if (vi) "Áp dụng cho ${targetMods.size} mod · Bảng ${if (useGi72) "GI 7.2 (4.1→7.2 + VG Remap)" else "GI 4.1 (VertexLimitRaise)"}."
                            else "Target: ${targetMods.size} mod(s) · ${if (useGi72) "GI 7.2 (4.1→7.2 + VG Remap)" else "GI 4.1 (VertexLimitRaise)"}.",
                            style = MaterialTheme.typography.bodySmall
                        )
                        Surface(
                            shape = RoundedCornerShape(8.dp),
                            color = MaterialTheme.colorScheme.surfaceVariant.copy(alpha = 0.5f),
                            modifier = Modifier.fillMaxWidth()
                        ) {
                            Text(
                                text = if (dataReady) {
                                    if (vi) "Đã nạp $dataName từ ExtensionStore."
                                    else "Loaded $dataName from ExtensionStore."
                                } else {
                                    if (vi) "Chưa có $dataName trong ExtensionStore. Vui lòng cập nhật hoặc cài lại extension Genshin Impact."
                                    else "Missing $dataName in ExtensionStore. Please update or reinstall the Genshin Impact extension."
                                },
                                style = MaterialTheme.typography.labelSmall,
                                color = if (dataReady) accent else MaterialTheme.colorScheme.error,
                                modifier = Modifier.padding(8.dp)
                            )
                        }
                        FlowRow(
                            horizontalArrangement = Arrangement.spacedBy(6.dp),
                            verticalArrangement = Arrangement.spacedBy(6.dp)
                        ) {
                            OutlinedButton(
                                enabled = dataReady && !giFixBusy,
                                onClick = { runGiBatch(useGi72 = useGi72, dryRun = true) }
                            ) { Text(if (vi) "Xem trước" else "Preview") }

                            Button(
                                enabled = dataReady && !giFixBusy,
                                onClick = { runGiBatch(useGi72 = useGi72, dryRun = false) }
                            ) { Text(if (vi) "Áp dụng" else "Apply") }

                            OutlinedButton(
                                enabled = !giFixBusy,
                                onClick = {
                                    giFixBusy = true
                                    scope.launch {
                                        val restored = withContext(Dispatchers.IO) {
                                            targetMods.sumOf { GiModFixer.restoreGiBackups(File(it.path)) }
                                        }
                                        reload()
                                        hashFixResult = if (vi) "Đã khôi phục $restored tệp .yomi.bak (và xóa dấu VG remap)"
                                        else "Restored $restored .yomi.bak file(s) (and cleared VG remap markers)"
                                        giFixBusy = false
                                    }
                                }
                            ) { Text(if (vi) "Khôi phục (.yomi.bak)" else "Restore (.yomi.bak)") }
                        }
                    }

                    if (hashFixResult.isNotBlank()) {
                        Surface(
                            shape = RoundedCornerShape(8.dp),
                            color = MaterialTheme.colorScheme.surfaceVariant.copy(alpha = 0.5f),
                            modifier = Modifier.fillMaxWidth()
                        ) {
                            Text(
                                text = hashFixResult,
                                style = MaterialTheme.typography.labelSmall,
                                modifier = Modifier.padding(8.dp)
                            )
                        }
                    }
                }
            },
            confirmButton = {
                if (!isGi || fixMode == "csv") {
                    Row(horizontalArrangement = Arrangement.spacedBy(6.dp)) {
                        OutlinedButton(onClick = {
                            scope.launch {
                                val restored = withContext(Dispatchers.IO) {
                                    targetMods.sumOf { ModIniTools.restoreIniBackups(File(it.path)) }
                                }
                                reload()
                                hashFixResult = if (vi) "Đã khôi phục $restored tệp .yomi.bak" else "Restored $restored .yomi.bak file(s)"
                            }
                        }) { Text(if (vi) "Khôi phục (.yomi.bak)" else "Restore (.yomi.bak)") }
                        Button(
                            enabled = activeRules.isNotEmpty(),
                            onClick = {
                                scope.launch {
                                    val (filesTotal, replTotal) = withContext(Dispatchers.IO) {
                                        var fc = 0
                                        var rc = 0
                                        for (m in targetMods) {
                                            val (f, r) = ModIniTools.applyHashFixes(File(m.path), activeRules)
                                            fc += f
                                            rc += r
                                        }
                                        fc to rc
                                    }
                                    reload()
                                    hashFixResult = if (vi) "Đã sửa $replTotal hash trong $filesTotal tệp .ini" else "Updated $replTotal hash(es) in $filesTotal file(s)"
                                    statusText = hashFixResult
                                }
                            }
                        ) { Text(if (vi) "Áp dụng" else "Apply") }
                    }
                }
            },
            dismissButton = {
                TextButton(
                    enabled = !giFixBusy,
                    onClick = { showHashFixDialog = false }
                ) { Text(if (vi) "Đóng" else "Close") }
            }
        )
    }

    if (showModFixDialog) {
        val catalogTools = remember(ext.id, catalogSnap) { CatalogRepository.toolsForGame(ext.id) }
        var fixReport by remember(modFixTarget?.path) { mutableStateOf("") }
        var fixCount by remember(modFixTarget?.path) { mutableIntStateOf(0) }

        AlertDialog(
            onDismissRequest = { showModFixDialog = false },
            title = { Text(if (vi) "Công cụ sửa mod (ORFix/NNFix)" else "Mod Fix Tools (ORFix/NNFix)") },
            text = {
                Column(
                    modifier = Modifier
                        .heightIn(max = 400.dp)
                        .verticalScroll(rememberScrollState()),
                    verticalArrangement = Arrangement.spacedBy(8.dp)
                ) {
                    if (mods.isNotEmpty()) {
                        Text(
                            if (vi) "Mod đang chọn: ${modFixTarget?.displayName ?: "(chưa chọn)"}"
                            else "Selected mod: ${modFixTarget?.displayName ?: "(none)"}",
                            fontWeight = FontWeight.SemiBold,
                            style = MaterialTheme.typography.bodySmall
                        )
                        if (mods.size > 1) {
                            Row(
                                modifier = Modifier
                                    .fillMaxWidth()
                                    .horizontalScroll(rememberScrollState()),
                                horizontalArrangement = Arrangement.spacedBy(6.dp)
                            ) {
                                mods.take(12).forEach { m ->
                                    FilterChip(
                                        selected = modFixTarget?.folderName == m.folderName,
                                        onClick = { modFixTarget = m },
                                        label = { Text(m.displayName, maxLines = 1, overflow = TextOverflow.Ellipsis) }
                                    )
                                }
                            }
                        }
                        FlowRow(
                            horizontalArrangement = Arrangement.spacedBy(6.dp),
                            verticalArrangement = Arrangement.spacedBy(6.dp)
                        ) {
                            OutlinedButton(
                                enabled = modFixTarget != null,
                                onClick = {
                                    val target = modFixTarget ?: return@OutlinedButton
                                    scope.launch {
                                        val (cnt, rep) = withContext(Dispatchers.IO) {
                                            ModIniTools.runOrFixNnFix(File(target.path), dryRun = true)
                                        }
                                        fixCount = cnt
                                        fixReport = rep
                                    }
                                }
                            ) { Text(if (vi) "Xem trước" else "Preview") }

                            Button(
                                enabled = modFixTarget != null,
                                onClick = {
                                    val target = modFixTarget ?: return@Button
                                    scope.launch {
                                        val (cnt, rep) = withContext(Dispatchers.IO) {
                                            ModIniTools.runOrFixNnFix(File(target.path), dryRun = false)
                                        }
                                        fixCount = cnt
                                        fixReport = rep
                                        reload()
                                        statusText = if (vi) "ORFix/NNFix: đã chèn $cnt dòng" else "ORFix/NNFix: inserted $cnt line(s)"
                                    }
                                }
                            ) { Text(if (vi) "Áp dụng" else "Apply") }

                            OutlinedButton(
                                enabled = modFixTarget != null,
                                onClick = {
                                    val target = modFixTarget ?: return@OutlinedButton
                                    scope.launch {
                                        val ok = withContext(Dispatchers.IO) {
                                            ModIniTools.rollbackModFix(File(target.path))
                                        }
                                        reload()
                                        fixReport = if (ok) {
                                            if (vi) "Đã hoàn tác từ _yomi_fix_backup" else "Rolled back from _yomi_fix_backup"
                                        } else {
                                            if (vi) "Không tìm thấy bản sao lưu _yomi_fix_backup" else "No _yomi_fix_backup found"
                                        }
                                    }
                                }
                            ) { Text(if (vi) "Hoàn tác" else "Rollback") }

                            OutlinedButton(
                                enabled = modFixTarget != null,
                                onClick = {
                                    val target = modFixTarget ?: return@OutlinedButton
                                    scope.launch {
                                        val res = withContext(Dispatchers.IO) {
                                            ModIniTools.optimizeModInis(File(target.path))
                                        }
                                        reload()
                                        fixCount = res.filesOptimized
                                        fixReport = if (vi) {
                                            "Tối ưu INI: quét ${res.filesScanned}, sửa ${res.filesOptimized} tệp, xoá ${res.linesRemoved} dòng trống, tiết kiệm ${formatBytes(res.bytesSaved)} (đã giữ .yomi.bak)"
                                        } else {
                                            "INI Optimize: scanned ${res.filesScanned}, optimized ${res.filesOptimized} file(s), removed ${res.linesRemoved} blank line(s), saved ${formatBytes(res.bytesSaved)} (.yomi.bak kept)"
                                        }
                                    }
                                }
                            ) { Text(if (vi) "Tối ưu INI" else "Optimize INI") }

                            OutlinedButton(
                                enabled = modFixTarget != null,
                                onClick = {
                                    val target = modFixTarget ?: return@OutlinedButton
                                    scope.launch {
                                        val restored = withContext(Dispatchers.IO) {
                                            ModIniTools.restoreIniBackups(File(target.path))
                                        }
                                        reload()
                                        fixCount = restored
                                        fixReport = if (vi) "Đã khôi phục $restored tệp .yomi.bak" else "Restored $restored .yomi.bak file(s)"
                                    }
                                }
                            ) { Text(if (vi) "Khôi phục .yomi.bak" else "Restore .yomi.bak") }

                            if (ext.id.equals("ef", ignoreCase = true) || ext.id.contains("endfield", ignoreCase = true)) {
                                OutlinedButton(
                                    enabled = modFixTarget != null,
                                    onClick = {
                                        val target = modFixTarget ?: return@OutlinedButton
                                        scope.launch {
                                            val rep = withContext(Dispatchers.IO) {
                                                ModIniTools.checkEndfieldCompatibility(File(target.path))
                                            }
                                            fixCount = rep.missingFiles.size + rep.emptySections.size + rep.invalidSections.size
                                            fixReport = formatEndfieldCompatReport(rep, vi)
                                        }
                                    }
                                ) { Text(if (vi) "Kiểm tra Endfield (chỉ đọc)" else "Endfield Check (Read-Only)") }
                            }
                        }
                        if (fixReport.isNotBlank()) {
                            Surface(
                                shape = RoundedCornerShape(8.dp),
                                color = MaterialTheme.colorScheme.surfaceVariant.copy(alpha = 0.5f),
                                modifier = Modifier.fillMaxWidth()
                            ) {
                                Text(
                                    text = "($fixCount) $fixReport",
                                    style = MaterialTheme.typography.labelSmall,
                                    modifier = Modifier.padding(8.dp)
                                )
                            }
                        }
                    }

                    if (catalogTools.isNotEmpty()) {
                        HorizontalDivider()
                        Text(
                            if (vi) "Công cụ ngoài (${ext.id.uppercase()}):" else "External tools (${ext.id.uppercase()}):",
                            fontWeight = FontWeight.SemiBold,
                            style = MaterialTheme.typography.bodySmall
                        )
                        catalogTools.forEach { t ->
                            Surface(
                                shape = RoundedCornerShape(10.dp),
                                color = MaterialTheme.colorScheme.surfaceVariant.copy(alpha = 0.5f),
                                modifier = Modifier
                                    .fillMaxWidth()
                                    .clickable { openUrlInBrowser(t.source.ifBlank { t.url }) }
                            ) {
                                Column(modifier = Modifier.padding(8.dp)) {
                                    Text(if (vi) t.nameVi else t.nameEn, fontWeight = FontWeight.SemiBold, style = MaterialTheme.typography.bodySmall)
                                    Text("${t.exe} · ${t.author}", style = MaterialTheme.typography.labelSmall, color = accent)
                                }
                            }
                        }
                    }
                }
            },
            confirmButton = {
                TextButton(onClick = { showModFixDialog = false }) { Text(if (vi) "Đóng" else "Close") }
            }
        )
    }

    if (showModUpdatesDialog) {
        AlertDialog(
            onDismissRequest = { showModUpdatesDialog = false },
            title = { Text(if (vi) "Kiểm tra cập nhật mod" else "Mod Updates") },
            text = {
                Column(
                    modifier = Modifier
                        .heightIn(max = 340.dp)
                        .verticalScroll(rememberScrollState()),
                    verticalArrangement = Arrangement.spacedBy(8.dp)
                ) {
                    if (modUpdatesLoading) {
                        Row(verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                            CircularProgressIndicator(modifier = Modifier.size(20.dp), strokeWidth = 2.dp)
                            Text(if (vi) "Đang kiểm tra GameBanana..." else "Checking GameBanana...")
                        }
                    } else if (availableUpdates.isEmpty()) {
                        Text(
                            if (vi) "Không tìm thấy bản cập nhật nào cho các mod GameBanana đã cài."
                            else "No updates found for installed GameBanana mods."
                        )
                    } else {
                        availableUpdates.forEach { (m, file) ->
                            Surface(
                                shape = RoundedCornerShape(10.dp),
                                color = MaterialTheme.colorScheme.surfaceVariant.copy(alpha = 0.5f),
                                modifier = Modifier.fillMaxWidth()
                            ) {
                                Row(
                                    modifier = Modifier.padding(8.dp),
                                    verticalAlignment = Alignment.CenterVertically,
                                    horizontalArrangement = Arrangement.SpaceBetween
                                ) {
                                    Column(modifier = Modifier.weight(1f)) {
                                        Text(m.displayName, fontWeight = FontWeight.SemiBold, style = MaterialTheme.typography.bodySmall)
                                        Text("${file.name} (${formatBytes(file.sizeBytes)})", style = MaterialTheme.typography.labelSmall)
                                    }
                                    TextButton(onClick = {
                                        YomiDownloadManager.enqueueModDownload(
                                            context = ctx,
                                            fileName = file.name,
                                            url = file.url,
                                            modPageUrl = m.sourceUrl,
                                            gameId = ext.id,
                                            modId = m.sourceModId,
                                            sourceKey = "gamebanana"
                                        )
                                        Toast.makeText(ctx, if (vi) "Đã thêm vào hàng đợi tải" else "Queued download", Toast.LENGTH_SHORT).show()
                                    }) { Text(if (vi) "Cập nhật" else "Update") }
                                }
                            }
                        }
                    }
                }
            },
            confirmButton = {
                if (!modUpdatesLoading && availableUpdates.isNotEmpty()) {
                    Button(onClick = {
                        availableUpdates.forEach { (m, file) ->
                            YomiDownloadManager.enqueueModDownload(
                                context = ctx,
                                fileName = file.name,
                                url = file.url,
                                modPageUrl = m.sourceUrl,
                                gameId = ext.id,
                                modId = m.sourceModId,
                                sourceKey = "gamebanana"
                            )
                        }
                        showModUpdatesDialog = false
                        Toast.makeText(ctx, if (vi) "Đã xếp hàng ${availableUpdates.size} mod" else "Queued ${availableUpdates.size} mod(s)", Toast.LENGTH_SHORT).show()
                    }) { Text(if (vi) "Cập nhật tất cả" else "Update all") }
                }
            },
            dismissButton = {
                TextButton(onClick = { showModUpdatesDialog = false }) { Text(if (vi) "Đóng" else "Close") }
            }
        )
    }

    if (showCleanCheckDialog) {
        val targetMods = remember(mods, selectedFolders) {
            mods.filter { it.folderName in selectedFolders }.ifEmpty { mods }
        }
        val isEndfield = ext.id.equals("ef", ignoreCase = true) || ext.id.contains("endfield", ignoreCase = true)
        val isBlueArchive = ext.id.equals("ba", ignoreCase = true) || ext.id.contains("bluearchive", ignoreCase = true)
        var cleanReport by remember(ext.id) { mutableStateOf("") }
        var cleanBusy by remember(ext.id) { mutableStateOf(false) }

        AlertDialog(
            onDismissRequest = { if (!cleanBusy) showCleanCheckDialog = false },
            title = { Text(if (vi) "Dọn & kiểm tra mod (${ext.id.uppercase()})" else "Clean & Check Mods (${ext.id.uppercase()})") },
            text = {
                Column(
                    modifier = Modifier
                        .heightIn(max = 420.dp)
                        .verticalScroll(rememberScrollState()),
                    verticalArrangement = Arrangement.spacedBy(8.dp)
                ) {
                    Text(
                        if (vi) "Phạm vi: ${targetMods.size} mod (hoặc toàn bộ thư mục game)."
                        else "Scope: ${targetMods.size} mod(s) (or entire game mods folder).",
                        style = MaterialTheme.typography.bodySmall
                    )
                    FlowRow(
                        horizontalArrangement = Arrangement.spacedBy(6.dp),
                        verticalArrangement = Arrangement.spacedBy(6.dp)
                    ) {
                        Button(
                            enabled = !cleanBusy,
                            onClick = {
                                scope.launch {
                                    cleanBusy = true
                                    val cleaned = withContext(Dispatchers.IO) {
                                        val dir = ModRepository.getGameModsDir(ctx, ext.id)
                                        var cnt = 0
                                        dir.walkBottomUp().forEach { f ->
                                            val n = f.name.lowercase()
                                            if (n == "thumbs.db" || n == "desktop.ini" || n == "__macosx" || n == ".ds_store" || n.endsWith(".tmp")) {
                                                if (f.deleteRecursively()) cnt++
                                            }
                                        }
                                        cnt
                                    }
                                    reload()
                                    cleanReport = if (vi) "Đã dọn $cleaned tệp rác (Thumbs.db, desktop.ini, __MACOSX, .DS_Store, *.tmp)."
                                    else "Cleaned $cleaned junk item(s)."
                                    statusText = cleanReport
                                    cleanBusy = false
                                }
                            }
                        ) { Text(if (vi) "Dọn tệp rác" else "Clean junk") }

                        OutlinedButton(
                            enabled = !cleanBusy && targetMods.isNotEmpty(),
                            onClick = {
                                scope.launch {
                                    cleanBusy = true
                                    val totalOpt = withContext(Dispatchers.IO) {
                                        var sc = 0
                                        var opt = 0
                                        var rem = 0
                                        var sav = 0L
                                        for (m in targetMods) {
                                            val r = ModIniTools.optimizeModInis(File(m.path))
                                            sc += r.filesScanned
                                            opt += r.filesOptimized
                                            rem += r.linesRemoved
                                            sav += r.bytesSaved
                                        }
                                        com.yomiproject.gamemodlauncher.core.IniOptimizeResult(sc, opt, rem, sav)
                                    }
                                    reload()
                                    cleanReport = if (vi) {
                                        "Tối ưu INI: quét ${totalOpt.filesScanned} tệp, tối ưu ${totalOpt.filesOptimized} tệp, xoá ${totalOpt.linesRemoved} dòng trống thừa, tiết kiệm ${formatBytes(totalOpt.bytesSaved)} (đã giữ bản sao lưu .yomi.bak)."
                                    } else {
                                        "INI Optimize: scanned ${totalOpt.filesScanned} file(s), optimized ${totalOpt.filesOptimized}, removed ${totalOpt.linesRemoved} blank line(s), saved ${formatBytes(totalOpt.bytesSaved)} (.yomi.bak preserved)."
                                    }
                                    statusText = cleanReport
                                    cleanBusy = false
                                }
                            }
                        ) { Text(if (vi) "Tối ưu INI" else "Optimize INI") }

                        OutlinedButton(
                            enabled = !cleanBusy && targetMods.isNotEmpty(),
                            onClick = {
                                scope.launch {
                                    cleanBusy = true
                                    val restored = withContext(Dispatchers.IO) {
                                        targetMods.sumOf { ModIniTools.restoreIniBackups(File(it.path)) }
                                    }
                                    reload()
                                    cleanReport = if (vi) "Đã khôi phục $restored tệp .yomi.bak" else "Restored $restored .yomi.bak file(s)"
                                    cleanBusy = false
                                }
                            }
                        ) { Text(if (vi) "Khôi phục .yomi.bak" else "Restore .yomi.bak") }

                        OutlinedButton(
                            enabled = !cleanBusy,
                            onClick = {
                                scope.launch {
                                    cleanBusy = true
                                    val conflicts = withContext(Dispatchers.IO) {
                                        ModIniTools.detectHashConflicts(ModRepository.getGameModsDir(ctx, ext.id))
                                    }
                                    cleanReport = if (conflicts.isEmpty()) {
                                        if (vi) "Không phát hiện xung đột hash 3Dmigoto (đã bỏ qua chú thích ;, DISABLED và section rỗng)."
                                        else "No real 3Dmigoto hash conflicts found (comments, DISABLED, and empty sections ignored)."
                                    } else {
                                        buildString {
                                            append(
                                                if (vi) "Phát hiện ${conflicts.size} hash xung đột:"
                                                else "Detected ${conflicts.size} conflicting hash(es):"
                                            )
                                            for (c in conflicts.take(15)) {
                                                val modNames = c.entries.map { it.modName }.distinct().joinToString(", ")
                                                append("\n• ${c.hash}: $modNames")
                                            }
                                        }
                                    }
                                    cleanBusy = false
                                }
                            }
                        ) { Text(if (vi) "Kiểm tra xung đột" else "Check conflicts") }

                        OutlinedButton(
                            enabled = !cleanBusy && targetMods.isNotEmpty(),
                            onClick = {
                                scope.launch {
                                    cleanBusy = true
                                    val reports = withContext(Dispatchers.IO) {
                                        targetMods.map { ModIniTools.checkEndfieldCompatibility(File(it.path)) }
                                    }
                                    cleanReport = reports.joinToString("\n\n") { formatEndfieldCompatReport(it, vi) }
                                    cleanBusy = false
                                }
                            }
                        ) {
                            Text(
                                if (isEndfield) {
                                    if (vi) "★ Kiểm tra Endfield (chỉ đọc)" else "★ Endfield Check (Read-Only)"
                                } else {
                                    if (vi) "Kiểm tra INI/tệp (chỉ đọc)" else "Check INI/refs (Read-Only)"
                                }
                            )
                        }

                        if (isBlueArchive) {
                            OutlinedButton(
                                enabled = !cleanBusy && targetMods.isNotEmpty(),
                                onClick = {
                                    scope.launch {
                                        cleanBusy = true
                                        val summary = withContext(Dispatchers.IO) {
                                            var u6 = 0
                                            var crc = 0
                                            var other = 0
                                            for (m in targetMods) {
                                                File(m.path).walkTopDown().maxDepth(5).forEach { f ->
                                                    if (f.isFile && (f.name.endsWith(".bundle", true) || f.name.endsWith(".unity3d", true))) {
                                                        when (ModIniTools.classifyBlueArchiveBundleHash(f.name).kind) {
                                                            BaBundleHashKind.UNITY6_HEX32 -> u6++
                                                            BaBundleHashKind.DECIMAL_CRC -> crc++
                                                            BaBundleHashKind.UNKNOWN -> other++
                                                        }
                                                    }
                                                }
                                            }
                                            if (vi) "Bundle Blue Archive: $u6 Unity 6 (32-hex), $crc CRC thập phân cũ, $other khác."
                                            else "Blue Archive bundles: $u6 Unity 6 (32-hex), $crc legacy decimal CRC, $other other."
                                        }
                                        cleanReport = summary
                                        cleanBusy = false
                                    }
                                }
                            ) { Text(if (vi) "Kiểm tra bundle BA (Unity 6)" else "Check BA bundles (Unity 6)") }
                        }
                    }

                    if (cleanReport.isNotBlank()) {
                        Surface(
                            shape = RoundedCornerShape(8.dp),
                            color = MaterialTheme.colorScheme.surfaceVariant.copy(alpha = 0.5f),
                            modifier = Modifier.fillMaxWidth()
                        ) {
                            Text(
                                text = cleanReport,
                                style = MaterialTheme.typography.labelSmall,
                                modifier = Modifier.padding(8.dp)
                            )
                        }
                    }
                }
            },
            confirmButton = {
                TextButton(enabled = !cleanBusy, onClick = { showCleanCheckDialog = false }) {
                    Text(if (vi) "Đóng" else "Close")
                }
            }
        )
    }

    previewViewerTarget?.let { (mod, initialIdx) ->
        val paths = remember(mod, mod.previewPaths, mod.previewPath) {
            mod.previewPaths.ifEmpty { listOfNotNull(mod.previewPath) }
        }
        var viewerIdx by remember(mod, initialIdx) { mutableIntStateOf(initialIdx) }
        val safeIdx = if (paths.isEmpty()) 0 else viewerIdx.coerceIn(0, paths.lastIndex)
        AlertDialog(
            onDismissRequest = { previewViewerTarget = null },
            title = { Text(mod.displayName, maxLines = 1, overflow = TextOverflow.Ellipsis) },
            text = {
                Column(verticalArrangement = Arrangement.spacedBy(8.dp)) {
                    if (paths.isNotEmpty()) {
                        AsyncImage(
                            model = File(paths[safeIdx]),
                            contentDescription = mod.displayName,
                            modifier = Modifier
                                .fillMaxWidth()
                                .height(220.dp)
                                .clip(RoundedCornerShape(12.dp)),
                            contentScale = ContentScale.Fit
                        )
                        if (paths.size > 1) {
                            Row(
                                modifier = Modifier.fillMaxWidth(),
                                horizontalArrangement = Arrangement.SpaceBetween,
                                verticalAlignment = Alignment.CenterVertically
                            ) {
                                OutlinedButton(
                                    onClick = { viewerIdx = if (safeIdx > 0) safeIdx - 1 else paths.lastIndex },
                                    shape = RoundedCornerShape(8.dp)
                                ) { Text("<") }
                                Text(
                                    text = "${safeIdx + 1}/${paths.size}",
                                    style = MaterialTheme.typography.labelMedium,
                                    fontWeight = FontWeight.SemiBold
                                )
                                OutlinedButton(
                                    onClick = { viewerIdx = if (safeIdx < paths.lastIndex) safeIdx + 1 else 0 },
                                    shape = RoundedCornerShape(8.dp)
                                ) { Text(">") }
                            }
                        }
                    }
                }
            },
            confirmButton = {
                TextButton(onClick = { previewViewerTarget = null }) {
                    Text(if (vi) "Đóng" else "Close")
                }
            }
        )
    }
}

private fun formatEndfieldCompatReport(
    rep: com.yomiproject.gamemodlauncher.core.EndfieldCompatReport,
    vi: Boolean
): String {
    val sb = StringBuilder()
    val status = if (rep.isCompatible) {
        if (vi) "Tương thích OK" else "Compatible OK"
    } else {
        if (vi) "Có cảnh báo/lỗi" else "Issues found"
    }
    sb.append("[${rep.modName}] $status · ${rep.iniFilesScanned} INI · ${rep.referencedFilesChecked} refs")
    if (rep.missingFiles.isNotEmpty()) {
        sb.append(if (vi) "\n• Thiếu tệp (${rep.missingFiles.size}): " else "\n• Missing files (${rep.missingFiles.size}): ")
        sb.append(rep.missingFiles.take(8).joinToString("; "))
    }
    if (rep.emptySections.isNotEmpty()) {
        sb.append(if (vi) "\n• Section rỗng (${rep.emptySections.size}): " else "\n• Empty sections (${rep.emptySections.size}): ")
        sb.append(rep.emptySections.take(8).joinToString("; "))
    }
    if (rep.invalidSections.isNotEmpty()) {
        sb.append(if (vi) "\n• Section không hợp lệ (${rep.invalidSections.size}): " else "\n• Invalid sections (${rep.invalidSections.size}): ")
        sb.append(rep.invalidSections.take(8).joinToString("; "))
    }
    if (rep.warnings.isNotEmpty()) {
        sb.append(if (vi) "\n• Cảnh báo (${rep.warnings.size}): " else "\n• Warnings (${rep.warnings.size}): ")
        sb.append(rep.warnings.take(6).joinToString("; "))
    }
    return sb.toString()
}

private fun formatGiFixSummary(
    reports: List<Pair<String, GiFixReport>>,
    dryRun: Boolean,
    vi: Boolean
): String {
    val scanned = reports.sumOf { it.second.filesScanned }
    val changed = reports.sumOf { it.second.filesChanged }
    val changesCount = reports.sumOf { it.second.changes.size }
    val sb = StringBuilder()
    sb.append(
        if (vi) {
            val mode = if (dryRun) "Xem trước" else "Đã áp dụng"
            "$mode: $changesCount thay đổi, $changed/$scanned tệp."
        } else {
            val mode = if (dryRun) "Preview" else "Applied"
            "$mode: $changesCount change(s), $changed/$scanned file(s)."
        }
    )
    var shown = 0
    for ((modName, rep) in reports) {
        for (c in rep.changes) {
            if (shown >= 18) break
            val linePart = if (c.line > 0) " L${c.line}" else ""
            sb.append('\n').append("• [").append(modName).append("] ")
                .append(c.file).append(linePart).append(" [").append(c.tag).append("] ")
                .append(c.from).append(" → ").append(c.to)
            shown++
        }
        for (n in rep.notes) {
            if (shown >= 24) break
            sb.append('\n').append("  (").append(modName).append(") ").append(n)
            shown++
        }
    }
    return sb.toString()
}
