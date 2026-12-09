package com.example.rackwatch.ui.components

import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.filled.Warning
import androidx.compose.material3.Card
import androidx.compose.material3.CardDefaults
import androidx.compose.material3.Icon
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableLongStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import com.example.rackwatch.data.Alert
import com.example.rackwatch.data.Status
import com.example.rackwatch.ui.theme.Critical
import com.example.rackwatch.ui.theme.Normal
import com.example.rackwatch.ui.theme.Offline
import com.example.rackwatch.ui.theme.Warning
import kotlinx.coroutines.delay
import java.text.SimpleDateFormat
import java.util.Date
import java.util.Locale

val CardShape = RoundedCornerShape(16.dp)

// What the status banner shows. live = the values on the screen are current.
enum class RoomState(val label: String, val color: Color, val live: Boolean) {
    NORMAL("Normal", Normal, true),
    WARNING("Warning", Warning, true),
    CRITICAL("Critical", Critical, true),
    BOARD_OFFLINE("Board offline", Offline, false),
    NO_CONNECTION("No connection", Offline, false),
}

fun roomState(status: Status?, lastAnswer: Long, now: Long) = when {
    status == null || now - lastAnswer > 10_000 -> RoomState.NO_CONNECTION
    !status.online -> RoomState.BOARD_OFFLINE
    status.state == "critical" -> RoomState.CRITICAL
    status.state == "warning" -> RoomState.WARNING
    else -> RoomState.NORMAL
}

// The current time, updated every second, for the 10 s "offline" check
@Composable
fun rememberNow(): Long {
    var now by remember { mutableLongStateOf(System.currentTimeMillis()) }
    LaunchedEffect(Unit) {
        while (true) {
            delay(1000)
            now = System.currentTimeMillis()
        }
    }
    return now
}

// Title at the top of each screen
@Composable
fun ScreenHeader(title: String, subtitle: String) {
    Column(Modifier.padding(top = 8.dp, bottom = 4.dp)) {
        Text(title, style = MaterialTheme.typography.headlineMedium, fontWeight = FontWeight.Bold)
        Text(subtitle, style = MaterialTheme.typography.bodyMedium, color = MaterialTheme.colorScheme.onSurfaceVariant)
    }
}

// The big colored card at the top of the dashboard
@Composable
fun StatusBanner(state: RoomState, hint: String) {
    Card(
        Modifier.fillMaxWidth(), shape = CardShape,
        colors = CardDefaults.cardColors(containerColor = state.color, contentColor = Color.White),
    ) {
        Column(Modifier.padding(20.dp)) {
            Text(state.label, style = MaterialTheme.typography.headlineSmall, fontWeight = FontWeight.Bold)
            Text(hint, style = MaterialTheme.typography.bodyMedium)
        }
    }
}

// One value, e.g. "Temperature 24.6 °C"
@Composable
fun ValueCard(title: String, value: String, color: Color, modifier: Modifier = Modifier) {
    Card(modifier, shape = CardShape, colors = CardDefaults.cardColors(containerColor = MaterialTheme.colorScheme.surface)) {
        Column(Modifier.padding(16.dp)) {
            Text(title, style = MaterialTheme.typography.labelLarge, color = MaterialTheme.colorScheme.onSurfaceVariant)
            Text(value, style = MaterialTheme.typography.headlineSmall, fontWeight = FontWeight.Bold, color = color)
        }
    }
}

@Composable
fun AlertCard(alert: Alert) {
    val color = if (alert.critical) Critical else Warning
    Card(Modifier.fillMaxWidth(), shape = CardShape, colors = CardDefaults.cardColors(containerColor = MaterialTheme.colorScheme.surface)) {
        Row(Modifier.padding(16.dp), verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(14.dp)) {
            Icon(Icons.Filled.Warning, contentDescription = null, tint = color)
            Column(Modifier.weight(1f)) {
                Text(alert.title, style = MaterialTheme.typography.titleMedium, fontWeight = FontWeight.SemiBold)
                Text(if (alert.critical) "Critical" else "Warning", style = MaterialTheme.typography.bodyMedium, color = color)
            }
            Text(TimeFormat.format(Date(alert.time)), style = MaterialTheme.typography.bodyMedium,
                color = MaterialTheme.colorScheme.onSurfaceVariant)
        }
    }
}

private val TimeFormat = SimpleDateFormat("HH:mm:ss", Locale.getDefault())
