package com.example.rackwatch.ui.screens

import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.runtime.Composable
import androidx.compose.runtime.collectAsState
import androidx.compose.runtime.getValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.alpha
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import com.example.rackwatch.data.BoardRepository
import com.example.rackwatch.data.Status
import com.example.rackwatch.ui.components.AlertCard
import com.example.rackwatch.ui.components.RoomState
import com.example.rackwatch.ui.components.ScreenHeader
import com.example.rackwatch.ui.components.StatusBanner
import com.example.rackwatch.ui.components.ValueCard
import com.example.rackwatch.ui.components.formatTime
import com.example.rackwatch.ui.components.rememberNow
import com.example.rackwatch.ui.components.roomState
import com.example.rackwatch.ui.theme.Active
import com.example.rackwatch.ui.theme.Critical
import com.example.rackwatch.ui.theme.Normal
import com.example.rackwatch.ui.theme.Warning

@Composable
fun DashboardScreen(onSeeAlerts: () -> Unit) {
    val status by BoardRepository.status.collectAsState()
    val lastAnswer by BoardRepository.lastAnswer.collectAsState()
    val alerts by BoardRepository.alerts.collectAsState()
    val state = roomState(status, lastAnswer, rememberNow())

    val temp = status?.temp
    val hum = status?.hum
    val vent = status?.vent == true
    val power = status?.power != false
    val flame = status?.flame == true
    val leak = status?.leak == true
    val tempText = if (temp == null) "—" else "%.1f °C".format(temp)
    val humText = if (hum == null) "—" else "%.0f %%".format(hum)

    // same limits as on the board
    val normal = MaterialTheme.colorScheme.onSurface
    val tempColor = when {
        temp == null -> normal
        temp > 30 -> Critical
        temp > 27 -> Warning
        else -> normal
    }
    val humColor = if (hum != null && (hum < 30 || hum > 60)) Warning else normal
    val ventColor = if (vent) Active else normal
    val powerColor = if (power) Normal else Critical

    Column(
        modifier = Modifier
            .fillMaxSize()
            .verticalScroll(rememberScrollState())
            .padding(16.dp),
        verticalArrangement = Arrangement.spacedBy(12.dp),
    ) {
        ScreenHeader("RackWatch", "Server room · ${BoardRepository.user}")
        StatusBanner(state, hint(state, status, lastAnswer))

        val alpha = if (state.live) 1f else 0.5f
        Column(Modifier.alpha(alpha), verticalArrangement = Arrangement.spacedBy(12.dp)) {
            Row(horizontalArrangement = Arrangement.spacedBy(12.dp)) {
                ValueCard("Temperature", tempText, tempColor, Modifier.weight(1f))
                ValueCard("Humidity", humText, humColor, Modifier.weight(1f))
            }
            Row(horizontalArrangement = Arrangement.spacedBy(12.dp)) {
                ValueCard("Ventilation", onOff(vent), ventColor, Modifier.weight(1f))
                ValueCard("Server power", onOff(power), powerColor, Modifier.weight(1f))
            }
            Row(horizontalArrangement = Arrangement.spacedBy(12.dp)) {
                ValueCard("Fire", detected(flame), dangerColor(flame), Modifier.weight(1f))
                ValueCard("Water leak", detected(leak), dangerColor(leak), Modifier.weight(1f))
            }
        }

        val latest = alerts.firstOrNull()
        if (latest != null) {
            Row(
                modifier = Modifier
                    .fillMaxWidth()
                    .padding(top = 8.dp),
                verticalAlignment = Alignment.CenterVertically,
            ) {
                Text(
                    text = "Latest alert",
                    modifier = Modifier.weight(1f),
                    style = MaterialTheme.typography.titleMedium,
                    fontWeight = FontWeight.Bold,
                )
                TextButton(onClick = onSeeAlerts) {
                    Text("See all")
                }
            }
            AlertCard(latest)
        }
    }
}

private fun hint(state: RoomState, status: Status?, lastAnswer: Long): String {
    if (state == RoomState.NO_CONNECTION) return "No answer from the server"
    if (state != RoomState.BOARD_OFFLINE) return "Updated ${formatTime(lastAnswer)}"
    val age = status?.age ?: return "No data from the board yet"
    return "Last data ${duration(age)} ago"
}

private fun duration(seconds: Double): String {
    if (seconds < 60) return "${seconds.toInt()} s"
    if (seconds < 3600) return "${(seconds / 60).toInt()} min"
    return "${(seconds / 3600).toInt()} h"
}

private fun onOff(on: Boolean): String = if (on) "On" else "Off"

private fun detected(found: Boolean): String = if (found) "Detected" else "OK"

private fun dangerColor(found: Boolean): Color = if (found) Critical else Normal
