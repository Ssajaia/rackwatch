package com.example.rackwatch.ui.screens

import android.content.Intent
import android.provider.Settings
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.Card
import androidx.compose.material3.CardDefaults
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.OutlinedButton
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.ui.Modifier
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import com.example.rackwatch.data.AppSettings
import com.example.rackwatch.data.BoardRepository
import com.example.rackwatch.service.MonitorService
import com.example.rackwatch.ui.components.CardShape
import com.example.rackwatch.ui.components.ScreenHeader

@Composable
fun SettingsScreen(settings: AppSettings) {
    val context = LocalContext.current
    Column(
        Modifier.fillMaxSize().verticalScroll(rememberScrollState()).padding(16.dp),
        verticalArrangement = Arrangement.spacedBy(12.dp),
    ) {
        ScreenHeader("Settings", "Account and notifications")
        InfoCard("Account", "Signed in as ${BoardRepository.user}\nServer: ${settings.server}")
        InfoCard(
            "Alerts in the background",
            "Critical alerts arrive as loud notifications, also with the screen off. " +
                "On some phones, also set RackWatch's battery usage to Unrestricted.",
        )
        OutlinedButton(
            onClick = {
                context.startActivity(Intent(Settings.ACTION_APP_NOTIFICATION_SETTINGS)
                    .putExtra(Settings.EXTRA_APP_PACKAGE, context.packageName))
            },
            modifier = Modifier.fillMaxWidth(),
        ) { Text("Notification settings") }
        OutlinedButton(
            onClick = {
                MonitorService.stop(context)
                BoardRepository.signOut()
            },
            modifier = Modifier.fillMaxWidth(),
        ) { Text("Sign out", color = MaterialTheme.colorScheme.error) }
    }
}

@Composable
private fun InfoCard(title: String, text: String) {
    Card(Modifier.fillMaxWidth(), shape = CardShape, colors = CardDefaults.cardColors(containerColor = MaterialTheme.colorScheme.surface)) {
        Column(Modifier.padding(16.dp)) {
            Text(title, style = MaterialTheme.typography.titleMedium, fontWeight = FontWeight.SemiBold)
            Text(text, Modifier.padding(top = 4.dp), style = MaterialTheme.typography.bodyMedium,
                color = MaterialTheme.colorScheme.onSurfaceVariant)
        }
    }
}
