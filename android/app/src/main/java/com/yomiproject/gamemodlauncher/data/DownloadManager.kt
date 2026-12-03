package com.yomiproject.gamemodlauncher.data

import android.content.Context
import android.content.Intent
import androidx.core.app.NotificationCompat
import androidx.core.content.FileProvider
import androidx.work.CoroutineWorker
import androidx.work.Data
import androidx.work.ForegroundInfo
import androidx.work.OneTimeWorkRequestBuilder
import androidx.work.WorkManager
import androidx.work.WorkerParameters
import com.yomiproject.gamemodlauncher.R
import com.yomiproject.gamemodlauncher.YomiApp
import com.yomiproject.gamemodlauncher.core.AppLogger
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow
import okhttp3.Request
import java.io.File
import java.io.FileOutputStream
import java.util.UUID
import java.util.concurrent.ConcurrentHashMap

object YomiDownloadManager {
    private val _tasks = MutableStateFlow<List<DownloadTask>>(emptyList())
    val tasks: StateFlow<List<DownloadTask>> = _tasks.asStateFlow()

    private val pausedFlags = ConcurrentHashMap<String, Boolean>()
    private val cancelledFlags = ConcurrentHashMap<String, Boolean>()

    fun enqueueModDownload(
        context: Context,
        fileName: String,
        url: String,
        modPageUrl: String,
        gameId: String,
        modId: String,
        sourceKey: String,
        cookie: String = "",
        userAgent: String = ""
    ): String {
        return enqueueInternal(
            context = context,
            fileName = fileName,
            url = url,
            modPageUrl = modPageUrl,
            gameId = gameId,
            modId = modId,
            sourceKey = sourceKey,
            installToModLibrary = true,
            cookie = cookie,
            userAgent = userAgent
        )
    }

    fun enqueueApkUpdateDownload(context: Context, fileName: String, url: String, releaseUrl: String): String {
        return enqueueInternal(
            context = context,
            fileName = fileName,
            url = url,
            modPageUrl = releaseUrl,
            gameId = "__self_update__",
            modId = "app_update",
            sourceKey = "github",
            installToModLibrary = false
        )
    }

    private fun enqueueInternal(
        context: Context,
        fileName: String,
        url: String,
        modPageUrl: String,
        gameId: String,
        modId: String,
        sourceKey: String,
        installToModLibrary: Boolean,
        cookie: String = "",
        userAgent: String = ""
    ): String {
        val id = UUID.randomUUID().toString()
        val destFile = File(File(context.filesDir, "downloads").apply { mkdirs() }, "${id}_${ModRepository.sanitizeName(fileName)}")
        val task = DownloadTask(
            id = id,
            fileName = fileName,
            url = url,
            modPageUrl = modPageUrl,
            gameId = gameId,
            modId = modId,
            sourceKey = sourceKey,
            status = DownloadStatus.QUEUED,
            installToModLibrary = installToModLibrary,
            localDestPath = destFile.absolutePath,
            cookie = cookie,
            userAgent = userAgent
        )
        _tasks.value = _tasks.value + task
        pausedFlags[id] = false
        cancelledFlags[id] = false

        val data = Data.Builder()
            .putString("taskId", id)
            .build()
        val req = OneTimeWorkRequestBuilder<DownloadWorker>()
            .setInputData(data)
            .addTag(id)
            .build()
        WorkManager.getInstance(context).enqueue(req)
        AppLogger.info("Enqueued download: $fileName ($url)")
        return id
    }

    fun pause(id: String) {
        pausedFlags[id] = true
        updateTask(id) { it.copy(status = DownloadStatus.PAUSED, speedBytesPerSec = 0) }
    }

    fun resume(context: Context, id: String) {
        val t = _tasks.value.firstOrNull { it.id == id } ?: return
        pausedFlags[id] = false
        cancelledFlags[id] = false
        updateTask(id) { it.copy(status = DownloadStatus.QUEUED, error = null) }
        val req = OneTimeWorkRequestBuilder<DownloadWorker>()
            .setInputData(Data.Builder().putString("taskId", id).build())
            .addTag(id)
            .build()
        WorkManager.getInstance(context).enqueue(req)
    }

    fun cancel(context: Context, id: String) {
        cancelledFlags[id] = true
        WorkManager.getInstance(context).cancelAllWorkByTag(id)
        val t = _tasks.value.firstOrNull { it.id == id }
        if (t != null) {
            runCatching { File("${t.localDestPath}.part").delete() }
            runCatching { File(t.localDestPath).delete() }
        }
        updateTask(id) { it.copy(status = DownloadStatus.CANCELLED, speedBytesPerSec = 0) }
    }

    fun dismiss(id: String) {
        _tasks.value = _tasks.value.filterNot { it.id == id }
    }

    internal fun isPaused(id: String): Boolean = pausedFlags[id] == true
    internal fun isCancelled(id: String): Boolean = cancelledFlags[id] == true

    internal fun getTask(id: String): DownloadTask? = _tasks.value.firstOrNull { it.id == id }

    internal fun updateTask(id: String, transform: (DownloadTask) -> DownloadTask) {
        _tasks.value = _tasks.value.map { if (it.id == id) transform(it) else it }
    }
}

