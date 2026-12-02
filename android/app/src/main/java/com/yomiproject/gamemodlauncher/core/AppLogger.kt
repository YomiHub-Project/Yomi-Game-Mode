package com.yomiproject.gamemodlauncher.core

import android.content.Context
import java.io.File
import java.io.PrintWriter
import java.io.StringWriter
import java.text.SimpleDateFormat
import java.util.Date
import java.util.Locale

object AppLogger {
    private var logDir: File? = null
    private val lock = Any()
    private val dayFmt = SimpleDateFormat("yyyyMMdd", Locale.US)
    private val tsFmt = SimpleDateFormat("HH:mm:ss.SSS", Locale.US)

    fun init(context: Context) {
        val dir = File(context.filesDir, "logs")
        if (!dir.exists()) dir.mkdirs()
        logDir = dir
    }

    private fun currentLogFile(): File? {
        val dir = logDir ?: return null
        return File(dir, "yomi-${dayFmt.format(Date())}.log")
    }

    fun info(msg: String) = write("INFO", msg, force = false)
    fun warn(msg: String) = write("WARN", msg, force = false)
    fun error(msg: String, t: Throwable? = null) = write("ERROR", formatThrowable(msg, t), force = true)
    fun crash(msg: String, t: Throwable? = null) = write("CRASH", formatThrowable(msg, t), force = true)

    private fun formatThrowable(msg: String, t: Throwable?): String {
        if (t == null) return msg
        val sw = StringWriter()
        t.printStackTrace(PrintWriter(sw))
        return "$msg\n$sw"
    }

    private fun write(level: String, msg: String, force: Boolean) {
        if (!force && !AppPrefs.state.value.loggingEnabled) return
        val line = "[${tsFmt.format(Date())}] [$level] $msg\n"
        synchronized(lock) {
            try {
                val f = currentLogFile() ?: return
                f.appendText(line, Charsets.UTF_8)
            } catch (_: Throwable) {
            }
        }
    }

    fun readLogs(): String {
        val dir = logDir ?: return ""
        synchronized(lock) {
            val files = dir.listFiles()?.filter { it.isFile && it.name.endsWith(".log") }
                ?.sortedBy { it.name } ?: return ""
            if (files.isEmpty()) return ""
            val latest = files.last()
            return try {
                val text = latest.readText(Charsets.UTF_8)
                if (text.length > 120_000) text.takeLast(120_000) else text
            } catch (_: Throwable) {
                ""
            }
        }
    }

    fun getOrCreateExportFile(context: Context): File {
        val dir = logDir ?: File(context.filesDir, "logs").apply { mkdirs() }
        val f = currentLogFile() ?: File(dir, "yomi-log.log")
        if (!f.exists()) f.writeText("[${tsFmt.format(Date())}] [INFO] Log initialized\n", Charsets.UTF_8)
        return f
    }

    fun clearLogs() {
        val dir = logDir ?: return
        synchronized(lock) {
            dir.listFiles()?.forEach { runCatching { it.delete() } }
        }
    }
}
