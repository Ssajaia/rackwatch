package com.example.rackwatch.ui.screens

import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.PaddingValues
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.items
import androidx.compose.runtime.Composable
import androidx.compose.runtime.collectAsState
import androidx.compose.runtime.getValue
import androidx.compose.ui.Modifier
import androidx.compose.ui.unit.dp
import com.example.rackwatch.data.BoardRepository
import com.example.rackwatch.ui.components.AlertCard
import com.example.rackwatch.ui.components.NoteText
import com.example.rackwatch.ui.components.ScreenHeader

@Composable
fun AlertsScreen() {
    val alerts by BoardRepository.alerts.collectAsState()

    LazyColumn(
        modifier = Modifier.fillMaxSize(),
        contentPadding = PaddingValues(16.dp),
        verticalArrangement = Arrangement.spacedBy(10.dp),
    ) {
        item {
            ScreenHeader("Alerts")
        }
        if (alerts.isEmpty()) {
            item {
                NoteText("No alerts yet", Modifier.padding(top = 24.dp))
            }
        }
        items(alerts) { alert ->
            AlertCard(alert)
        }
    }
}
