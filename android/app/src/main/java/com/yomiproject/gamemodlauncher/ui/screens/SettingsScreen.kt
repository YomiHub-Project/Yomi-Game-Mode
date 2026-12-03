package com.yomiproject.gamemodlauncher.ui.screens

import android.content.Intent
import android.net.Uri
import android.os.Build
import android.widget.Toast
import androidx.activity.compose.rememberLauncherForActivityResult
import androidx.activity.result.contract.ActivityResultContracts
import androidx.compose.foundation.BorderStroke
import androidx.compose.foundation.clickable
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.ExperimentalLayoutApi
import androidx.compose.foundation.layout.FlowRow
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.items
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.AlertDialog
import androidx.compose.material3.Button
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.OutlinedButton
import androidx.compose.material3.OutlinedTextField
import androidx.compose.material3.Surface
import androidx.compose.material3.Switch
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.runtime.Composable
import androidx.compose.runtime.collectAsState
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableIntStateOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.rememberCoroutineScope
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.input.PasswordVisualTransformation
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.dp
import androidx.core.content.FileProvider
import com.yomiproject.gamemodlauncher.BuildConfig
import com.yomiproject.gamemodlauncher.core.AppLang
import com.yomiproject.gamemodlauncher.core.AppLogger
import com.yomiproject.gamemodlauncher.core.AppPrefs
import com.yomiproject.gamemodlauncher.core.ThemeMode
import com.yomiproject.gamemodlauncher.data.CatalogOrigin
import com.yomiproject.gamemodlauncher.data.CatalogRepository
import com.yomiproject.gamemodlauncher.data.CreditsRepository
import com.yomiproject.gamemodlauncher.data.ModSource
import com.yomiproject.gamemodlauncher.data.ReleaseInfo
import com.yomiproject.gamemodlauncher.data.UpdateChecker
import com.yomiproject.gamemodlauncher.data.YomiDownloadManager
import kotlinx.coroutines.launch

