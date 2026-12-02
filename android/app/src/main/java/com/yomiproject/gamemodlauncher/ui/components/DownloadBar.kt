package com.yomiproject.gamemodlauncher.ui.components

import androidx.compose.foundation.background
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.filled.Close
import androidx.compose.material.icons.filled.PlayArrow
import androidx.compose.material3.Icon
import androidx.compose.material3.IconButton
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Surface
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.dp
import com.yomiproject.gamemodlauncher.core.AppLang
import com.yomiproject.gamemodlauncher.data.DownloadStatus
import com.yomiproject.gamemodlauncher.data.DownloadTask
import com.yomiproject.gamemodlauncher.data.YomiDownloadManager

@Composable
fun FloatingDownloadBar(
    tasks: List<DownloadTask>,
    lang: AppLang,
    modifier: Modifier = Modifier
) {
    val active = tasks.lastOrNull {
        it.status == DownloadStatus.RUNNING ||
            it.status == DownloadStatus.QUEUED ||
            it.status == DownloadStatus.PAUSED
    } ?: tasks.lastOrNull() ?: return

    val ctx = LocalContext.current
    val pct = if (active.totalBytes > 0) ((active.bytesDownloaded * 100f) / active.totalBytes).coerceIn(0f, 100f) else 0f

    Surface(
        modifier = modifier
            .fillMaxWidth()
            .padding(horizontal = 12.dp, vertical = 8.dp),
        shape = RoundedCornerShape(16.dp),
        tonalElevation = 6.dp,
        shadowElevation = 6.dp,
        color = MaterialTheme.colorScheme.surfaceVariant
    ) {
        Column(modifier = Modifier.padding(horizontal = 14.dp, vertical = 10.dp)) {
            Row(
                verticalAlignment = Alignment.CenterVertically,
                horizontalArrangement = Arrangement.SpaceBetween,
                modifier = Modifier.fillMaxWidth()
            ) {
                Column(modifier = Modifier.weight(1f)) {
                    Text(
                        text = active.fileName,
                        style = MaterialTheme.typography.bodyMedium,
                        fontWeight = FontWeight.SemiBold,
                        maxLines = 1,
                        overflow = TextOverflow.Ellipsis
                    )
                    val statusText = when (active.status) {
                        DownloadStatus.QUEUED -> if (lang == AppLang.VI) "Đang chờ..." else "Queued..."
                        DownloadStatus.RUNNING -> {
                            val dl = formatBytes(active.bytesDownloaded)
                            val tot = if (active.totalBytes > 0) formatBytes(active.totalBytes) else "?"
                            val spd = formatBytes(active.speedBytesPerSec) + "/s"
                            "${pct.toInt()}% • $dl / $tot • $spd"
                        }
                        DownloadStatus.PAUSED -> if (lang == AppLang.VI) "Đã tạm dừng" else "Paused"
                        DownloadStatus.COMPLETED -> if (lang == AppLang.VI) "Tải xong & đã cài" else "Completed"
                        DownloadStatus.FAILED -> active.error ?: if (lang == AppLang.VI) "Lỗi tải xuống" else "Download failed"
                        DownloadStatus.CANCELLED -> if (lang == AppLang.VI) "Đã huỷ" else "Cancelled"
                    }
                    Text(
                        text = statusText,
                        style = MaterialTheme.typography.labelSmall,
                        color = if (active.status == DownloadStatus.FAILED) MaterialTheme.colorScheme.error
                        else MaterialTheme.colorScheme.onSurfaceVariant,
                        maxLines = 1,
                        overflow = TextOverflow.Ellipsis
                    )
                }

                Row(verticalAlignment = Alignment.CenterVertically) {
                    if (active.status == DownloadStatus.RUNNING) {
                        TextButton(onClick = { YomiDownloadManager.pause(active.id) }) {
                            Text(if (lang == AppLang.VI) "Tạm dừng" else "Pause")
                        }
                    } else if (active.status == DownloadStatus.PAUSED) {
                        IconButton(
                            onClick = { YomiDownloadManager.resume(ctx, active.id) },
                            modifier = Modifier.size(32.dp)
                        ) {
                            Icon(Icons.Filled.PlayArrow, contentDescription = "Resume")
                        }
                    }
                    IconButton(
                        onClick = {
                            if (active.status == DownloadStatus.RUNNING || active.status == DownloadStatus.QUEUED || active.status == DownloadStatus.PAUSED) {
                                YomiDownloadManager.cancel(ctx, active.id)
                            } else {
                                YomiDownloadManager.dismiss(active.id)
                            }
                        },
                        modifier = Modifier.size(32.dp)
                    ) {
                        Icon(Icons.Filled.Close, contentDescription = "Cancel/Dismiss")
                    }
                }
            }

            Spacer(Modifier.height(6.dp))
            Box(
                modifier = Modifier
                    .fillMaxWidth()
                    .height(8.dp)
                    .clip(RoundedCornerShape(8.dp))
                    .background(MaterialTheme.colorScheme.outline.copy(alpha = 0.35f))
            ) {
                val frac = if (active.status == DownloadStatus.COMPLETED) 1f else (pct / 100f)
                Box(
                    modifier = Modifier
                        .fillMaxWidth(frac.coerceIn(0f, 1f))
                        .height(8.dp)
                        .clip(RoundedCornerShape(8.dp))
                        .background(MaterialTheme.colorScheme.primary)
                )
            }
        }
    }
}

fun formatBytes(bytes: Long): String {
    if (bytes < 1024) return "$bytes B"
    val kb = bytes / 1024.0
    if (kb < 1024) return String.format("%.1f KB", kb)
    val mb = kb / 1024.0
    if (mb < 1024) return String.format("%.2f MB", mb)
    return String.format("%.2f GB", mb / 1024.0)
}
