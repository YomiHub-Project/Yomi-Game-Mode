package com.yomiproject.gamemodlauncher

import android.os.Bundle
import androidx.activity.ComponentActivity
import androidx.activity.compose.BackHandler
import androidx.activity.compose.setContent
import androidx.compose.animation.AnimatedVisibility
import androidx.compose.animation.fadeIn
import androidx.compose.animation.fadeOut
import androidx.compose.animation.slideInHorizontally
import androidx.compose.animation.slideOutHorizontally
import androidx.compose.foundation.background
import androidx.compose.foundation.clickable
import androidx.compose.foundation.interaction.MutableInteractionSource
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxHeight
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.items
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.filled.Menu
import androidx.compose.material.icons.filled.Search
import androidx.compose.material.icons.filled.Settings
import androidx.compose.material3.Button
import androidx.compose.material3.ExperimentalMaterial3Api
import androidx.compose.material3.HorizontalDivider
import androidx.compose.material3.Icon
import androidx.compose.material3.IconButton
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.ModalDrawerSheet
import androidx.compose.material3.NavigationDrawerItem
import androidx.compose.material3.OutlinedButton
import androidx.compose.material3.Scaffold
import androidx.compose.material3.Surface
import androidx.compose.material3.Text
import androidx.compose.material3.TopAppBar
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
import androidx.compose.ui.unit.dp
import coil.compose.AsyncImage
import com.yomiproject.gamemodlauncher.core.AppLang
import com.yomiproject.gamemodlauncher.core.AppPrefs
import com.yomiproject.gamemodlauncher.data.ExtensionRepository
import com.yomiproject.gamemodlauncher.data.UpdateChecker
import com.yomiproject.gamemodlauncher.data.YomiDownloadManager
import com.yomiproject.gamemodlauncher.ui.components.FloatingDownloadBar
import com.yomiproject.gamemodlauncher.ui.screens.ExtensionStoreScreen
import com.yomiproject.gamemodlauncher.ui.screens.GameModsScreen
import com.yomiproject.gamemodlauncher.ui.screens.SearchModsScreen
import com.yomiproject.gamemodlauncher.ui.screens.SettingsScreen
import com.yomiproject.gamemodlauncher.ui.theme.YomiTheme
import com.yomiproject.gamemodlauncher.ui.theme.parseHexColor
import kotlinx.coroutines.launch

sealed class AppRoute {
    data class Game(val id: String) : AppRoute()
    data object Extensions : AppRoute()
    data object Search : AppRoute()
    data object Settings : AppRoute()
}

class MainActivity : ComponentActivity() {
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        ExtensionRepository.init(applicationContext)
        setContent {
            YomiLauncherRoot()
        }
    }
}

