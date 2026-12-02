package com.yomiproject.gamemodlauncher.data

import android.os.Build
import com.yomiproject.gamemodlauncher.BuildConfig
import com.yomiproject.gamemodlauncher.core.AppLogger
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.withContext
import org.json.JSONObject

object UpdateChecker {
    const val LATEST_RELEASE_API = "https://api.github.com/repos/YomiHub-Project/Yomi-Game-Mode/releases/latest"
    const val RELEASES_PAGE = "https://github.com/YomiHub-Project/Yomi-Game-Mode/releases"
    const val ISSUES_URL = "https://github.com/YomiHub-Project/Yomi-Game-Mode/issues"

    suspend fun checkLatest(): Result<Pair<ReleaseInfo, Boolean>> = withContext(Dispatchers.IO) {
        runCatching {
            val raw = HttpClientProvider.getText(LATEST_RELEASE_API)
            val obj = JSONObject(raw)
            val tag = obj.optString("tag_name")
            val ver = tag.removePrefix("v")
            val htmlUrl = obj.optString("html_url").ifBlank { RELEASES_PAGE }
            val notes = obj.optString("body")
            val assets = obj.optJSONArray("assets")

            val preferredAbis = Build.SUPPORTED_ABIS.toList()
            var pickedUrl: String? = null
            var pickedName: String? = null
            var pickedSize = 0L

            if (assets != null) {
                for (abi in preferredAbis) {
                    for (i in 0 until assets.length()) {
                        val a = assets.optJSONObject(i) ?: continue
                        val name = a.optString("name")
                        if (name.endsWith(".apk", true) && name.contains(abi, true)) {
                            pickedUrl = a.optString("browser_download_url")
                            pickedName = name
                            pickedSize = a.optLong("size", 0L)
                            break
                        }
                    }
                    if (pickedUrl != null) break
                }
            }
            val info = ReleaseInfo(tag, ver, htmlUrl, notes, pickedUrl, pickedName, pickedSize)
            val isNewer = ExtensionRepository.compareVersions(ver, BuildConfig.VERSION_NAME) > 0
            AppLogger.info("Update check: current=${BuildConfig.VERSION_NAME}, latest=$ver, newer=$isNewer")
            info to isNewer
        }.onFailure {
            AppLogger.warn("Update check failed: ${it.message}")
        }
    }

    fun pickBestAbiAsset(assetNames: List<String>, supportedAbis: List<String>): String? {
        for (abi in supportedAbis) {
            val match = assetNames.firstOrNull { it.endsWith(".apk", true) && it.contains(abi, true) }
            if (match != null) return match
        }
        return null
    }
}
