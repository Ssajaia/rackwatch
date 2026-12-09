package com.example.rackwatch.ui.screens

import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.Button
import androidx.compose.material3.Card
import androidx.compose.material3.CardDefaults
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.OutlinedButton
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.collectAsState
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.rememberCoroutineScope
import androidx.compose.runtime.setValue
import androidx.compose.ui.Modifier
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import com.example.rackwatch.data.BoardRepository
import com.example.rackwatch.ui.components.CardShape
import com.example.rackwatch.ui.components.ScreenHeader
import com.example.rackwatch.ui.components.rememberNow
import com.example.rackwatch.ui.components.roomState
import kotlinx.coroutines.launch

@Composable
fun ControlsScreen() {
    val status by BoardRepository.status.collectAsState()
    val lastAnswer by BoardRepository.lastAnswer.collectAsState()
    val online = roomState(status, lastAnswer, rememberNow()).live
    val scope = rememberCoroutineScope()
    var message by remember { mutableStateOf("") }
    var busy by remember { mutableStateOf(false) }

    fun send(command: String, done: String) {
        busy = true
        scope.launch {
            message = BoardRepository.send(command) ?: done
            busy = false
        }
    }

    Column(
        Modifier.fillMaxSize().verticalScroll(rememberScrollState()).padding(16.dp),
        verticalArrangement = Arrangement.spacedBy(12.dp),
    ) {
        ScreenHeader("Controls", "The board gets the command within a few seconds")
        ControlCard(
            title = "Restore power",
            text = "Turns the server power back on after a fire, a water leak or an emergency stop. " +
                "The board refuses while there is still fire or water.",
            enabled = online && !busy, primary = true,
        ) { send("reset", "Sent. The power comes back if there is no danger any more.") }
        ControlCard(
            title = "Test ventilation",
            text = "Turns the ventilation on for 3 seconds, to check the fan.",
            enabled = online && !busy, primary = false,
        ) { send("test_vent", "Sent. The ventilation runs for 3 seconds.") }
        val note = if (online) message else "The board is offline, so the buttons are off."
        if (note.isNotEmpty()) Text(note, style = MaterialTheme.typography.bodyMedium, color = MaterialTheme.colorScheme.onSurfaceVariant)
    }
}

@Composable
private fun ControlCard(title: String, text: String, enabled: Boolean, primary: Boolean, onClick: () -> Unit) {
    Card(Modifier.fillMaxWidth(), shape = CardShape, colors = CardDefaults.cardColors(containerColor = MaterialTheme.colorScheme.surface)) {
        Column(Modifier.padding(16.dp), verticalArrangement = Arrangement.spacedBy(8.dp)) {
            Text(title, style = MaterialTheme.typography.titleMedium, fontWeight = FontWeight.SemiBold)
            Text(text, style = MaterialTheme.typography.bodyMedium, color = MaterialTheme.colorScheme.onSurfaceVariant)
            val modifier = Modifier.fillMaxWidth().padding(top = 4.dp).height(48.dp)
            if (primary) Button(onClick = onClick, modifier = modifier, enabled = enabled) { Text(title) }
            else OutlinedButton(onClick = onClick, modifier = modifier, enabled = enabled) { Text(title) }
        }
    }
}
