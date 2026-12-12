package com.yomiproject.gamemodlauncher.ui.screens

import android.annotation.SuppressLint
import android.content.Intent
import android.net.Uri
import android.webkit.CookieManager
import android.webkit.URLUtil
import android.webkit.WebView
import android.webkit.WebViewClient
import android.widget.Toast
import androidx.compose.foundation.BorderStroke
import androidx.compose.foundation.clickable
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.LazyRow
import androidx.compose.foundation.lazy.items
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.verticalScroll
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.automirrored.filled.ArrowBack
import androidx.compose.material.icons.automirrored.filled.ArrowForward
import androidx.compose.material.icons.filled.Refresh
import androidx.compose.material.icons.filled.Search
import androidx.compose.material3.AlertDialog
import androidx.compose.material3.Button
import androidx.compose.material3.CircularProgressIndicator
import androidx.compose.material3.DropdownMenu
import androidx.compose.material3.DropdownMenuItem
import androidx.compose.material3.FilterChip
import androidx.compose.material3.Icon
import androidx.compose.material3.IconButton
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.OutlinedButton
import androidx.compose.material3.OutlinedTextField
import androidx.compose.material3.Surface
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
import androidx.compose.runtime.rememberUpdatedState
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.layout.ContentScale
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.dp
import androidx.compose.ui.viewinterop.AndroidView
import coil.compose.AsyncImage
import com.yomiproject.gamemodlauncher.core.AppLang
import com.yomiproject.gamemodlauncher.core.AppPrefs
import com.yomiproject.gamemodlauncher.data.ExtensionDef
import com.yomiproject.gamemodlauncher.data.ExtensionRepository
import com.yomiproject.gamemodlauncher.data.ModDetail
import com.yomiproject.gamemodlauncher.data.ModSearchItem
import com.yomiproject.gamemodlauncher.data.ModSource
import com.yomiproject.gamemodlauncher.data.SearchRepository
import com.yomiproject.gamemodlauncher.data.SearchSortOrder
import com.yomiproject.gamemodlauncher.data.YomiDownloadManager
import com.yomiproject.gamemodlauncher.ui.components.formatBytes
import kotlinx.coroutines.launch

private fun shouldUseWebView(src: ModSource, ext: ExtensionDef?): Boolean {
    if (!src.hasApi) return true
    if (src == ModSource.GAMEBANANA && (ext?.search?.gameBananaId ?: 0L) <= 0L) return true
    return false
}