@OptIn(ExperimentalLayoutApi::class)
@Composable
fun SettingsScreen(
    lang: AppLang,
    onOpenExtensionStore: () -> Unit,
    modifier: Modifier = Modifier
) {
    val ctx = LocalContext.current
    val scope = rememberCoroutineScope()
    val vi = lang == AppLang.VI
    val prefs by AppPrefs.state.collectAsState()
    val catalogSnap by CatalogRepository.snapshot.collectAsState()

    var openGroup by remember { mutableIntStateOf(0) } // Accordion: only 1 group expanded
    var showNsfwConfirm by remember { mutableStateOf(false) }
    var showCreditsDialog by remember { mutableStateOf(false) }
    var showLogsDialog by remember { mutableStateOf(false) }
    var showGuideDialog by remember { mutableStateOf(false) }
    var updateResult by remember { mutableStateOf<Pair<ReleaseInfo, Boolean>?>(null) }
    var checkingUpdate by remember { mutableStateOf(false) }
    var refreshingCatalogs by remember { mutableStateOf(false) }

    val safFolderLauncher = rememberLauncherForActivityResult(ActivityResultContracts.OpenDocumentTree()) { uri ->
        if (uri != null) {
            runCatching {
                ctx.contentResolver.takePersistableUriPermission(
                    uri,
                    Intent.FLAG_GRANT_READ_URI_PERMISSION or Intent.FLAG_GRANT_WRITE_URI_PERMISSION
                )
            }
            AppPrefs.setStorageTreeUri(uri.toString())
            Toast.makeText(ctx, if (vi) "Đã chọn vị trí lưu mod" else "Storage location updated", Toast.LENGTH_SHORT).show()
        }
    }

    LazyColumn(
        modifier = modifier
            .fillMaxSize()
            .padding(horizontal = 12.dp),
        verticalArrangement = Arrangement.spacedBy(8.dp)
    ) {
        item { Spacer(Modifier.height(4.dp)) }

        // Group 0: General
        item {
            AccordionGroup(
                title = if (vi) "Cài đặt chung" else "General",
                expanded = openGroup == 0,
                onToggle = { openGroup = if (openGroup == 0) -1 else 0 }
            ) {
                // Language
                SettingRow(
                    title = if (vi) "Ngôn ngữ / Language" else "Language",
                    subtitle = if (vi) "Tiếng Việt (mặc định)" else "English"
                ) {
                    Row(horizontalArrangement = Arrangement.spacedBy(6.dp)) {
                        OutlinedButton(
                            onClick = { AppPrefs.setLang(AppLang.VI) },
                            shape = RoundedCornerShape(10.dp)
                        ) { Text("Tiếng Việt") }
                        OutlinedButton(
                            onClick = { AppPrefs.setLang(AppLang.EN) },
                            shape = RoundedCornerShape(10.dp)
                        ) { Text("English") }
                    }
                }
                // Theme
                SettingRow(
                    title = if (vi) "Giao diện" else "Theme",
                    subtitle = when (prefs.themeMode) {
                        ThemeMode.SYSTEM -> if (vi) "Theo hệ thống" else "System"
                        ThemeMode.LIGHT -> if (vi) "Sáng" else "Light"
                        ThemeMode.DARK -> if (vi) "Tối" else "Dark"
                    }
                ) {
                    Row(horizontalArrangement = Arrangement.spacedBy(6.dp)) {
                        TextButton(onClick = { AppPrefs.setTheme(ThemeMode.SYSTEM) }) { Text(if (vi) "Hệ thống" else "System") }
                        TextButton(onClick = { AppPrefs.setTheme(ThemeMode.LIGHT) }) { Text(if (vi) "Sáng" else "Light") }
                        TextButton(onClick = { AppPrefs.setTheme(ThemeMode.DARK) }) { Text(if (vi) "Tối" else "Dark") }
                    }
                }
                // Storage location
                SettingRow(
                    title = if (vi) "Vị trí lưu file mod" else "Mod storage location",
                    subtitle = prefs.storageTreeUri ?: "${ctx.filesDir.absolutePath}/YomiMods"
                ) {
                    Row(horizontalArrangement = Arrangement.spacedBy(6.dp)) {
                        Button(onClick = { safFolderLauncher.launch(null) }, shape = RoundedCornerShape(10.dp)) {
                            Text(if (vi) "Chọn thư mục" else "Choose")
                        }
                        if (prefs.storageTreeUri != null) {
                            TextButton(onClick = { AppPrefs.setStorageTreeUri(null) }) {
                                Text(if (vi) "Mặc định" else "Reset")
                            }
                        }
                    }
                }
            }
        }

        // Group 1: Extensions & Sources & NSFW
        item {
            AccordionGroup(
                title = if (vi) "Cài đặt Extension & Nguồn mod" else "Extensions & Mod Sources",
                expanded = openGroup == 1,
                onToggle = { openGroup = if (openGroup == 1) -1 else 1 }
            ) {
                FlowRow(
                    horizontalArrangement = Arrangement.spacedBy(8.dp),
                    verticalArrangement = Arrangement.spacedBy(6.dp)
                ) {
                    Button(onClick = onOpenExtensionStore, shape = RoundedCornerShape(10.dp)) {
                        Text(if (vi) "Mở Kho Extension" else "Extension Store")
                    }
                    OutlinedButton(onClick = { showGuideDialog = true }, shape = RoundedCornerShape(10.dp)) {
                        Text(if (vi) "Hướng dẫn tạo Extension" else "Extension Guide")
                    }
                }
                Spacer(Modifier.height(8.dp))
                // NSFW 18+ toggle
                Row(
                    modifier = Modifier.fillMaxWidth(),
                    verticalAlignment = Alignment.CenterVertically,
                    horizontalArrangement = Arrangement.SpaceBetween
                ) {
                    Column(modifier = Modifier.weight(1f)) {
                        Text(if (vi) "Hiển thị nội dung NSFW (18+)" else "Show NSFW (18+) content", fontWeight = FontWeight.SemiBold)
                        Text(
                            if (vi) "Mặc định tắt. Bật cả nguồn AyakaMods và nhãn [18+]" else "Off by default. Enables AyakaMods and [18+] items",
                            style = MaterialTheme.typography.labelSmall,
                            color = MaterialTheme.colorScheme.onSurfaceVariant
                        )
                    }
                    Switch(
                        checked = prefs.showNsfw,
                        onCheckedChange = { want ->
                            if (want) showNsfwConfirm = true
                            else AppPrefs.setShowNsfw(false)
                        }
                    )
                }
                Spacer(Modifier.height(8.dp))
                Text(if (vi) "Bật/Tắt 15 nguồn tìm mod:" else "Toggle 15 mod sources:", fontWeight = FontWeight.SemiBold)
                ModSource.entries.forEach { src ->
                    val enabled = if (src.nsfwOnly) (prefs.showNsfw && src.key !in prefs.disabledSources)
                    else (src.key !in prefs.disabledSources)
                    Row(
                        modifier = Modifier.fillMaxWidth(),
                        verticalAlignment = Alignment.CenterVertically,
                        horizontalArrangement = Arrangement.SpaceBetween
                    ) {
                        Text("${src.displayName}${if (src.nsfwOnly) " [18+]" else ""}", style = MaterialTheme.typography.bodySmall)
                        Switch(
                            checked = enabled,
                            enabled = !src.nsfwOnly || prefs.showNsfw,
                            onCheckedChange = { AppPrefs.setSourceEnabled(src.key, it) }
                        )
                    }
                }

                Spacer(Modifier.height(8.dp))
                var nexusKey by remember(prefs.nexusApiKey) { mutableStateOf(prefs.nexusApiKey) }
                var cfKey by remember(prefs.curseforgeApiKey) { mutableStateOf(prefs.curseforgeApiKey) }
                OutlinedTextField(
                    value = nexusKey,
                    onValueChange = { nexusKey = it; AppPrefs.setNexusApiKey(it) },
                    label = { Text("Nexus Mods API Key") },
                    visualTransformation = PasswordVisualTransformation(),
                    singleLine = true,
                    shape = RoundedCornerShape(12.dp),
                    modifier = Modifier.fillMaxWidth()
                )
                Spacer(Modifier.height(6.dp))
                OutlinedTextField(
                    value = cfKey,
                    onValueChange = { cfKey = it; AppPrefs.setCurseforgeApiKey(it) },
                    label = { Text("CurseForge API Key") },
                    visualTransformation = PasswordVisualTransformation(),
                    singleLine = true,
                    shape = RoundedCornerShape(12.dp),
                    modifier = Modifier.fillMaxWidth()
                )
            }
        }

        // Group 2: Online Catalogs
        item {
            AccordionGroup(
                title = if (vi) "Danh mục trực tuyến (FPS / Tìm kiếm / Công cụ)" else "Online Catalogs",
                expanded = openGroup == 2,
                onToggle = { openGroup = if (openGroup == 2) -1 else 2 }
            ) {
                fun originLabel(orig: CatalogOrigin): String = when (orig) {
                    CatalogOrigin.ONLINE -> if (vi) "online (trực tuyến)" else "online"
                    CatalogOrigin.CACHE -> if (vi) "cache (bộ nhớ đệm)" else "cache"
                    CatalogOrigin.BUNDLED -> if (vi) "bundled (gói sẵn)" else "bundled"
                }

                Text(
                    text = if (vi) "Trạng thái chung: ${originLabel(catalogSnap.origin)}" else "Overall status: ${originLabel(catalogSnap.origin)}",
                    style = MaterialTheme.typography.bodySmall,
                    fontWeight = FontWeight.SemiBold,
                    color = MaterialTheme.colorScheme.primary
                )
                Spacer(Modifier.height(6.dp))
                CatalogStatusRow(
                    fileName = "fps.json",
                    count = catalogSnap.fpsUnlockers.size,
                    origin = originLabel(catalogSnap.fpsOrigin),
                    vi = vi
                )
                CatalogStatusRow(
                    fileName = "sources.json",
                    count = catalogSnap.sources.size,
                    origin = originLabel(catalogSnap.sourcesOrigin),
                    vi = vi
                )
                CatalogStatusRow(
                    fileName = "tools.json",
                    count = catalogSnap.tools.size,
                    origin = originLabel(catalogSnap.toolsOrigin),
                    vi = vi
                )
                CatalogStatusRow(
                    fileName = "importers.json",
                    count = catalogSnap.importers.size,
                    origin = originLabel(catalogSnap.importersOrigin),
                    vi = vi
                )
                Spacer(Modifier.height(8.dp))
                Button(
                    onClick = {
                        if (!refreshingCatalogs) {
                            scope.launch {
                                refreshingCatalogs = true
                                CatalogRepository.refreshAll(ctx)
                                refreshingCatalogs = false
                                val st = CatalogRepository.snapshot.value.origin.key
                                Toast.makeText(
                                    ctx,
                                    if (vi) "Đã làm mới danh mục ($st)" else "Catalogs refreshed ($st)",
                                    Toast.LENGTH_SHORT
                                ).show()
                            }
                        }
                    },
                    enabled = !refreshingCatalogs,
                    shape = RoundedCornerShape(12.dp),
                    modifier = Modifier.fillMaxWidth()
                ) {
                    Text(
                        if (refreshingCatalogs) "..."
                        else if (vi) "Làm mới danh mục"
                        else "Refresh catalogs"
                    )
                }
            }
        }

        // Group 3: About (8 required items)
        item {
            AccordionGroup(
                title = if (vi) "Giới thiệu ứng dụng" else "About",
                expanded = openGroup == 3,
                onToggle = { openGroup = if (openGroup == 3) -1 else 3 }
            ) {
                // 1. Version
                SettingRow(
                    title = if (vi) "Phiên bản ứng dụng" else "App version",
                    subtitle = "${BuildConfig.VERSION_NAME} (Android ${Build.VERSION.RELEASE} / ABI ${Build.SUPPORTED_ABIS.firstOrNull() ?: "?"}) · Publisher: Yomi-Project"
                ) {}
                // 2. Check update on start
                Row(
                    modifier = Modifier.fillMaxWidth(),
                    verticalAlignment = Alignment.CenterVertically,
                    horizontalArrangement = Arrangement.SpaceBetween
                ) {
                    Text(if (vi) "Kiểm tra cập nhật ứng dụng khi khởi động" else "Check for updates on startup", modifier = Modifier.weight(1f))
                    Switch(
                        checked = prefs.checkUpdateOnStart,
                        onCheckedChange = { AppPrefs.setCheckUpdateOnStart(it) }
                    )
                }
                // 3. Check update now
                OutlinedButton(
                    onClick = {
                        scope.launch {
                            checkingUpdate = true
                            val res = UpdateChecker.checkLatest()
                            checkingUpdate = false
                            res.onSuccess { updateResult = it }
                                .onFailure { Toast.makeText(ctx, it.message ?: "Network error", Toast.LENGTH_SHORT).show() }
                        }
                    },
                    shape = RoundedCornerShape(12.dp),
                    modifier = Modifier.fillMaxWidth()
                ) {
                    Text(if (checkingUpdate) "..." else if (vi) "Kiểm tra cập nhật" else "Check for updates")
                }
                // 4. GitHub Projects Used
                OutlinedButton(
                    onClick = { showCreditsDialog = true },
                    shape = RoundedCornerShape(12.dp),
                    modifier = Modifier.fillMaxWidth()
                ) {
                    Text(if (vi) "Dự án GitHub đã sử dụng" else "GitHub projects used")
                }
                // 5. Report Bug
                OutlinedButton(
                    onClick = {
                        runCatching { ctx.startActivity(Intent(Intent.ACTION_VIEW, Uri.parse(UpdateChecker.ISSUES_URL))) }
                    },
                    shape = RoundedCornerShape(12.dp),
                    modifier = Modifier.fillMaxWidth()
                ) {
                    Text(if (vi) "Báo cáo lỗi" else "Report a bug")
                }
                // 6. Enable Logging
                Row(
                    modifier = Modifier.fillMaxWidth(),
                    verticalAlignment = Alignment.CenterVertically,
                    horizontalArrangement = Arrangement.SpaceBetween
                ) {
                    Text(if (vi) "Bật ghi nhật ký ứng dụng" else "Enable app logging", modifier = Modifier.weight(1f))
                    Switch(
                        checked = prefs.loggingEnabled,
                        onCheckedChange = { AppPrefs.setLoggingEnabled(it) }
                    )
                }
                // 7. View Logs & 8. Share Logs
                Row(horizontalArrangement = Arrangement.spacedBy(8.dp), modifier = Modifier.fillMaxWidth()) {
                    OutlinedButton(
                        onClick = { showLogsDialog = true },
                        shape = RoundedCornerShape(12.dp),
                        modifier = Modifier.weight(1f)
                    ) {
                        Text(if (vi) "Nhật ký ứng dụng" else "App logs")
                    }
                    OutlinedButton(
                        onClick = {
                            runCatching {
                                val f = AppLogger.getOrCreateExportFile(ctx)
                                val uri = FileProvider.getUriForFile(ctx, "${ctx.packageName}.fileprovider", f)
                                val send = Intent(Intent.ACTION_SEND).apply {
                                    type = "text/plain"
                                    putExtra(Intent.EXTRA_STREAM, uri)
                                    addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION)
                                }
                                ctx.startActivity(Intent.createChooser(send, if (vi) "Chia sẻ nhật ký" else "Share logs"))
                            }
                        },
                        shape = RoundedCornerShape(12.dp),
                        modifier = Modifier.weight(1f)
                    ) {
                        Text(if (vi) "Chia sẻ nhật ký" else "Share logs")
                    }
                }
            }
        }

        item { Spacer(Modifier.height(84.dp)) }
    }

    if (showNsfwConfirm) {
        AlertDialog(
            onDismissRequest = { showNsfwConfirm = false },
            title = { Text(if (vi) "Xác nhận nội dung 18+" else "18+ Content Confirmation") },
            text = { Text(if (vi) "Bạn xác nhận đã đủ 18 tuổi để hiển thị nội dung NSFW?" else "Confirm you are 18+ to show NSFW content?") },
            confirmButton = {
                Button(onClick = {
                    AppPrefs.setShowNsfw(true)
                    showNsfwConfirm = false
                }) { Text(if (vi) "Có (18+)" else "Yes (18+)") }
            },
            dismissButton = {
                TextButton(onClick = { showNsfwConfirm = false }) { Text(if (vi) "Không" else "No") }
            }
        )
    }

    if (showCreditsDialog) {
        val entries = remember { CreditsRepository.loadCredits(ctx) }
        var filter by remember { mutableStateOf("") }
        val filtered = remember(entries, filter) {
            if (filter.isBlank()) entries
            else entries.filter {
                it.project.contains(filter, true) ||
                    it.author.contains(filter, true) ||
                    it.group.contains(filter, true) ||
                    it.license.contains(filter, true)
            }
        }
        AlertDialog(
            onDismissRequest = { showCreditsDialog = false },
            title = { Text(if (vi) "Dự án GitHub đã sử dụng (${filtered.size})" else "GitHub Projects Used (${filtered.size})") },
            text = {
                Column(modifier = Modifier.height(380.dp)) {
                    OutlinedTextField(
                        value = filter,
                        onValueChange = { filter = it },
                        singleLine = true,
                        shape = RoundedCornerShape(12.dp),
                        placeholder = { Text(if (vi) "Lọc theo tên, tác giả, giấy phép..." else "Filter...") },
                        modifier = Modifier.fillMaxWidth()
                    )
                    Spacer(Modifier.height(8.dp))
                    LazyColumn(verticalArrangement = Arrangement.spacedBy(6.dp)) {
                        items(filtered) { c ->
                            Surface(
                                shape = RoundedCornerShape(10.dp),
                                color = MaterialTheme.colorScheme.surfaceVariant.copy(alpha = 0.5f),
                                modifier = Modifier.fillMaxWidth().clickable {
                                    if (c.url.isNotBlank()) runCatching { ctx.startActivity(Intent(Intent.ACTION_VIEW, Uri.parse(c.url))) }
                                }
                            ) {
                                Column(modifier = Modifier.padding(8.dp)) {
                                    Text(c.project, fontWeight = FontWeight.SemiBold, style = MaterialTheme.typography.bodySmall)
                                    Text("${c.author} · ${c.license} · ${c.status}", style = MaterialTheme.typography.labelSmall, color = MaterialTheme.colorScheme.primary)
                                    val note = if (vi) c.noteVi else c.noteEn
                                    if (note.isNotBlank()) Text(note, style = MaterialTheme.typography.labelSmall)
                                }
                            }
                        }
                    }
                }
            },
            confirmButton = { TextButton(onClick = { showCreditsDialog = false }) { Text(if (vi) "Đóng" else "Close") } }
        )
    }

    if (showLogsDialog) {
        var logText by remember { mutableStateOf(AppLogger.readLogs()) }
        AlertDialog(
            onDismissRequest = { showLogsDialog = false },
            title = { Text(if (vi) "Nhật ký ứng dụng" else "App Logs") },
            text = {
                Column(modifier = Modifier.height(340.dp).verticalScroll(rememberScrollState())) {
                    Text(
                        text = logText.ifBlank { if (vi) "(Nhật ký trống)" else "(No logs)" },
                        style = MaterialTheme.typography.labelSmall
                    )
                }
            },
            confirmButton = {
                TextButton(onClick = {
                    AppLogger.clearLogs()
                    logText = ""
                }) { Text(if (vi) "Xoá" else "Clear") }
            },
            dismissButton = {
                TextButton(onClick = { showLogsDialog = false }) { Text(if (vi) "Đóng" else "Close") }
            }
        )
    }

    if (showGuideDialog) {
        val guide = remember { CreditsRepository.loadExtensionGuide(ctx) }
        AlertDialog(
            onDismissRequest = { showGuideDialog = false },
            title = { Text(if (vi) "Hướng dẫn tạo Extension" else "Extension Authoring Guide") },
            text = {
                Column(modifier = Modifier.height(380.dp).verticalScroll(rememberScrollState())) {
                    Text(guide, style = MaterialTheme.typography.bodySmall)
                }
            },
            confirmButton = { TextButton(onClick = { showGuideDialog = false }) { Text(if (vi) "Đóng" else "Close") } }
        )
    }

    updateResult?.let { (info, isNewer) ->
        AlertDialog(
            onDismissRequest = { updateResult = null },
            title = { Text(if (isNewer) (if (vi) "Có bản cập nhật ${info.version}" else "Update ${info.version} available") else (if (vi) "Đã là bản mới nhất" else "Up to date")) },
            text = {
                Text(
                    if (isNewer) (if (vi) "Phiên bản hiện tại: ${BuildConfig.VERSION_NAME}\nBản mới: ${info.version}\nTải và cài đặt APK phù hợp thiết bị?" else "Current: ${BuildConfig.VERSION_NAME}\nLatest: ${info.version}\nDownload matching APK?")
                    else (if (vi) "Bạn đang dùng phiên bản mới nhất (${BuildConfig.VERSION_NAME})." else "You are on the latest version (${BuildConfig.VERSION_NAME}).")
                )
            },
            confirmButton = {
                if (isNewer && info.apkUrl != null) {
                    Button(onClick = {
                        YomiDownloadManager.enqueueApkUpdateDownload(ctx, info.apkName ?: "YomiGameModLauncher-${info.version}.apk", info.apkUrl, info.htmlUrl)
                        updateResult = null
                    }) { Text(if (vi) "Tải & Cài đặt" else "Download & Install") }
                } else {
                    TextButton(onClick = { updateResult = null }) { Text("OK") }
                }
            },
            dismissButton = {
                if (isNewer) {
                    TextButton(onClick = {
                        runCatching { ctx.startActivity(Intent(Intent.ACTION_VIEW, Uri.parse(info.htmlUrl))) }
                        updateResult = null
                    }) { Text(if (vi) "Mở Releases" else "Open Releases") }
                }
            }
        )
    }
}

