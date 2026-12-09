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
    val s = status
    val normal = MaterialTheme.colorScheme.onSurface

    Column(
        Modifier.fillMaxSize().verticalScroll(rememberScrollState()).padding(16.dp),
        verticalArrangement = Arrangement.spacedBy(12.dp),
    ) {
        ScreenHeader("RackWatch", "Server room · ${BoardRepository.user}")
        StatusBanner(state, hint(state, s))

        // Old values are faded while they are not live
        Column(Modifier.alpha(if (state.live) 1f else 0.5f), verticalArrangement = Arrangement.spacedBy(12.dp)) {
            val temp = s?.temp
            val hum = s?.hum
            Row(horizontalArrangement = Arrangement.spacedBy(12.dp)) {
                ValueCard("Temperature", temp?.let { "%.1f °C".format(it) } ?: "—",
                    when { temp == null -> normal; temp > 30 -> Critical; temp > 27 -> Warning; else -> normal }, Modifier.weight(1f))
                ValueCard("Humidity", hum?.let { "%.0f %%".format(it) } ?: "—",
                    if (hum != null && (hum < 30 || hum > 60)) Warning else normal, Modifier.weight(1f))
            }
            Row(horizontalArrangement = Arrangement.spacedBy(12.dp)) {
                ValueCard("Ventilation", onOff(s?.vent == true), if (s?.vent == true) Active else normal, Modifier.weight(1f))
                ValueCard("Server power", onOff(s?.power != false), if (s?.power == false) Critical else Normal, Modifier.weight(1f))
            }
            Row(horizontalArrangement = Arrangement.spacedBy(12.dp)) {
                ValueCard("Fire", detected(s?.flame == true), okColor(s?.flame == true), Modifier.weight(1f))
                ValueCard("Water leak", detected(s?.leak == true), okColor(s?.leak == true), Modifier.weight(1f))
            }
        }

        alerts.firstOrNull()?.let { latest ->
            Row(Modifier.fillMaxWidth().padding(top = 8.dp), verticalAlignment = Alignment.CenterVertically) {
                Text("Latest alert", Modifier.weight(1f), style = MaterialTheme.typography.titleMedium, fontWeight = FontWeight.Bold)
                TextButton(onClick = onSeeAlerts) { Text("See all") }
            }
            AlertCard(latest)
        }
    }
}

private fun hint(state: RoomState, s: Status?) = when (state) {
    RoomState.NO_CONNECTION -> "Can't reach the RackWatch server. Check the internet connection."
    RoomState.BOARD_OFFLINE -> s?.age?.let { "No data from the board for ${duration(it)}" } ?: "The board hasn't sent any data yet"
    else -> "Live data from the board"
}

private fun duration(seconds: Double) = when {
    seconds < 60 -> "${seconds.toInt()} s"
    seconds < 3600 -> "${(seconds / 60).toInt()} min"
    else -> "${(seconds / 3600).toInt()} h"
}

private fun onOff(on: Boolean) = if (on) "On" else "Off"
private fun detected(yes: Boolean) = if (yes) "Detected" else "OK"
private fun okColor(danger: Boolean): Color = if (danger) Critical else Normal
