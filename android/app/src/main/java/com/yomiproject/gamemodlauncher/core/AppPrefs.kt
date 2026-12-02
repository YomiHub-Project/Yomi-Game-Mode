package com.yomiproject.gamemodlauncher.core

import android.content.Context
import android.content.SharedPreferences
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow

enum class ThemeMode { SYSTEM, LIGHT, DARK }
enum class AppLang { VI, EN }

data class PrefsState(
    val lang: AppLang = AppLang.VI,
    val themeMode: ThemeMode = ThemeMode.SYSTEM,
    val storageTreeUri: String? = null,
    val showNsfw: Boolean = false,
    val disabledSources: Set<String> = emptySet(),
    val nexusApiKey: String = "",
    val curseforgeApiKey: String = "",
    val checkUpdateOnStart: Boolean = true,
    val loggingEnabled: Boolean = true,
    val customRepos: List<String> = emptyList(),
    val disabledExtensionIds: Set<String> = emptySet(),
    val selectedGameId: String? = null
)

object AppPrefs {
    private const val PREF_NAME = "yomi_launcher_prefs"
    private lateinit var prefs: SharedPreferences

    private val _state = MutableStateFlow(PrefsState())
    val state: StateFlow<PrefsState> = _state.asStateFlow()

    fun init(context: Context) {
        prefs = context.getSharedPreferences(PREF_NAME, Context.MODE_PRIVATE)
        loadFromPrefs()
    }

    private fun loadFromPrefs() {
        val lang = if (prefs.getString("lang", "vi") == "en") AppLang.EN else AppLang.VI
        val theme = when (prefs.getString("theme", "system")) {
            "light" -> ThemeMode.LIGHT
            "dark" -> ThemeMode.DARK
            else -> ThemeMode.SYSTEM
        }
        val customReposRaw = prefs.getString("custom_repos", "") ?: ""
        val customRepos = customReposRaw.split("\n").map { it.trim() }.filter { it.isNotEmpty() }
        _state.value = PrefsState(
            lang = lang,
            themeMode = theme,
            storageTreeUri = prefs.getString("storage_tree_uri", null),
            showNsfw = prefs.getBoolean("show_nsfw", false),
            disabledSources = prefs.getStringSet("disabled_sources", emptySet())?.toSet() ?: emptySet(),
            nexusApiKey = prefs.getString("nexus_api_key", "") ?: "",
            curseforgeApiKey = prefs.getString("cf_api_key", "") ?: "",
            checkUpdateOnStart = prefs.getBoolean("check_update_start", true),
            loggingEnabled = prefs.getBoolean("logging_enabled", true),
            customRepos = customRepos,
            disabledExtensionIds = prefs.getStringSet("disabled_ext_ids", emptySet())?.toSet() ?: emptySet(),
            selectedGameId = prefs.getString("selected_game_id", null)
        )
    }

    fun setLang(lang: AppLang) {
        prefs.edit().putString("lang", if (lang == AppLang.EN) "en" else "vi").apply()
        _state.value = _state.value.copy(lang = lang)
    }

    fun setTheme(mode: ThemeMode) {
        val v = when (mode) {
            ThemeMode.LIGHT -> "light"
            ThemeMode.DARK -> "dark"
            ThemeMode.SYSTEM -> "system"
        }
        prefs.edit().putString("theme", v).apply()
        _state.value = _state.value.copy(themeMode = mode)
    }

    fun setStorageTreeUri(uri: String?) {
        prefs.edit().putString("storage_tree_uri", uri).apply()
        _state.value = _state.value.copy(storageTreeUri = uri)
    }

    fun setShowNsfw(show: Boolean) {
        prefs.edit().putBoolean("show_nsfw", show).apply()
        _state.value = _state.value.copy(showNsfw = show)
    }

    fun setSourceEnabled(sourceKey: String, enabled: Boolean) {
        val next = _state.value.disabledSources.toMutableSet()
        if (enabled) next.remove(sourceKey) else next.add(sourceKey)
        prefs.edit().putStringSet("disabled_sources", next).apply()
        _state.value = _state.value.copy(disabledSources = next)
    }

    fun isSourceEnabled(sourceKey: String): Boolean {
        val st = _state.value
        if (sourceKey == "ayakamods" && !st.showNsfw) return false
        return sourceKey !in st.disabledSources
    }

    fun setNexusApiKey(key: String) {
        prefs.edit().putString("nexus_api_key", key.trim()).apply()
        _state.value = _state.value.copy(nexusApiKey = key.trim())
    }

    fun setCurseforgeApiKey(key: String) {
        prefs.edit().putString("cf_api_key", key.trim()).apply()
        _state.value = _state.value.copy(curseforgeApiKey = key.trim())
    }

    fun setCheckUpdateOnStart(v: Boolean) {
        prefs.edit().putBoolean("check_update_start", v).apply()
        _state.value = _state.value.copy(checkUpdateOnStart = v)
    }

    fun setLoggingEnabled(v: Boolean) {
        prefs.edit().putBoolean("logging_enabled", v).apply()
        _state.value = _state.value.copy(loggingEnabled = v)
    }

    fun addCustomRepo(urlOrRepo: String) {
        val trimmed = urlOrRepo.trim()
        if (trimmed.isEmpty()) return
        val next = (_state.value.customRepos + trimmed).distinct()
        prefs.edit().putString("custom_repos", next.joinToString("\n")).apply()
        _state.value = _state.value.copy(customRepos = next)
    }

    fun removeCustomRepo(urlOrRepo: String) {
        val next = _state.value.customRepos.filterNot { it == urlOrRepo }
        prefs.edit().putString("custom_repos", next.joinToString("\n")).apply()
        _state.value = _state.value.copy(customRepos = next)
    }

    fun setExtensionEnabled(id: String, enabled: Boolean) {
        val next = _state.value.disabledExtensionIds.toMutableSet()
        if (enabled) next.remove(id) else next.add(id)
        prefs.edit().putStringSet("disabled_ext_ids", next).apply()
        _state.value = _state.value.copy(disabledExtensionIds = next)
    }

    fun setSelectedGameId(id: String?) {
        prefs.edit().putString("selected_game_id", id).apply()
        _state.value = _state.value.copy(selectedGameId = id)
    }
}