@Composable
fun SearchModsScreen(
    lang: AppLang,
    initialGameId: String?,
    modifier: Modifier = Modifier
) {
    val ctx = LocalContext.current
    val scope = rememberCoroutineScope()
    val vi = lang == AppLang.VI

    val installed by ExtensionRepository.installed.collectAsState()
    val prefs by AppPrefs.state.collectAsState()
    val activeExtensions = remember(installed, prefs.disabledExtensionIds) {
        installed.filter { it.id !in prefs.disabledExtensionIds }
    }

    var selectedExt by remember(activeExtensions, initialGameId) {
        mutableStateOf(
            activeExtensions.firstOrNull { it.id == initialGameId }
                ?: activeExtensions.firstOrNull()
        )
    }
    val sources = remember(selectedExt, prefs.disabledSources, prefs.showNsfw) {
        SearchRepository.availableSourcesFor(selectedExt)
    }
    var selectedSource by remember(sources) {
        mutableStateOf(sources.firstOrNull() ?: ModSource.GAMEBANANA)
    }

    var query by remember { mutableStateOf("") }
    var sortOrder by remember { mutableStateOf(SearchSortOrder.UPDATED) }
    var results by remember { mutableStateOf<List<ModSearchItem>>(emptyList()) }
    var loading by remember { mutableStateOf(false) }
    var errorMsg by remember { mutableStateOf<String?>(null) }
    var webViewUrl by remember { mutableStateOf<String?>(null) }

    var detailLoading by remember { mutableStateOf(false) }
    var activeDetail by remember { mutableStateOf<ModDetail?>(null) }

    var gameMenuOpen by remember { mutableStateOf(false) }
    var srcMenuOpen by remember { mutableStateOf(false) }

    fun runSearch() {
        val src = selectedSource
        if (shouldUseWebView(src, selectedExt)) {
            webViewUrl = SearchRepository.buildWebSearchUrl(src, selectedExt, query)
            return
        }
        webViewUrl = null
        scope.launch {
            loading = true
            errorMsg = null
            val res = SearchRepository.searchMods(ctx, src, selectedExt, query, 1, sortOrder)
            loading = false
            res.onSuccess { results = it }
                .onFailure { errorMsg = it.message ?: "Search failed" }
        }
    }

    LaunchedEffect(selectedExt?.id, selectedSource, sortOrder) {
        if (shouldUseWebView(selectedSource, selectedExt)) {
            webViewUrl = SearchRepository.buildWebSearchUrl(selectedSource, selectedExt, query)
        } else if (!selectedSource.requiresApiKey ||
            (selectedSource == ModSource.NEXUS && prefs.nexusApiKey.isNotBlank()) ||
            (selectedSource == ModSource.CURSEFORGE && prefs.curseforgeApiKey.isNotBlank())
        ) {
            runSearch()
        } else {
            webViewUrl = null
            results = emptyList()
            errorMsg = if (vi) "${selectedSource.displayName} cần API key trong Cài đặt" else "${selectedSource.displayName} requires an API key in Settings"
        }
    }

    Column(
        modifier = modifier
            .fillMaxSize()
            .padding(horizontal = 12.dp),
        verticalArrangement = Arrangement.spacedBy(8.dp)
    ) {
        Spacer(Modifier.height(4.dp))
        // Game + Source selectors (rounded)
        Row(
            modifier = Modifier.fillMaxWidth(),
            horizontalArrangement = Arrangement.spacedBy(8.dp)
        ) {
            Box(modifier = Modifier.weight(1f)) {
                OutlinedButton(
                    onClick = { gameMenuOpen = true },
                    shape = RoundedCornerShape(14.dp),
                    modifier = Modifier.fillMaxWidth()
                ) {
                    val label = selectedExt?.let { if (vi) it.nameVi else it.nameEn }
                        ?: if (vi) "Chưa cài game" else "No game"
                    Text(label, maxLines = 1, overflow = TextOverflow.Ellipsis)
                }
                DropdownMenu(expanded = gameMenuOpen, onDismissRequest = { gameMenuOpen = false }) {
                    activeExtensions.forEach { e ->
                        DropdownMenuItem(
                            text = { Text(if (vi) e.nameVi else e.nameEn) },
                            onClick = {
                                selectedExt = e
                                gameMenuOpen = false
                            }
                        )
                    }
                }
            }

            Box(modifier = Modifier.weight(1f)) {
                OutlinedButton(
                    onClick = { srcMenuOpen = true },
                    shape = RoundedCornerShape(14.dp),
                    modifier = Modifier.fillMaxWidth()
                ) {
                    Text(selectedSource.displayName, maxLines = 1, overflow = TextOverflow.Ellipsis)
                }
                DropdownMenu(expanded = srcMenuOpen, onDismissRequest = { srcMenuOpen = false }) {
                    sources.forEach { s ->
                        DropdownMenuItem(
                            text = {
                                val tag = if (s.hasApi) "API" else "Web"
                                Text("${s.displayName} ($tag)")
                            },
                            onClick = {
                                selectedSource = s
                                srcMenuOpen = false
                            }
                        )
                    }
                }
            }
        }

        // Search input + Search + Open Browser
        Row(
            verticalAlignment = Alignment.CenterVertically,
            horizontalArrangement = Arrangement.spacedBy(6.dp),
            modifier = Modifier.fillMaxWidth()
        ) {
            OutlinedTextField(
                value = query,
                onValueChange = { query = it },
                modifier = Modifier.weight(1f),
                singleLine = true,
                shape = RoundedCornerShape(14.dp),
                leadingIcon = { Icon(Icons.Filled.Search, contentDescription = null) },
                placeholder = { Text(if (vi) "Tìm mod..." else "Search mods...") }
            )
            Button(
                onClick = { runSearch() },
                shape = RoundedCornerShape(14.dp)
            ) {
                Text(if (vi) "Tìm" else "Go")
            }
            OutlinedButton(
                onClick = {
                    val url = SearchRepository.buildWebSearchUrl(selectedSource, selectedExt, query)
                    runCatching { ctx.startActivity(Intent(Intent.ACTION_VIEW, Uri.parse(url))) }
                },
                shape = RoundedCornerShape(14.dp)
            ) {
                Text("Web")
            }
        }

        if (!shouldUseWebView(selectedSource, selectedExt)) {
            LazyRow(
                horizontalArrangement = Arrangement.spacedBy(8.dp),
                modifier = Modifier.fillMaxWidth()
            ) {
                items(SearchSortOrder.entries) { order ->
                    FilterChip(
                        selected = sortOrder == order,
                        onClick = { sortOrder = order },
                        label = { Text(if (vi) order.labelVi else order.labelEn) }
                    )
                }
            }
        }

        if (webViewUrl != null) {
            InAppModWebView(
                url = webViewUrl!!,
                lang = lang,
                onOpenExternal = { u ->
                    runCatching { ctx.startActivity(Intent(Intent.ACTION_VIEW, Uri.parse(u))) }
                },
                onDownload = { dlUrl, fileName, pageUrl, cookie, ua ->
                    val gameId = selectedExt?.id
                    if (gameId == null) {
                        Toast.makeText(
                            ctx,
                            if (vi) "Hãy cài và chọn 1 extension game trước" else "Install and select a game extension first",
                            Toast.LENGTH_SHORT
                        ).show()
                    } else {
                        YomiDownloadManager.enqueueModDownload(
                            context = ctx,
                            fileName = fileName,
                            url = dlUrl,
                            modPageUrl = pageUrl,
                            gameId = gameId,
                            modId = "",
                            sourceKey = selectedSource.key,
                            cookie = cookie,
                            userAgent = ua
                        )
                        Toast.makeText(
                            ctx,
                            if (vi) "Đã thêm vào hàng chờ tải: $fileName" else "Queued download: $fileName",
                            Toast.LENGTH_SHORT
                        ).show()
                    }
                },
                modifier = Modifier.weight(1f)
            )
        } else {
            if (loading) {
                Row(
                    modifier = Modifier.fillMaxWidth().padding(12.dp),
                    horizontalArrangement = Arrangement.Center,
                    verticalAlignment = Alignment.CenterVertically
                ) {
                    CircularProgressIndicator(modifier = Modifier.size(22.dp), strokeWidth = 2.dp)
                    Spacer(Modifier.width(8.dp))
                    Text(if (vi) "Đang tìm trên ${selectedSource.displayName}..." else "Searching ${selectedSource.displayName}...")
                }
            }
            if (!errorMsg.isNullOrBlank()) {
                Surface(
                    shape = RoundedCornerShape(12.dp),
                    color = MaterialTheme.colorScheme.errorContainer,
                    modifier = Modifier.fillMaxWidth()
                ) {
                    Text(errorMsg ?: "", modifier = Modifier.padding(10.dp), style = MaterialTheme.typography.bodySmall)
                }
            }

            LazyColumn(
                modifier = Modifier.weight(1f),
                verticalArrangement = Arrangement.spacedBy(8.dp)
            ) {
                items(results, key = { "${it.source.key}_${it.id}" }) { item ->
                    Surface(
                        shape = RoundedCornerShape(14.dp),
                        color = MaterialTheme.colorScheme.surface,
                        border = BorderStroke(1.dp, MaterialTheme.colorScheme.outline.copy(alpha = 0.45f)),
                        modifier = Modifier
                            .fillMaxWidth()
                            .clickable {
                                scope.launch {
                                    detailLoading = true
                                    activeDetail = SearchRepository.getModDetail(ctx, item)
                                    detailLoading = false
                                }
                            }
                    ) {
                        Row(modifier = Modifier.padding(10.dp), verticalAlignment = Alignment.CenterVertically) {
                            if (item.thumbUrl.isNotBlank()) {
                                AsyncImage(
                                    model = item.thumbUrl,
                                    contentDescription = item.name,
                                    modifier = Modifier
                                        .size(64.dp)
                                        .clip(RoundedCornerShape(12.dp)),
                                    contentScale = ContentScale.Crop
                                )
                                Spacer(Modifier.width(10.dp))
                            }
                            Column(modifier = Modifier.weight(1f)) {
                                Row(verticalAlignment = Alignment.CenterVertically) {
                                    Text(
                                        text = item.name,
                                        style = MaterialTheme.typography.bodyMedium,
                                        fontWeight = FontWeight.SemiBold,
                                        maxLines = 1,
                                        overflow = TextOverflow.Ellipsis,
                                        modifier = Modifier.weight(1f, fill = false)
                                    )
                                    if (item.nsfw) {
                                        Spacer(Modifier.width(6.dp))
                                        Text(
                                            text = "[18+]",
                                            color = MaterialTheme.colorScheme.error,
                                            style = MaterialTheme.typography.labelSmall,
                                            fontWeight = FontWeight.Bold
                                        )
                                    }
                                }
                                Text(
                                    text = "${item.author.ifBlank { "Unknown" }} · ↓${item.downloads.takeIf { it > 0 } ?: item.views} · ♥${item.likes}",
                                    style = MaterialTheme.typography.labelSmall,
                                    color = MaterialTheme.colorScheme.onSurfaceVariant
                                )
                                if (item.summary.isNotBlank()) {
                                    Text(
                                        text = item.summary,
                                        style = MaterialTheme.typography.bodySmall,
                                        maxLines = 2,
                                        overflow = TextOverflow.Ellipsis
                                    )
                                }
                            }
                        }
                    }
                }
                item { Spacer(Modifier.height(84.dp)) }
            }
        }
    }

    if (detailLoading) {
        AlertDialog(
            onDismissRequest = {},
            title = { Text(if (vi) "Đang tải chi tiết mod..." else "Loading mod details...") },
            text = { Box(Modifier.fillMaxWidth(), contentAlignment = Alignment.Center) { CircularProgressIndicator() } },
            confirmButton = {}
        )
    }

    activeDetail?.let { d ->
        val previewUrls = remember(d) { d.previewUrls.ifEmpty { d.images } }
        var previewIdx by remember(d) { mutableIntStateOf(0) }
        val safePreviewIdx = if (previewUrls.isEmpty()) 0 else previewIdx.coerceIn(0, previewUrls.lastIndex)
        AlertDialog(
            onDismissRequest = { activeDetail = null },
            title = { Text(d.title, maxLines = 2, overflow = TextOverflow.Ellipsis) },
            text = {
                Column(
                    modifier = Modifier.verticalScroll(rememberScrollState()),
                    verticalArrangement = Arrangement.spacedBy(8.dp)
                ) {
                    if (previewUrls.isNotEmpty()) {
                        AsyncImage(
                            model = previewUrls[safePreviewIdx],
                            contentDescription = d.title,
                            modifier = Modifier
                                .fillMaxWidth()
                                .height(180.dp)
                                .clip(RoundedCornerShape(12.dp)),
                            contentScale = ContentScale.Crop
                        )
                        if (previewUrls.size > 1) {
                            Row(
                                modifier = Modifier.fillMaxWidth(),
                                horizontalArrangement = Arrangement.SpaceBetween,
                                verticalAlignment = Alignment.CenterVertically
                            ) {
                                OutlinedButton(
                                    onClick = {
                                        previewIdx = if (safePreviewIdx > 0) safePreviewIdx - 1 else previewUrls.lastIndex
                                    },
                                    shape = RoundedCornerShape(8.dp)
                                ) { Text("<") }
                                Text(
                                    text = "${safePreviewIdx + 1}/${previewUrls.size}",
                                    style = MaterialTheme.typography.labelMedium,
                                    fontWeight = FontWeight.SemiBold
                                )
                                OutlinedButton(
                                    onClick = {
                                        previewIdx = if (safePreviewIdx < previewUrls.lastIndex) safePreviewIdx + 1 else 0
                                    },
                                    shape = RoundedCornerShape(8.dp)
                                ) { Text(">") }
                            }
                        }
                    }
                    Text(
                        text = buildString {
                            append(if (vi) "Tác giả: " else "Author: "); append(d.author.ifBlank { "?" })
                            if (d.license.isNotBlank()) {
                                append("\n"); append(if (vi) "Giấy phép: " else "License: "); append(d.license)
                            }
                        },
                        style = MaterialTheme.typography.labelMedium,
                        fontWeight = FontWeight.Medium
                    )
                    if (d.description.isNotBlank()) {
                        Text(d.description.take(1200), style = MaterialTheme.typography.bodySmall)
                    }
                    if (d.files.isNotEmpty()) {
                        Text(if (vi) "Tệp tải về:" else "Downloadable files:", fontWeight = FontWeight.SemiBold)
                        d.files.forEach { f ->
                            Button(
                                onClick = {
                                    val gameId = selectedExt?.id
                                    if (gameId == null) {
                                        Toast.makeText(ctx, if (vi) "Hãy cài 1 extension game trước" else "Install a game extension first", Toast.LENGTH_SHORT).show()
                                    } else {
                                        YomiDownloadManager.enqueueModDownload(
                                            context = ctx,
                                            fileName = f.name,
                                            url = f.url,
                                            modPageUrl = d.url,
                                            gameId = gameId,
                                            modId = d.item.id,
                                            sourceKey = d.item.source.key
                                        )
                                        Toast.makeText(ctx, if (vi) "Đã thêm vào hàng chờ tải: ${f.name}" else "Queued: ${f.name}", Toast.LENGTH_SHORT).show()
                                        activeDetail = null
                                    }
                                },
                                shape = RoundedCornerShape(10.dp),
                                modifier = Modifier.fillMaxWidth()
                            ) {
                                Text("${f.name}${if (f.sizeBytes > 0) " (${formatBytes(f.sizeBytes)})" else ""}", maxLines = 1, overflow = TextOverflow.Ellipsis)
                            }
                        }
                    } else {
                        Text(
                            if (vi) "Không có link tải trực tiếp — hãy mở trang web để tải."
                            else "No direct API file link — open the web page to download.",
                            style = MaterialTheme.typography.bodySmall
                        )
                    }
                }
            },
            confirmButton = {
                OutlinedButton(onClick = {
                    if (d.url.isNotBlank()) runCatching { ctx.startActivity(Intent(Intent.ACTION_VIEW, Uri.parse(d.url))) }
                }) { Text(if (vi) "Mở trang web" else "Open web") }
            },
            dismissButton = {
                TextButton(onClick = { activeDetail = null }) { Text(if (vi) "Đóng" else "Close") }
            }
        )
    }
}