@OptIn(ExperimentalMaterial3Api::class)
@Composable
fun YomiLauncherRoot() {
    val ctx = LocalContext.current
    val scope = rememberCoroutineScope()
    val prefs by AppPrefs.state.collectAsState()
    val installed by ExtensionRepository.installed.collectAsState()
    val downloads by YomiDownloadManager.tasks.collectAsState()

    val enabledGames = remember(installed, prefs.disabledExtensionIds) {
        installed.filter { it.id !in prefs.disabledExtensionIds }
    }

    var route by remember {
        mutableStateOf<AppRoute>(
            prefs.selectedGameId?.takeIf { id -> enabledGames.any { it.id == id } }?.let { AppRoute.Game(it) }
                ?: enabledGames.firstOrNull()?.let { AppRoute.Game(it.id) }
                ?: AppRoute.Extensions
        )
    }
    var searchPreselectGame by remember { mutableStateOf<String?>(null) }
    var updateAvailableTag by remember { mutableStateOf<String?>(null) }

    LaunchedEffect(enabledGames) {
        val current = route
        if (current is AppRoute.Game && enabledGames.none { it.id == current.id }) {
            route = enabledGames.firstOrNull()?.let { AppRoute.Game(it.id) } ?: AppRoute.Extensions
        }
    }

    LaunchedEffect(Unit) {
        if (prefs.checkUpdateOnStart) {
            UpdateChecker.checkLatest().onSuccess { (info, isNewer) ->
                if (isNewer) updateAvailableTag = info.version
            }
        }
    }

    val activeGame = (route as? AppRoute.Game)?.let { r -> enabledGames.firstOrNull { it.id == r.id } }
    val accent = activeGame?.let { parseHexColor(it.accentHex) } ?: Color(0xFF5B8DEF)
    val vi = prefs.lang == AppLang.VI

    YomiTheme(themeMode = prefs.themeMode, accentColor = accent) {
        var drawerOpen by remember { mutableStateOf(false) }

        BackHandler(enabled = drawerOpen) {
            drawerOpen = false
        }

        Box(modifier = Modifier.fillMaxSize()) {
            Scaffold(
                topBar = {
                    TopAppBar(
                        title = {
                            val title = when (val r = route) {
                                is AppRoute.Game -> enabledGames.firstOrNull { it.id == r.id }?.let { if (vi) it.nameVi else it.nameEn } ?: "Game"
                                AppRoute.Extensions -> if (vi) "Kho Extension" else "Extension Store"
                                AppRoute.Search -> if (vi) "Tìm mod trực tuyến" else "Search Mods"
                                AppRoute.Settings -> if (vi) "Cài đặt" else "Settings"
                            }
                            Column {
                                Text(title, fontWeight = FontWeight.SemiBold)
                                if (updateAvailableTag != null) {
                                    Text(
                                        text = if (vi) "Có bản mới v$updateAvailableTag" else "Update v$updateAvailableTag available",
                                        style = MaterialTheme.typography.labelSmall,
                                        color = MaterialTheme.colorScheme.primary,
                                        modifier = Modifier.clickable { route = AppRoute.Settings }
                                    )
                                }
                            }
                        },
                        navigationIcon = {
                            IconButton(onClick = { drawerOpen = true }) {
                                Icon(Icons.Filled.Menu, contentDescription = "Menu")
                            }
                        },
                        actions = {
                            IconButton(onClick = {
                                searchPreselectGame = activeGame?.id
                                route = AppRoute.Search
                            }) {
                                Icon(Icons.Filled.Search, contentDescription = "Search")
                            }
                            IconButton(onClick = { route = AppRoute.Settings }) {
                                Icon(Icons.Filled.Settings, contentDescription = "Settings")
                            }
                        }
                    )
                }
            ) { innerPad ->
                Box(
                    modifier = Modifier
                        .fillMaxSize()
                        .padding(innerPad)
                ) {
                    when (val r = route) {
                        is AppRoute.Game -> {
                            val ext = enabledGames.firstOrNull { it.id == r.id }
                            if (ext != null) {
                                GameModsScreen(
                                    ext = ext,
                                    lang = prefs.lang,
                                    onOpenSearchForGame = {
                                        searchPreselectGame = ext.id
                                        route = AppRoute.Search
                                    }
                                )
                            } else {
                                EmptyNoExtensionsBanner(
                                    lang = prefs.lang,
                                    onOpenStore = { route = AppRoute.Extensions },
                                    onInstallAllOfficial = {
                                        scope.launch {
                                            val cat = ExtensionRepository.refreshCatalog().getOrNull().orEmpty()
                                            cat.filter { !it.nsfw }.forEach { ExtensionRepository.installOrUpdate(it) }
                                            enabledGames.firstOrNull()?.let { route = AppRoute.Game(it.id) }
                                        }
                                    }
                                )
                            }
                        }
                        AppRoute.Extensions -> {
                            Column(modifier = Modifier.fillMaxSize()) {
                                if (enabledGames.isEmpty()) {
                                    Surface(
                                        shape = RoundedCornerShape(14.dp),
                                        color = MaterialTheme.colorScheme.primaryContainer.copy(alpha = 0.55f),
                                        modifier = Modifier.fillMaxWidth().padding(horizontal = 12.dp, vertical = 6.dp)
                                    ) {
                                        Text(
                                            text = if (vi) "Chưa có Extension Game Mod. Hãy cài từ Kho Extension bên dưới."
                                            else "No Game Mod Extensions installed yet. Install from the catalog below.",
                                            modifier = Modifier.padding(12.dp),
                                            style = MaterialTheme.typography.bodySmall,
                                            fontWeight = FontWeight.Medium
                                        )
                                    }
                                }
                                ExtensionStoreScreen(
                                    lang = prefs.lang,
                                    onSelectGame = { id ->
                                        AppPrefs.setSelectedGameId(id)
                                        route = AppRoute.Game(id)
                                    }
                                )
                            }
                        }
                        AppRoute.Search -> {
                            SearchModsScreen(
                                lang = prefs.lang,
                                initialGameId = searchPreselectGame
                            )
                        }
                        AppRoute.Settings -> {
                            SettingsScreen(
                                lang = prefs.lang,
                                onOpenExtensionStore = { route = AppRoute.Extensions }
                            )
                        }
                    }

                    FloatingDownloadBar(
                        tasks = downloads,
                        lang = prefs.lang,
                        modifier = Modifier.align(Alignment.BottomCenter)
                    )
                }
            }

            AnimatedVisibility(
                visible = drawerOpen,
                enter = fadeIn(),
                exit = fadeOut()
            ) {
                Box(
                    modifier = Modifier
                        .fillMaxSize()
                        .background(Color.Black.copy(alpha = 0.45f))
                        .clickable(
                            interactionSource = remember { MutableInteractionSource() },
                            indication = null
                        ) { drawerOpen = false }
                )
            }

            AnimatedVisibility(
                visible = drawerOpen,
                enter = slideInHorizontally { -it },
                exit = slideOutHorizontally { -it }
            ) {
                ModalDrawerSheet(modifier = Modifier.width(280.dp).fillMaxHeight()) {
                    Column(modifier = Modifier.padding(16.dp)) {
                        Text(
                            text = "Yomi-Game Mod Launcher",
                            style = MaterialTheme.typography.titleMedium,
                            fontWeight = FontWeight.Bold
                        )
                        Text(
                            text = "v${BuildConfig.VERSION_NAME} · Yomi-Project",
                            style = MaterialTheme.typography.labelSmall,
                            color = MaterialTheme.colorScheme.onSurfaceVariant
                        )
                    }
                    HorizontalDivider()
                    LazyColumn(modifier = Modifier.weight(1f).padding(vertical = 6.dp)) {
                        items(enabledGames, key = { it.id }) { g ->
                            val selected = route == AppRoute.Game(g.id)
                            val gAccent = parseHexColor(g.accentHex)
                            NavigationDrawerItem(
                                label = { Text(if (vi) g.nameVi else g.nameEn, fontWeight = FontWeight.Medium) },
                                selected = selected,
                                onClick = {
                                    AppPrefs.setSelectedGameId(g.id)
                                    route = AppRoute.Game(g.id)
                                    drawerOpen = false
                                },
                                icon = {
                                    if (g.iconUrl.isNotBlank()) {
                                        AsyncImage(
                                            model = g.iconUrl,
                                            contentDescription = g.nameEn,
                                            modifier = Modifier.size(28.dp).clip(RoundedCornerShape(8.dp)),
                                            contentScale = ContentScale.Crop
                                        )
                                    } else {
                                        Box(
                                            modifier = Modifier.size(28.dp).clip(RoundedCornerShape(8.dp)).background(gAccent),
                                            contentAlignment = Alignment.Center
                                        ) {
                                            Text(g.id.uppercase().take(2), color = Color.White, style = MaterialTheme.typography.labelSmall)
                                        }
                                    }
                                },
                                modifier = Modifier.padding(horizontal = 8.dp, vertical = 2.dp)
                            )
                        }
                    }
                    HorizontalDivider()
                    NavigationDrawerItem(
                        label = { Text(if (vi) "Kho Extension" else "Extension Store") },
                        selected = route == AppRoute.Extensions,
                        onClick = {
                            route = AppRoute.Extensions
                            drawerOpen = false
                        },
                        modifier = Modifier.padding(horizontal = 8.dp, vertical = 2.dp)
                    )
                    NavigationDrawerItem(
                        label = { Text(if (vi) "Tìm mod" else "Search Mods") },
                        selected = route == AppRoute.Search,
                        onClick = {
                            searchPreselectGame = activeGame?.id
                            route = AppRoute.Search
                            drawerOpen = false
                        },
                        icon = { Icon(Icons.Filled.Search, contentDescription = null) },
                        modifier = Modifier.padding(horizontal = 8.dp, vertical = 2.dp)
                    )
                    NavigationDrawerItem(
                        label = { Text(if (vi) "Cài đặt" else "Settings") },
                        selected = route == AppRoute.Settings,
                        onClick = {
                            route = AppRoute.Settings
                            drawerOpen = false
                        },
                        icon = { Icon(Icons.Filled.Settings, contentDescription = null) },
                        modifier = Modifier.padding(horizontal = 8.dp, vertical = 2.dp)
                    )
                }
            }
        }
    }
}

