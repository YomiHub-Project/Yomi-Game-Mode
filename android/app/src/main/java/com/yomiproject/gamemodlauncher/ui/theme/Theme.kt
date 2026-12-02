package com.yomiproject.gamemodlauncher.ui.theme

import androidx.compose.foundation.isSystemInDarkTheme
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Shapes
import androidx.compose.material3.darkColorScheme
import androidx.compose.material3.lightColorScheme
import androidx.compose.runtime.Composable
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.unit.dp
import com.yomiproject.gamemodlauncher.core.ThemeMode

val YomiShapes = Shapes(
    extraSmall = RoundedCornerShape(8.dp),
    small = RoundedCornerShape(12.dp),
    medium = RoundedCornerShape(16.dp),
    large = RoundedCornerShape(20.dp),
    extraLarge = RoundedCornerShape(24.dp)
)

fun parseHexColor(hex: String?, fallback: Color = Color(0xFF5B8DEF)): Color {
    if (hex.isNullOrBlank()) return fallback
    return try {
        val clean = hex.trim().removePrefix("#")
        val value = clean.toLong(16)
        when (clean.length) {
            6 -> Color(0xFF000000L or value)
            8 -> Color(value)
            else -> fallback
        }
    } catch (_: Throwable) {
        fallback
    }
}

@Composable
fun YomiTheme(
    themeMode: ThemeMode,
    accentColor: Color = Color(0xFF5B8DEF),
    content: @Composable () -> Unit
) {
    val dark = when (themeMode) {
        ThemeMode.DARK -> true
        ThemeMode.LIGHT -> false
        ThemeMode.SYSTEM -> isSystemInDarkTheme()
    }
    val colorScheme = if (dark) {
        darkColorScheme(
            primary = accentColor,
            onPrimary = Color.Black,
            secondary = Color(0xFF8AB4F8),
            background = Color(0xFF0F1218),
            surface = Color(0xFF171B24),
            surfaceVariant = Color(0xFF202634),
            onBackground = Color(0xFFECEFF4),
            onSurface = Color(0xFFECEFF4),
            onSurfaceVariant = Color(0xFFA6B0C3),
            outline = Color(0xFF2E3648)
        )
    } else {
        lightColorScheme(
            primary = accentColor,
            onPrimary = Color.White,
            secondary = Color(0xFF3F6CD8),
            background = Color(0xFFF5F7FB),
            surface = Color(0xFFFFFFFF),
            surfaceVariant = Color(0xFFE9EEF7),
            onBackground = Color(0xFF141720),
            onSurface = Color(0xFF141720),
            onSurfaceVariant = Color(0xFF535D70),
            outline = Color(0xFFD0D8E8)
        )
    }
    MaterialTheme(
        colorScheme = colorScheme,
        shapes = YomiShapes,
        content = content
    )
}
