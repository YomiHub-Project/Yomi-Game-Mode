package com.yomiproject.gamemodlauncher

import android.app.Application
import android.app.NotificationChannel
import android.app.NotificationManager
import android.os.Build
import coil.ImageLoader
import coil.ImageLoaderFactory
import coil.decode.GifDecoder
import coil.decode.ImageDecoderDecoder
import com.yomiproject.gamemodlauncher.core.AppLogger
import com.yomiproject.gamemodlauncher.core.AppPrefs
import com.yomiproject.gamemodlauncher.data.CatalogRepository
import com.yomiproject.gamemodlauncher.data.ExtensionStore
import com.yomiproject.gamemodlauncher.data.HttpClientProvider
import org.conscrypt.Conscrypt
import java.security.Security

class YomiApp : Application(), ImageLoaderFactory {
    override fun onCreate() {
        super.onCreate()
        try {
            Security.insertProviderAt(Conscrypt.newProvider(), 1)
        } catch (_: Throwable) {
        }
        AppPrefs.init(this)
        AppLogger.init(this)
        HttpClientProvider.init(this)
        ExtensionStore.init(this)
        CatalogRepository.init(this)
        installCrashHandler()
        createDownloadChannel()
        AppLogger.info("YomiApp started: version=${BuildConfig.VERSION_NAME}, abi=${Build.SUPPORTED_ABIS.firstOrNull()}, sdk=${Build.VERSION.SDK_INT}")
    }

    override fun newImageLoader(): ImageLoader {
        return ImageLoader.Builder(this)
            .components {
                if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.P) {
                    add(ImageDecoderDecoder.Factory())
                } else {
                    add(GifDecoder.Factory())
                }
            }
            .okHttpClient { HttpClientProvider.client }
            .build()
    }

    private fun installCrashHandler() {
        val prev = Thread.getDefaultUncaughtExceptionHandler()
        Thread.setDefaultUncaughtExceptionHandler { thread, throwable ->
            try {
                AppLogger.crash("Uncaught exception on ${thread.name}", throwable)
            } catch (_: Throwable) {
            }
            prev?.uncaughtException(thread, throwable)
        }
    }

    private fun createDownloadChannel() {
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.O) {
            val nm = getSystemService(NotificationManager::class.java)
            val ch = NotificationChannel(
                DOWNLOAD_CHANNEL_ID,
                "Mod Downloads",
                NotificationManager.IMPORTANCE_LOW
            )
            ch.description = "Yomi-Game Mod Launcher background downloads"
            nm?.createNotificationChannel(ch)
        }
    }

    companion object {
        const val DOWNLOAD_CHANNEL_ID = "yomi_downloads"
    }
}