@Composable
private fun CatalogStatusRow(
    fileName: String,
    count: Int,
    origin: String,
    vi: Boolean
) {
    Row(
        modifier = Modifier
            .fillMaxWidth()
            .padding(vertical = 2.dp),
        horizontalArrangement = Arrangement.SpaceBetween,
        verticalAlignment = Alignment.CenterVertically
    ) {
        Text(
            text = "$fileName ($count ${if (vi) "mục" else "items"})",
            style = MaterialTheme.typography.bodySmall,
            fontWeight = FontWeight.Medium
        )
        Text(
            text = origin,
            style = MaterialTheme.typography.labelSmall,
            color = MaterialTheme.colorScheme.onSurfaceVariant
        )
    }
}

@Composable
private fun AccordionGroup(
    title: String,
    expanded: Boolean,
    onToggle: () -> Unit,
    content: @Composable () -> Unit
) {
    Surface(
        shape = RoundedCornerShape(16.dp),
        color = MaterialTheme.colorScheme.surface,
        border = BorderStroke(1.dp, MaterialTheme.colorScheme.outline.copy(alpha = 0.5f)),
        modifier = Modifier.fillMaxWidth()
    ) {
        Column(modifier = Modifier.padding(12.dp)) {
            Row(
                modifier = Modifier
                    .fillMaxWidth()
                    .clickable(onClick = onToggle),
                verticalAlignment = Alignment.CenterVertically,
                horizontalArrangement = Arrangement.SpaceBetween
            ) {
                Text(
                    text = "${if (expanded) "▾" else "▸"}  $title",
                    style = MaterialTheme.typography.titleSmall,
                    fontWeight = FontWeight.Bold
                )
                Text(
                    text = if (expanded) "−" else "+",
                    style = MaterialTheme.typography.titleMedium,
                    color = MaterialTheme.colorScheme.primary
                )
            }
            if (expanded) {
                Spacer(Modifier.height(10.dp))
                content()
            }
        }
    }
}

@Composable
private fun SettingRow(
    title: String,
    subtitle: String,
    action: @Composable () -> Unit
) {
    Column(modifier = Modifier.fillMaxWidth().padding(vertical = 4.dp)) {
        Text(title, style = MaterialTheme.typography.bodyMedium, fontWeight = FontWeight.Medium)
        if (subtitle.isNotBlank()) {
            Text(
                subtitle,
                style = MaterialTheme.typography.labelSmall,
                color = MaterialTheme.colorScheme.onSurfaceVariant,
                maxLines = 2,
                overflow = TextOverflow.Ellipsis
            )
        }
        Spacer(Modifier.height(4.dp))
        action()
    }
}
