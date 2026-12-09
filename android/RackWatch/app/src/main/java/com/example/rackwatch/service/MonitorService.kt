package com.example.rackwatch.service

import android.app.NotificationChannel
import android.app.NotificationManager
import android.app.PendingIntent
import android.app.Service
import android.content.Context
import android.content.Intent
import android.content.pm.ServiceInfo
import android.os.Build
import android.os.IBinder
import androidx.core.app.NotificationCompat
import com.example.rackwatch.MainActivity
import com.example.rackwatch.data.BoardRepository
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.cancel
import kotlinx.coroutines.launch

// Asks the server every 2 s, also with the screen off, and turns critical alerts into loud notifications
class MonitorService : Service() {
    private val scope = CoroutineScope(Dispatchers.IO)

    override fun onCreate() {
        super.onCreate()
        val manager = getSystemService(NotificationManager::class.java)
        manager.createNotificationChannel(NotificationChannel(SERVICE_CHANNEL, "Connection", NotificationManager.IMPORTANCE_MIN))
        manager.createNotificationChannel(
            NotificationChannel(ALERT_CHANNEL, "Critical alerts", NotificationManager.IMPORTANCE_HIGH).apply { enableVibration(true) })

        val ongoing = notification(SERVICE_CHANNEL, "RackWatch", "Watching the server room").setOngoing(true).build()
        if (Build.VERSION.SDK_INT >= 29) startForeground(1, ongoing, ServiceInfo.FOREGROUND_SERVICE_TYPE_CONNECTED_DEVICE)
        else startForeground(1, ongoing)

        BoardRepository.onCritical = { alert ->
            manager.notify(alert.time.toInt(), notification(ALERT_CHANNEL, alert.title, "Critical alert in the server room")
                .setPriority(NotificationCompat.PRIORITY_HIGH)
                .setCategory(NotificationCompat.CATEGORY_ALARM)
                .setAutoCancel(true)
                .build())
        }
        scope.launch { BoardRepository.poll() }
    }

    override fun onStartCommand(intent: Intent?, flags: Int, startId: Int) = START_NOT_STICKY

    override fun onDestroy() {
        scope.cancel()
        BoardRepository.onCritical = null
        super.onDestroy()
    }

    override fun onBind(intent: Intent?): IBinder? = null

    private fun notification(channel: String, title: String, text: String) =
        NotificationCompat.Builder(this, channel)
            .setSmallIcon(android.R.drawable.ic_dialog_alert)
            .setContentTitle(title)
            .setContentText(text)
            .setContentIntent(PendingIntent.getActivity(this, 0, Intent(this, MainActivity::class.java), PendingIntent.FLAG_IMMUTABLE))

    companion object {
        private const val SERVICE_CHANNEL = "service"
        private const val ALERT_CHANNEL = "alerts"

        fun start(context: Context) {
            context.startForegroundService(Intent(context, MonitorService::class.java))
        }

        fun stop(context: Context) {
            context.stopService(Intent(context, MonitorService::class.java))
        }
    }
}
