package com.example.rackwatch.ui

import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.padding
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.filled.Build
import androidx.compose.material.icons.filled.Home
import androidx.compose.material.icons.filled.Notifications
import androidx.compose.material.icons.filled.Settings
import androidx.compose.material3.Icon
import androidx.compose.material3.NavigationBar
import androidx.compose.material3.NavigationBarItem
import androidx.compose.material3.Scaffold
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.collectAsState
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.saveable.rememberSaveable
import androidx.compose.runtime.setValue
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.vector.ImageVector
import com.example.rackwatch.data.AppSettings
import com.example.rackwatch.data.BoardRepository
import com.example.rackwatch.ui.screens.AlertsScreen
import com.example.rackwatch.ui.screens.ControlsScreen
import com.example.rackwatch.ui.screens.DashboardScreen
import com.example.rackwatch.ui.screens.LoginScreen
import com.example.rackwatch.ui.screens.SettingsScreen

// The sign-in screen, or the 4 tabs after signing in
@Composable
fun RackWatchApp(settings: AppSettings) {
    val signedIn by BoardRepository.signedIn.collectAsState()
    if (signedIn) MainTabs(settings) else LoginScreen(settings)
}

private enum class Tab(val label: String, val icon: ImageVector) {
    DASHBOARD("Dashboard", Icons.Filled.Home),
    ALERTS("Alerts", Icons.Filled.Notifications),
    CONTROLS("Controls", Icons.Filled.Build),
    SETTINGS("Settings", Icons.Filled.Settings),
}

@Composable
private fun MainTabs(settings: AppSettings) {
    var tab by rememberSaveable { mutableStateOf(Tab.DASHBOARD) }
    Scaffold(
        bottomBar = {
            NavigationBar {
                Tab.entries.forEach {
                    NavigationBarItem(
                        selected = tab == it,
                        onClick = { tab = it },
                        icon = { Icon(it.icon, contentDescription = null) },
                        label = { Text(it.label) },
                    )
                }
            }
        },
    ) { padding ->
        Box(Modifier.fillMaxSize().padding(padding)) {
            when (tab) {
                Tab.DASHBOARD -> DashboardScreen(onSeeAlerts = { tab = Tab.ALERTS })
                Tab.ALERTS -> AlertsScreen()
                Tab.CONTROLS -> ControlsScreen()
                Tab.SETTINGS -> SettingsScreen(settings)
            }
        }
    }
}
