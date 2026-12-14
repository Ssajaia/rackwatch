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
import com.example.rackwatch.ui.components.NoteText
import com.example.rackwatch.ui.components.ScreenHeader
import com.example.rackwatch.ui.components.SurfaceCard

@Composable
fun SettingsScreen(settings: AppSettings) {
    val context = LocalContext.current

    fun openNotificationSettings() {
        val intent = Intent(Settings.ACTION_APP_NOTIFICATION_SETTINGS)
        intent.putExtra(Settings.EXTRA_APP_PACKAGE, context.packageName)
        context.startActivity(intent)
    }

    fun signOut() {
        MonitorService.stop(context)
        BoardRepository.signOut()
    }

    Column(
        modifier = Modifier
            .fillMaxSize()
            .verticalScroll(rememberScrollState())
            .padding(16.dp),
        verticalArrangement = Arrangement.spacedBy(12.dp),
    ) {
        ScreenHeader("Settings")
        SurfaceCard(Modifier.fillMaxWidth()) {
            Column(Modifier.padding(16.dp)) {
                Text(
                    text = "Signed in as ${BoardRepository.user}",
                    style = MaterialTheme.typography.titleMedium,
                    fontWeight = FontWeight.SemiBold,
                )
                NoteText(settings.server, Modifier.padding(top = 4.dp))
            }
        }
        OutlinedButton(onClick = { openNotificationSettings() }, modifier = Modifier.fillMaxWidth()) {
            Text("Notification settings")
        }
        OutlinedButton(onClick = { signOut() }, modifier = Modifier.fillMaxWidth()) {
            Text("Sign out", color = MaterialTheme.colorScheme.error)
        }
    }
}
