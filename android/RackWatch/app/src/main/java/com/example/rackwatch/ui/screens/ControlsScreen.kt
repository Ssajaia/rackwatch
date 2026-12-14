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
import androidx.compose.ui.unit.dp
import com.example.rackwatch.data.BoardRepository
import com.example.rackwatch.ui.components.NoteText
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

    fun send(command: String) {
        busy = true
        scope.launch {
            message = BoardRepository.send(command) ?: "Command sent"
            busy = false
        }
    }

    val buttonModifier = Modifier
        .fillMaxWidth()
        .height(52.dp)
    val note = if (online) message else "Board offline"

    Column(
        modifier = Modifier
            .fillMaxSize()
            .verticalScroll(rememberScrollState())
            .padding(16.dp),
        verticalArrangement = Arrangement.spacedBy(12.dp),
    ) {
        ScreenHeader("Controls")
        Button(onClick = { send("reset") }, modifier = buttonModifier, enabled = online && !busy) {
            Text("Restore power")
        }
        OutlinedButton(onClick = { send("test_vent") }, modifier = buttonModifier, enabled = online && !busy) {
            Text("Test ventilation")
        }
        if (note.isNotEmpty()) NoteText(note)
    }
}