class DownloadWorker(
    private val appContext: Context,
    params: WorkerParameters
) : CoroutineWorker(appContext, params) {

    override suspend fun doWork(): Result {
        val id = inputData.getString("taskId") ?: return Result.failure()
        val task = YomiDownloadManager.getTask(id) ?: return Result.failure()

        runCatching { setForeground(createForegroundInfo(task.fileName, 0)) }
        YomiDownloadManager.updateTask(id) { it.copy(status = DownloadStatus.RUNNING, error = null) }

        val destFile = File(task.localDestPath)
        val partFile = File("${task.localDestPath}.part")
        val existingBytes = if (partFile.exists()) partFile.length() else 0L

        return try {
            val ua = task.userAgent.ifBlank { HttpClientProvider.userAgent }
            val reqBuilder = Request.Builder()
                .url(task.url)
                .header("User-Agent", ua)
            if (task.cookie.isNotBlank()) {
                reqBuilder.header("Cookie", task.cookie)
            }
            if (existingBytes > 0) {
                reqBuilder.header("Range", "bytes=$existingBytes-")
            }
            HttpClientProvider.client.newCall(reqBuilder.build()).execute().use { resp ->
                if (!resp.isSuccessful && resp.code != 206) {
                    throw IllegalStateException("HTTP ${resp.code}")
                }
                val isResume = resp.code == 206 && existingBytes > 0
                val body = resp.body ?: throw IllegalStateException("Empty response body")
                val contentLen = body.contentLength()
                val total = if (contentLen > 0) (if (isResume) existingBytes + contentLen else contentLen) else -1L
                var downloaded = if (isResume) existingBytes else 0L

                FileOutputStream(partFile, isResume).use { fos ->
                    body.byteStream().use { ins ->
                        val buf = ByteArray(32768)
                        var lastTick = System.currentTimeMillis()
                        var bytesSinceTick = 0L
                        while (true) {
                            if (YomiDownloadManager.isCancelled(id)) {
                                return Result.failure()
                            }
                            if (YomiDownloadManager.isPaused(id)) {
                                return Result.success()
                            }
                            val r = ins.read(buf)
                            if (r <= 0) break
                            fos.write(buf, 0, r)
                            downloaded += r
                            bytesSinceTick += r
                            val now = System.currentTimeMillis()
                            if (now - lastTick >= 250L) {
                                val dt = maxOf(1L, now - lastTick)
                                val speed = (bytesSinceTick * 1000L) / dt
                                YomiDownloadManager.updateTask(id) {
                                    it.copy(
                                        bytesDownloaded = downloaded,
                                        totalBytes = total,
                                        speedBytesPerSec = speed,
                                        status = DownloadStatus.RUNNING
                                    )
                                }
                                if (total > 0) {
                                    val pct = ((downloaded * 100) / total).toInt().coerceIn(0, 100)
                                    runCatching { setForeground(createForegroundInfo(task.fileName, pct)) }
                                }
                                lastTick = now
                                bytesSinceTick = 0L
                            }
                        }
                    }
                }
                if (destFile.exists()) destFile.delete()
                if (!partFile.renameTo(destFile)) {
                    partFile.copyTo(destFile, overwrite = true)
                    partFile.delete()
                }
            }

            if (task.installToModLibrary) {
                ModRepository.importArchiveFile(
                    context = appContext,
                    gameId = task.gameId,
                    archiveFile = destFile,
                    originalName = task.fileName,
                    sourceUrl = task.modPageUrl,
                    downloadPageUrl = task.url,
                    modId = task.modId,
                    sourceKey = task.sourceKey
                )
                destFile.delete()
            } else if (task.gameId == "__self_update__" && destFile.name.endsWith(".apk", true)) {
                launchApkInstaller(appContext, destFile)
            }

            YomiDownloadManager.updateTask(id) {
                it.copy(
                    status = DownloadStatus.COMPLETED,
                    bytesDownloaded = maxOf(it.bytesDownloaded, destFile.length()),
                    totalBytes = if (it.totalBytes > 0) it.totalBytes else destFile.length(),
                    speedBytesPerSec = 0
                )
            }
            AppLogger.info("Download completed: ${task.fileName}")
            Result.success()
        } catch (t: Throwable) {
            AppLogger.error("Download failed (${task.fileName}): ${t.message}", t)
            YomiDownloadManager.updateTask(id) {
                it.copy(status = DownloadStatus.FAILED, error = t.message ?: "Download error", speedBytesPerSec = 0)
            }
            Result.failure()
        }
    }

    private fun launchApkInstaller(context: Context, apkFile: File) {
        runCatching {
            val uri = FileProvider.getUriForFile(context, "${context.packageName}.fileprovider", apkFile)
            val intent = Intent(Intent.ACTION_VIEW).apply {
                setDataAndType(uri, "application/vnd.android.package-archive")
                addFlags(Intent.FLAG_ACTIVITY_NEW_TASK or Intent.FLAG_GRANT_READ_URI_PERMISSION)
            }
            context.startActivity(intent)
        }.onFailure {
            AppLogger.error("Cannot open APK installer: ${it.message}", it)
        }
    }

    private fun createForegroundInfo(name: String, pct: Int): ForegroundInfo {
        val notif = NotificationCompat.Builder(appContext, YomiApp.DOWNLOAD_CHANNEL_ID)
            .setSmallIcon(R.mipmap.ic_launcher)
            .setContentTitle("Yomi-Game Mod Launcher")
            .setContentText("$name ($pct%)")
            .setProgress(100, pct, pct == 0)
            .setOngoing(true)
            .build()
        return ForegroundInfo(name.hashCode(), notif)
    }
}
