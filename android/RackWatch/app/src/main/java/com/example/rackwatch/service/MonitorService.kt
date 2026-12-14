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
import com.example.rackwatch.data.Alert
import com.example.rackwatch.data.BoardRepository
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.cancel
import kotlinx.coroutines.launch

// Keeps checking the server while signed in, also with the screen off
class MonitorService : Service() {
    private val scope = CoroutineScope(Dispatchers.IO)
    private var alertCount = 0

    override fun onCreate() {
        super.onCreate()
        val manager = getSystemService(NotificationManager::class.java)
        val serviceChannel = NotificationChannel(SERVICE_CHANNEL, "Connection", NotificationManager.IMPORTANCE_MIN)
        val alertChannel = NotificationChannel(ALERT_CHANNEL, "Critical alerts", NotificationManager.IMPORTANCE_HIGH)
        alertChannel.enableVibration(true)
        manager.createNotificationChannel(serviceChannel)
        manager.createNotificationChannel(alertChannel)

        val ongoing = notification(SERVICE_CHANNEL, "RackWatch", "Watching the server room").setOngoing(true)
        if (Build.VERSION.SDK_INT >= 29) {
            startForeground(ONGOING_ID, ongoing.build(), ServiceInfo.FOREGROUND_SERVICE_TYPE_CONNECTED_DEVICE)
        } else {
            startForeground(ONGOING_ID, ongoing.build())
        }

        BoardRepository.onCritical = { alert -> showAlert(alert) }
        scope.launch { BoardRepository.poll() }
    }

    override fun onStartCommand(intent: Intent?, flags: Int, startId: Int): Int = START_NOT_STICKY

    override fun onDestroy() {
        scope.cancel()
        BoardRepository.onCritical = null
        super.onDestroy()
    }

    override fun onBind(intent: Intent?): IBinder? = null

    private fun showAlert(alert: Alert) {
        val builder = notification(ALERT_CHANNEL, alert.title, "Critical alert in the server room")
            .setPriority(NotificationCompat.PRIORITY_HIGH)
            .setCategory(NotificationCompat.CATEGORY_ALARM)
            .setAutoCancel(true)

        alertCount += 1  // a new id for every alert, so they don't replace each other
        val manager = getSystemService(NotificationManager::class.java)
        manager.notify(ONGOING_ID + alertCount, builder.build())
    }

    private fun notification(channel: String, title: String, text: String): NotificationCompat.Builder {
        val openApp = Intent(this, MainActivity::class.java)
        val onTap = PendingIntent.getActivity(this, 0, openApp, PendingIntent.FLAG_IMMUTABLE)
        return NotificationCompat.Builder(this, channel)
            .setSmallIcon(android.R.drawable.ic_dialog_alert)
            .setContentTitle(title)
            .setContentText(text)
            .setContentIntent(onTap)
    }

    companion object {
        private const val SERVICE_CHANNEL = "service"
        private const val ALERT_CHANNEL = "alerts"
        private const val ONGOING_ID = 1

        fun start(context: Context) {
            context.startForegroundService(Intent(context, MonitorService::class.java))
        }

        fun stop(context: Context) {
            context.stopService(Intent(context, MonitorService::class.java))
        }
    }
}
