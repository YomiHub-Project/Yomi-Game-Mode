package com.yomiproject.gamemodlauncher.data

import android.content.Context
import android.os.Build
import com.yomiproject.gamemodlauncher.BuildConfig
import com.yomiproject.gamemodlauncher.R
import com.yomiproject.gamemodlauncher.core.AppLogger
import okhttp3.OkHttpClient
import okhttp3.Request
import java.security.KeyStore
import java.security.cert.CertificateFactory
import java.security.cert.X509Certificate
import java.util.concurrent.TimeUnit
import javax.net.ssl.SSLContext
import javax.net.ssl.TrustManagerFactory
import javax.net.ssl.X509TrustManager

object HttpClientProvider {
    val userAgent = "YomiGameModLauncher/${BuildConfig.VERSION_NAME} (Android; +https://github.com/YomiHub-Project/Yomi-Game-Mode)"

    @Volatile
    private var initializedClient: OkHttpClient? = null

    fun init(context: Context) {
        if (initializedClient != null) return
        val builder = OkHttpClient.Builder()
            .connectTimeout(15, TimeUnit.SECONDS)
            .readTimeout(30, TimeUnit.SECONDS)
            .writeTimeout(30, TimeUnit.SECONDS)
            .followRedirects(true)
            .followSslRedirects(true)

        if (Build.VERSION.SDK_INT < Build.VERSION_CODES.O) {
            runCatching {
                val (tm, certCount) = buildCompositeTrustManager(context)
                val ssl = SSLContext.getInstance("TLS")
                ssl.init(null, arrayOf(tm), null)
                builder.sslSocketFactory(ssl.socketFactory, tm)
                AppLogger.info("Installed composite Root CA TrustManager ($certCount certs) for Android ${Build.VERSION.SDK_INT}")
            }.onFailure {
                AppLogger.warn("Composite TrustManager fallback failed: ${it.message}")
            }
        }
        initializedClient = builder.build()
    }

    val client: OkHttpClient
        get() = initializedClient ?: OkHttpClient.Builder()
            .connectTimeout(15, TimeUnit.SECONDS)
            .readTimeout(30, TimeUnit.SECONDS)
            .writeTimeout(30, TimeUnit.SECONDS)
            .followRedirects(true)
            .followSslRedirects(true)
            .build()

    private fun buildCompositeTrustManager(context: Context): Pair<X509TrustManager, Int> {
        val sysTmf = TrustManagerFactory.getInstance(TrustManagerFactory.getDefaultAlgorithm())
        sysTmf.init(null as KeyStore?)
        val sysTm = sysTmf.trustManagers.filterIsInstance<X509TrustManager>().first()

        val ks = KeyStore.getInstance(KeyStore.getDefaultType()).apply { load(null, null) }
        val cf = CertificateFactory.getInstance("X.509")
        val pemText = context.resources.openRawResource(R.raw.extra_roots).bufferedReader(Charsets.UTF_8).use {
            it.readText()
        }
        val blockRegex = Regex("-----BEGIN CERTIFICATE-----[\\s\\S]+?-----END CERTIFICATE-----")
        var idx = 0
        for (match in blockRegex.findAll(pemText)) {
            val block = match.value.trim() + "\n"
            val cert = cf.generateCertificate(block.toByteArray(Charsets.UTF_8).inputStream())
            if (cert is X509Certificate) {
                ks.setCertificateEntry("extra_$idx", cert)
                idx++
            }
        }
        val extraTmf = TrustManagerFactory.getInstance(TrustManagerFactory.getDefaultAlgorithm())
        extraTmf.init(ks)
        val extraTm = extraTmf.trustManagers.filterIsInstance<X509TrustManager>().first()

        val mergedIssuers = (sysTm.acceptedIssuers + extraTm.acceptedIssuers)
        val compositeTm = object : X509TrustManager {
            override fun checkClientTrusted(chain: Array<out X509Certificate>, authType: String) {
                sysTm.checkClientTrusted(chain, authType)
            }

            override fun checkServerTrusted(chain: Array<out X509Certificate>, authType: String) {
                try {
                    sysTm.checkServerTrusted(chain, authType)
                } catch (_: Throwable) {
                    extraTm.checkServerTrusted(chain, authType)
                }
            }

            override fun getAcceptedIssuers(): Array<X509Certificate> = mergedIssuers
        }
        return compositeTm to idx
    }

    fun getText(url: String, headers: Map<String, String> = emptyMap()): String {
        val builder = Request.Builder()
            .url(url)
            .header("User-Agent", userAgent)
            .header("Accept", "application/json, text/plain, */*")
        headers.forEach { (k, v) -> builder.header(k, v) }
        client.newCall(builder.build()).execute().use { resp ->
            val body = resp.body?.string() ?: ""
            if (!resp.isSuccessful) {
                throw IllegalStateException("HTTP ${resp.code} for $url")
            }
            return body
        }
    }
}