@SuppressLint("SetJavaScriptEnabled")
@Composable
fun InAppModWebView(
    url: String,
    lang: AppLang,
    onOpenExternal: (String) -> Unit,
    onDownload: (dlUrl: String, fileName: String, pageUrl: String, cookie: String, userAgent: String) -> Unit = { _, _, _, _, _ -> },
    modifier: Modifier = Modifier
) {
    val vi = lang == AppLang.VI
    var currentUrl by remember(url) { mutableStateOf(url) }
    var lastLoadedPropUrl by remember { mutableStateOf(url) }
    var webViewRef by remember { mutableStateOf<WebView?>(null) }
    var canGoBack by remember { mutableStateOf(false) }
    var canGoForward by remember { mutableStateOf(false) }
    val latestOnDownload by rememberUpdatedState(onDownload)

    Column(modifier = modifier.fillMaxWidth()) {
        Row(
            modifier = Modifier.fillMaxWidth().padding(vertical = 2.dp),
            verticalAlignment = Alignment.CenterVertically
        ) {
            IconButton(
                onClick = { webViewRef?.goBack() },
                enabled = canGoBack,
                modifier = Modifier.size(34.dp)
            ) {
                Icon(
                    imageVector = Icons.AutoMirrored.Filled.ArrowBack,
                    contentDescription = if (vi) "Lùi" else "Back",
                    modifier = Modifier.size(18.dp)
                )
            }
            IconButton(
                onClick = { webViewRef?.goForward() },
                enabled = canGoForward,
                modifier = Modifier.size(34.dp)
            ) {
                Icon(
                    imageVector = Icons.AutoMirrored.Filled.ArrowForward,
                    contentDescription = if (vi) "Tiến" else "Forward",
                    modifier = Modifier.size(18.dp)
                )
            }
            IconButton(
                onClick = { webViewRef?.reload() },
                modifier = Modifier.size(34.dp)
            ) {
                Icon(
                    imageVector = Icons.Filled.Refresh,
                    contentDescription = if (vi) "Tải lại" else "Reload",
                    modifier = Modifier.size(18.dp)
                )
            }
            Spacer(Modifier.width(4.dp))
            Text(
                text = currentUrl,
                style = MaterialTheme.typography.labelSmall,
                maxLines = 1,
                overflow = TextOverflow.Ellipsis,
                modifier = Modifier.weight(1f)
            )
            Spacer(Modifier.width(4.dp))
            TextButton(onClick = { onOpenExternal(currentUrl) }) {
                Text(if (vi) "Mở trình duyệt" else "External browser")
            }
        }
        Surface(
            shape = RoundedCornerShape(14.dp),
            border = BorderStroke(1.dp, MaterialTheme.colorScheme.outline.copy(alpha = 0.4f)),
            modifier = Modifier.fillMaxWidth().weight(1f)
        ) {
            AndroidView(
                factory = { context ->
                    WebView(context).apply {
                        webViewRef = this
                        CookieManager.getInstance().setAcceptCookie(true)
                        CookieManager.getInstance().setAcceptThirdPartyCookies(this, true)
                        settings.javaScriptEnabled = true
                        settings.domStorageEnabled = true
                        webViewClient = object : WebViewClient() {
                            override fun onPageFinished(view: WebView?, loadedUrl: String?) {
                                if (!loadedUrl.isNullOrBlank()) currentUrl = loadedUrl
                                canGoBack = view?.canGoBack() == true
                                canGoForward = view?.canGoForward() == true
                            }
                        }
                        setDownloadListener { dlUrl, ua, contentDisp, mime, _ ->
                            if (dlUrl.isNullOrBlank()) return@setDownloadListener
                            val cookie = runCatching { CookieManager.getInstance().getCookie(dlUrl) }.getOrNull().orEmpty()
                            val guessed = URLUtil.guessFileName(dlUrl, contentDisp, mime).ifBlank { "mod_download.zip" }
                            val pageUrl = this.url ?: currentUrl
                            latestOnDownload(dlUrl, guessed, pageUrl, cookie, ua.orEmpty())
                        }
                        lastLoadedPropUrl = url
                        loadUrl(url)
                    }
                },
                update = { wv ->
                    webViewRef = wv
                    if (url != lastLoadedPropUrl) {
                        lastLoadedPropUrl = url
                        wv.loadUrl(url)
                    }
                },
                modifier = Modifier.fillMaxSize()
            )
        }
        Spacer(Modifier.height(72.dp))
    }
}