@Composable
private fun EmptyNoExtensionsBanner(
    lang: AppLang,
    onOpenStore: () -> Unit,
    onInstallAllOfficial: () -> Unit
) {
    val vi = lang == AppLang.VI
    Column(
        modifier = Modifier.fillMaxSize().padding(24.dp),
        verticalArrangement = Arrangement.Center,
        horizontalAlignment = Alignment.CenterHorizontally
    ) {
        Text(
            text = if (vi) "Chưa có Extension Game Mod" else "No Game Mod Extensions",
            style = MaterialTheme.typography.titleLarge,
            fontWeight = FontWeight.Bold
        )
        Spacer(Modifier.height(8.dp))
        Text(
            text = if (vi) "Mỗi game là một extension tải từ kho Yomi-Website, không nhúng sẵn trong ứng dụng."
            else "Each game is an extension loaded from Yomi-Website, not embedded in the app.",
            style = MaterialTheme.typography.bodyMedium,
            color = MaterialTheme.colorScheme.onSurfaceVariant
        )
        Spacer(Modifier.height(16.dp))
        Row(horizontalArrangement = Arrangement.spacedBy(10.dp)) {
            Button(onClick = onOpenStore, shape = RoundedCornerShape(12.dp)) {
                Text(if (vi) "Mở Kho Extension" else "Open Extension Store")
            }
            OutlinedButton(onClick = onInstallAllOfficial, shape = RoundedCornerShape(12.dp)) {
                Text(if (vi) "Cài tất cả chính thức" else "Install all official")
            }
        }
    }
}
