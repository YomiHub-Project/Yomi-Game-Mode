package com.yomiproject.gamemodlauncher.ui.screens

import android.widget.Toast
import androidx.compose.foundation.BorderStroke
import androidx.compose.foundation.background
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
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.AlertDialog
import androidx.compose.material3.Button
import androidx.compose.material3.CircularProgressIndicator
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
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.rememberCoroutineScope
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.layout.ContentScale
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.dp
import coil.compose.AsyncImage
import com.yomiproject.gamemodlauncher.core.AppLang
import com.yomiproject.gamemodlauncher.core.AppPrefs
import com.yomiproject.gamemodlauncher.data.ExtensionCatalogEntry
import com.yomiproject.gamemodlauncher.data.ExtensionRepository
import com.yomiproject.gamemodlauncher.data.ExtensionStore
import com.yomiproject.gamemodlauncher.ui.components.formatBytes
import kotlinx.coroutines.launch

@OptIn(ExperimentalLayoutApi::class)
@Composable
fun ExtensionStoreScreen(
    lang: AppLang,
    onSelectGame: (String) -> Unit,
    modifier: Modifier = Modifier
) {
    val ctx = LocalContext.current
    val scope = rememberCoroutineScope()
    val vi = lang == AppLang.VI

    val installed by ExtensionRepository.installed.collectAsState()
    val catalog by ExtensionRepository.catalog.collectAsState()
    val prefs by AppPrefs.state.collectAsState()

    var loading by remember { mutableStateOf(false) }
    var errorMsg by remember { mutableStateOf<String?>(null) }
    var busyId by remember { mutableStateOf<String?>(null) }
    var showAddRepoDialog by remember { mutableStateOf(false) }
    var storeStats by remember { mutableStateOf(ExtensionStore.getStats()) }

    LaunchedEffect(installed) {
        storeStats = ExtensionStore.getStats()
    }

    LaunchedEffect(Unit) {
        if (catalog.isEmpty()) {
            loading = true
            ExtensionRepository.refreshCatalog().onFailure { errorMsg = it.message }
            loading = false
        }
    }

    val visibleCatalog = remember(catalog, prefs.showNsfw) {
        catalog.filter { prefs.showNsfw || !it.nsfw }
    }

    LazyColumn(
        modifier = modifier
            .fillMaxSize()
            .padding(horizontal = 12.dp),
        verticalArrangement = Arrangement.spacedBy(8.dp)
    ) {
        item {
            Spacer(Modifier.height(4.dp))
            FlowRow(
                modifier = Modifier.fillMaxWidth(),
                horizontalArrangement = Arrangement.spacedBy(8.dp),
                verticalArrangement = Arrangement.spacedBy(6.dp)
            ) {
                Button(
                    onClick = {
                        scope.launch {
                            loading = true
                            errorMsg = null
                            ExtensionRepository.refreshCatalog().onFailure { errorMsg = it.message }
                            loading = false
                        }
                    },
                    shape = RoundedCornerShape(12.dp)
                ) {
                    Text(if (vi) "Làm mới kho" else "Refresh catalog")
                }
                OutlinedButton(
                    onClick = { showAddRepoDialog = true },
                    shape = RoundedCornerShape(12.dp)
                ) {
                    Text(if (vi) "Thêm Repo Extension" else "Add Extension Repo")
                }
                if (visibleCatalog.isNotEmpty()) {
                    OutlinedButton(
                        onClick = {
                            scope.launch {
                                loading = true
                                var ok = 0
                                for (e in visibleCatalog) {
                                    if (ExtensionRepository.installOrUpdate(e).isSuccess) ok++
                                }
                                storeStats = ExtensionStore.getStats()
                                loading = false
                                Toast.makeText(
                                    ctx,
                                    if (vi) "Đã cài/cập nhật $ok/${visibleCatalog.size} extension" else "Installed $ok/${visibleCatalog.size} extensions",
                                    Toast.LENGTH_SHORT
                                ).show()
                            }
                        },
                        shape = RoundedCornerShape(12.dp)
                    ) {
                        Text(if (vi) "Cài tất cả" else "Install all")
                    }
                }
            }
        }

        item {
            Surface(
                shape = RoundedCornerShape(14.dp),
                color = MaterialTheme.colorScheme.surfaceVariant.copy(alpha = 0.45f),
                border = BorderStroke(1.dp, MaterialTheme.colorScheme.outline.copy(alpha = 0.4f)),
                modifier = Modifier.fillMaxWidth()
            ) {
                Row(
                    modifier = Modifier.padding(12.dp),
                    verticalAlignment = Alignment.CenterVertically,
                    horizontalArrangement = Arrangement.spacedBy(10.dp)
                ) {
                    Column(modifier = Modifier.weight(1f)) {
                        Text(
                            text = if (vi) "Kho tệp SHA-256" else "SHA-256 Content Store",
                            style = MaterialTheme.typography.titleSmall,
                            fontWeight = FontWeight.SemiBold
                        )
                        Text(
                            text = if (vi) {
                                "${storeStats.objects} tệp (${formatBytes(storeStats.bytes)}) · ${storeStats.shared} dùng chung · Tiết kiệm ${formatBytes(storeStats.savedBytes)}"
                            } else {
                                "${storeStats.objects} objects (${formatBytes(storeStats.bytes)}) · ${storeStats.shared} shared · Saved ${formatBytes(storeStats.savedBytes)}"
                            },
                            style = MaterialTheme.typography.bodySmall,
                            color = MaterialTheme.colorScheme.onSurfaceVariant
                        )
                    }
                    OutlinedButton(
                        onClick = {
                            val removed = ExtensionStore.gc()
                            storeStats = ExtensionStore.getStats()
                            Toast.makeText(
                                ctx,
                                if (vi) "Đã dọn $removed tệp thừa" else "Cleaned $removed orphaned objects",
                                Toast.LENGTH_SHORT
                            ).show()
                        },
                        shape = RoundedCornerShape(10.dp)
                    ) {
                        Text(if (vi) "Dọn kho (GC)" else "Clean store (GC)")
                    }
                }
            }
        }

        if (loading) {
            item {
                Row(
                    modifier = Modifier.fillMaxWidth().padding(12.dp),
                    horizontalArrangement = Arrangement.Center,
                    verticalAlignment = Alignment.CenterVertically
                ) {
                    CircularProgressIndicator(modifier = Modifier.size(22.dp), strokeWidth = 2.dp)
                    Spacer(Modifier.width(10.dp))
                    Text(if (vi) "Đang tải danh mục extension..." else "Loading extension catalog...")
                }
            }
        }

        if (!errorMsg.isNullOrBlank()) {
            item {
                Surface(
                    shape = RoundedCornerShape(12.dp),
                    color = MaterialTheme.colorScheme.errorContainer,
                    modifier = Modifier.fillMaxWidth()
                ) {
                    Text(
                        text = errorMsg ?: "",
                        color = MaterialTheme.colorScheme.onErrorContainer,
                        modifier = Modifier.padding(10.dp),
                        style = MaterialTheme.typography.bodySmall
                    )
                }
            }
        }

        items(visibleCatalog, key = { it.id }) { entry ->
            val inst = installed.firstOrNull { it.id == entry.id }
            val hasUpdate = inst != null && ExtensionRepository.compareVersions(entry.version, inst.version) > 0
            val isEnabled = entry.id !in prefs.disabledExtensionIds

            Surface(
                shape = RoundedCornerShape(14.dp),
                color = MaterialTheme.colorScheme.surface,
                border = BorderStroke(1.dp, MaterialTheme.colorScheme.outline.copy(alpha = 0.5f)),
                modifier = Modifier.fillMaxWidth()
            ) {
                Row(
                    modifier = Modifier.padding(12.dp),
                    verticalAlignment = Alignment.CenterVertically
                ) {
                    if (entry.iconUrl.isNotBlank()) {
                        AsyncImage(
                            model = entry.iconUrl,
                            contentDescription = entry.nameEn,
                            modifier = Modifier
                                .size(44.dp)
                                .clip(RoundedCornerShape(10.dp)),
                            contentScale = ContentScale.Crop
                        )
                    } else {
                        Box(
                            modifier = Modifier
                                .size(44.dp)
                                .clip(RoundedCornerShape(10.dp))
                                .background(MaterialTheme.colorScheme.primary),
                            contentAlignment = Alignment.Center
                        ) {
                            Text(entry.id.uppercase().take(3), color = Color.White, fontWeight = FontWeight.Bold)
                        }
                    }
                    Spacer(Modifier.width(10.dp))
                    Column(modifier = Modifier.weight(1f)) {
                        Row(verticalAlignment = Alignment.CenterVertically) {
                            Text(
                                text = if (vi) entry.nameVi else entry.nameEn,
                                style = MaterialTheme.typography.bodyLarge,
                                fontWeight = FontWeight.SemiBold
                            )
                            if (entry.nsfw) {
                                Spacer(Modifier.width(6.dp))
                                Text(
                                    text = "[18+]",
                                    color = MaterialTheme.colorScheme.error,
                                    style = MaterialTheme.typography.labelSmall,
                                    fontWeight = FontWeight.Bold
                                )
                            }
                        }
                        val status = when {
                            inst == null -> "v${entry.version}"
                            !isEnabled && hasUpdate -> if (vi) "Đã tắt · ${inst.version} · có bản mới ${entry.version}" else "Disabled · ${inst.version} · update ${entry.version}"
                            !isEnabled -> if (vi) "Đã tắt · v${inst.version}" else "Disabled · v${inst.version}"
                            hasUpdate -> if (vi) "Đã cài ${inst.version} · Có bản mới ${entry.version}" else "Installed ${inst.version} · Update ${entry.version}"
                            else -> if (vi) "Đã cài v${inst.version}" else "Installed v${inst.version}"
                        }
                        Text(
                            text = status,
                            style = MaterialTheme.typography.labelSmall,
                            color = if (hasUpdate) MaterialTheme.colorScheme.primary else MaterialTheme.colorScheme.onSurfaceVariant
                        )
                        val desc = if (vi) entry.descVi else entry.descEn
                        if (desc.isNotBlank()) {
                            Text(
                                text = desc,
                                style = MaterialTheme.typography.bodySmall,
                                color = MaterialTheme.colorScheme.onSurfaceVariant,
                                maxLines = 2,
                                overflow = TextOverflow.Ellipsis
                            )
                        }
                    }
                    Column(horizontalAlignment = Alignment.End, verticalArrangement = Arrangement.spacedBy(4.dp)) {
                        if (inst != null) {
                            Switch(
                                checked = isEnabled,
                                onCheckedChange = { AppPrefs.setExtensionEnabled(entry.id, it) }
                            )
                            Row(horizontalArrangement = Arrangement.spacedBy(4.dp)) {
                                if (hasUpdate) {
                                    Button(
                                        onClick = {
                                            scope.launch {
                                                busyId = entry.id
                                                ExtensionRepository.installOrUpdate(entry)
                                                busyId = null
                                            }
                                        },
                                        enabled = busyId != entry.id,
                                        shape = RoundedCornerShape(10.dp)
                                    ) { Text(if (vi) "Cập nhật" else "Update") }
                                } else {
                                    OutlinedButton(
                                        onClick = { onSelectGame(entry.id) },
                                        shape = RoundedCornerShape(10.dp)
                                    ) { Text(if (vi) "Mở" else "Open") }
                                }
                                TextButton(onClick = {
                                    ExtensionRepository.uninstall(entry.id)
                                    storeStats = ExtensionStore.getStats()
                                }) {
                                    Text(if (vi) "Gỡ" else "Remove", color = MaterialTheme.colorScheme.error)
                                }
                            }
                        } else {
                            Button(
                                onClick = {
                                    scope.launch {
                                        busyId = entry.id
                                        val res = ExtensionRepository.installOrUpdate(entry)
                                        busyId = null
                                        res.onFailure {
                                            Toast.makeText(ctx, it.message ?: "Error", Toast.LENGTH_SHORT).show()
                                        }
                                    }
                                },
                                enabled = busyId != entry.id,
                                shape = RoundedCornerShape(10.dp)
                            ) {
                                Text(if (busyId == entry.id) "..." else if (vi) "Cài đặt" else "Install")
                            }
                        }
                    }
                }
            }
        }

        item { Spacer(Modifier.height(84.dp)) }
    }

    if (showAddRepoDialog) {
        var repoInput by remember { mutableStateOf("") }
        var adding by remember { mutableStateOf(false) }
        AlertDialog(
            onDismissRequest = { showAddRepoDialog = false },
            title = { Text(if (vi) "Thêm Repo Extension" else "Add Extension Repo") },
            text = {
                Column(verticalArrangement = Arrangement.spacedBy(8.dp)) {
                    Text(
                        text = if (vi) "Nhập URL trang kho (extensions.json) hoặc repo GitHub dạng owner/repo:"
                        else "Enter catalog URL (extensions.json) or GitHub repo (owner/repo):",
                        style = MaterialTheme.typography.bodySmall
                    )
                    OutlinedTextField(
                        value = repoInput,
                        onValueChange = { repoInput = it },
                        singleLine = true,
                        shape = RoundedCornerShape(12.dp),
                        placeholder = { Text("owner/repo hoặc https://.../extensions.json") }
                    )
                    if (prefs.customRepos.isNotEmpty()) {
                        Text(if (vi) "Repo đã thêm:" else "Added repos:", fontWeight = FontWeight.SemiBold)
                        prefs.customRepos.forEach { r ->
                            Row(verticalAlignment = Alignment.CenterVertically, modifier = Modifier.fillMaxWidth()) {
                                Text(r, modifier = Modifier.weight(1f), style = MaterialTheme.typography.labelSmall, maxLines = 1, overflow = TextOverflow.Ellipsis)
                                TextButton(onClick = { AppPrefs.removeCustomRepo(r) }) {
                                    Text(if (vi) "Xoá" else "Remove")
                                }
                            }
                        }
                    }
                }
            },
            confirmButton = {
                Button(
                    enabled = !adding && repoInput.isNotBlank(),
                    onClick = {
                        scope.launch {
                            adding = true
                            val res = ExtensionRepository.installFromCustomInput(repoInput)
                            adding = false
                            res.onSuccess {
                                Toast.makeText(ctx, it, Toast.LENGTH_SHORT).show()
                                showAddRepoDialog = false
                            }.onFailure {
                                Toast.makeText(ctx, it.message ?: "Error", Toast.LENGTH_LONG).show()
                            }
                        }
                    }
                ) { Text(if (adding) "..." else if (vi) "Thêm" else "Add") }
            },
            dismissButton = {
                TextButton(onClick = { showAddRepoDialog = false }) { Text(if (vi) "Đóng" else "Close") }
            }
        )
    }
}
