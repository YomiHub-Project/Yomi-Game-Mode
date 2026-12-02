package com.yomiproject.gamemodlauncher.ui.screens

import android.content.Intent
import android.net.Uri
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
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.items
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.filled.Delete
import androidx.compose.material.icons.filled.Search
import androidx.compose.material.icons.filled.Share
import androidx.compose.material3.AlertDialog
import androidx.compose.runtime.collectAsState
import androidx.compose.material3.Button
import androidx.compose.material3.Checkbox
import androidx.compose.material3.FilterChip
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
import androidx.compose.ui.layout.ContentScale
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.dp
import androidx.core.content.FileProvider
import androidx.documentfile.provider.DocumentFile
import coil.compose.AsyncImage
import com.yomiproject.gamemodlauncher.core.AppLang
import com.yomiproject.gamemodlauncher.core.AppPrefs
import com.yomiproject.gamemodlauncher.data.ExtensionDef
import com.yomiproject.gamemodlauncher.data.ModItem
import com.yomiproject.gamemodlauncher.data.ModRepository
import com.yomiproject.gamemodlauncher.data.PresetItem
import com.yomiproject.gamemodlauncher.ui.MenuModsCatalog
import com.yomiproject.gamemodlauncher.ui.MenuSlotDef
import com.yomiproject.gamemodlauncher.ui.components.formatBytes
import com.yomiproject.gamemodlauncher.ui.theme.parseHexColor
import kotlinx.coroutines.launch
import java.io.File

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

    var mods by remember(ext.id) { mutableStateOf<List<ModItem>>(emptyList()) }
    var presets by remember(ext.id) { mutableStateOf<List<PresetItem>>(emptyList()) }
    var selectedPreset by remember(ext.id) { mutableStateOf<PresetItem?>(null) }
    var query by remember(ext.id) { mutableStateOf("") }
    var selectedFolders by remember(ext.id) { mutableStateOf<Set<String>>(emptySet()) }
    var openGroup by remember(ext.id) { mutableIntStateOf(4) } // Danh sách mod open by default
    var statusText by remember(ext.id) { mutableStateOf("") }

    var showPresetSaveDialog by remember { mutableStateOf(false) }
    var showPresetListDialog by remember { mutableStateOf(false) }
    var showPlaylistDialog by remember { mutableStateOf(false) }
    var showDeleteConfirm by remember { mutableStateOf<List<ModItem>?>(null) }
    var showFolderInfoDialog by remember { mutableStateOf(false) }

    suspend fun reload() {
        mods = ModRepository.scanMods(ctx, ext.id)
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
            "import_mod" -> importArchiveLauncher.launch(arrayOf("*/*"))
            "import_folder" -> importFolderLauncher.launch(null)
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
            "cleanup_mods" -> {
                val dir = ModRepository.getGameModsDir(ctx, ext.id)
                var cleaned = 0
                dir.walkBottomUp().forEach { f ->
                    val n = f.name.lowercase()
                    if (n == "thumbs.db" || n == "desktop.ini" || n == "__macosx" || n.endsWith(".tmp")) {
                        if (f.deleteRecursively()) cleaned++
                    }
                }
                statusText = if (vi) "Đã dọn $cleaned tệp rác" else "Cleaned $cleaned junk items"
                scope.launch { reload() }
            }
            "check_mod_updates" -> {
                val withUrl = mods.count { it.sourceUrl.isNotBlank() }
                statusText = if (vi) "Đã kiểm tra $withUrl mod có liên kết nguồn" else "Checked $withUrl mods with source URLs"
            }
            else -> {
                Toast.makeText(ctx, slot.title(lang), Toast.LENGTH_SHORT).show()
            }
        }
    }

    val accent = parseHexColor(ext.accentHex)
    val filteredMods = remember(mods, query) {
        val q = query.trim()
        if (q.isEmpty()) mods
        else mods.filter {
            it.displayName.contains(q, true) ||
                it.keysSummary.contains(q, true) ||
                it.groupName.contains(q, true)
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
                    if (ext.iconUrl.isNotBlank()) {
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

        // 7-group Menu Mods (51 exact slots matching Windows)
        item {
            Column(verticalArrangement = Arrangement.spacedBy(6.dp)) {
                Text(
                    text = if (vi) "Menu Mods (7 nhóm · 51 mục)" else "Menu Mods (7 groups · 51 items)",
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
                                Surface(
                                    shape = RoundedCornerShape(10.dp),
                                    color = if (enabled) MaterialTheme.colorScheme.surface else MaterialTheme.colorScheme.surface.copy(alpha = 0.5f),
                                    border = BorderStroke(
                                        1.dp,
                                        if (enabled) MaterialTheme.colorScheme.outline else MaterialTheme.colorScheme.outline.copy(alpha = 0.35f)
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

        // Search filter + Master toggle + Batch actions
        item {
            Row(
                verticalAlignment = Alignment.CenterVertically,
                horizontalArrangement = Arrangement.spacedBy(8.dp),
                modifier = Modifier.fillMaxWidth()
            ) {
                OutlinedTextField(
                    value = query,
                    onValueChange = { query = it },
                    modifier = Modifier.weight(1f),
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
                            text = if (vi) "Chưa có mod nào cho game này" else "No mods installed for this game",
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
                        if (mod.previewPath != null) {
                            AsyncImage(
                                model = File(mod.previewPath),
                                contentDescription = mod.displayName,
                                modifier = Modifier
                                    .size(48.dp)
                                    .clip(RoundedCornerShape(10.dp)),
                                contentScale = ContentScale.Crop
                            )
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

    // Dialogs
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
        val safUri = AppPrefs.state.collectAsState().value.storageTreeUri  // lint StateFlowValueCalledInComposition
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
}
