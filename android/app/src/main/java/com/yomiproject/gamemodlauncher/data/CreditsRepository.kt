package com.yomiproject.gamemodlauncher.data

import android.content.Context
import org.json.JSONObject

object CreditsRepository {
    fun loadCredits(context: Context): List<CreditEntry> {
        return runCatching {
            val raw = context.assets.open("credits.json").bufferedReader(Charsets.UTF_8).use { it.readText() }
            val arr = JSONObject(raw).optJSONArray("entries") ?: return emptyList()
            val list = mutableListOf<CreditEntry>()
            for (i in 0 until arr.length()) {
                val o = arr.optJSONObject(i) ?: continue
                list.add(
                    CreditEntry(
                        group = o.optString("group"),
                        project = o.optString("project"),
                        author = o.optString("author"),
                        url = o.optString("url"),
                        license = o.optString("license"),
                        status = o.optString("status"),
                        noteVi = o.optString("noteVi"),
                        noteEn = o.optString("noteEn")
                    )
                )
            }
            list
        }.getOrDefault(emptyList())
    }

    fun loadExtensionGuide(context: Context): String {
        return runCatching {
            context.assets.open("EXTENSION_GUIDE.md").bufferedReader(Charsets.UTF_8).use { it.readText() }
        }.getOrDefault("Extension guide not found in assets.")
    }
}
