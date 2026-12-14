package com.example.rackwatch.ui.theme

import androidx.compose.foundation.isSystemInDarkTheme
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.darkColorScheme
import androidx.compose.material3.lightColorScheme
import androidx.compose.runtime.Composable
import androidx.compose.ui.graphics.Color

// Status colors, the same as in the desktop app
val Normal = Color(0xFF16A34A)
val Warning = Color(0xFFD97706)
val Critical = Color(0xFFDC2626)
val Offline = Color(0xFF6B7280)
val Active = Color(0xFF2563EB)

private val LightColors = lightColorScheme(
    primary = Color(0xFF1D4ED8), onPrimary = Color.White,
    secondaryContainer = Color(0xFFDBEAFE), onSecondaryContainer = Color(0xFF1E3A8A),
    background = Color(0xFFF3F4F6), onBackground = Color(0xFF111827),
    surface = Color.White, onSurface = Color(0xFF111827),
    surfaceVariant = Color(0xFFE5E7EB), onSurfaceVariant = Color(0xFF6B7280),
    surfaceContainer = Color.White,
    surfaceContainerHigh = Color(0xFFF9FAFB),
    surfaceContainerHighest = Color(0xFFF3F4F6),
    outline = Color(0xFFD1D5DB),
    outlineVariant = Color(0xFFE5E7EB),
    error = Critical,
)

private val DarkColors = darkColorScheme(
    primary = Color(0xFF60A5FA), onPrimary = Color(0xFF0B1220),
    secondaryContainer = Color(0xFF1E3A5F), onSecondaryContainer = Color(0xFFDBEAFE),
    background = Color(0xFF0B0F17), onBackground = Color(0xFFE5E7EB),
    surface = Color(0xFF161B26), onSurface = Color(0xFFE5E7EB),
    surfaceVariant = Color(0xFF242B38), onSurfaceVariant = Color(0xFF9CA3AF),
    surfaceContainer = Color(0xFF111622),
    surfaceContainerHigh = Color(0xFF1B2130),
    surfaceContainerHighest = Color(0xFF242B38),
    outline = Color(0xFF374151),
    outlineVariant = Color(0xFF2A3140),
    error = Color(0xFFF87171),
)

@Composable
fun RackWatchTheme(dark: Boolean = isSystemInDarkTheme(), content: @Composable () -> Unit) {
    val colors = if (dark) DarkColors else LightColors
    MaterialTheme(colorScheme = colors, content = content)
}
