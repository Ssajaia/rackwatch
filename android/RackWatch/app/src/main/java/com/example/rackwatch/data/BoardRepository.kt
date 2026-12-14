package com.example.rackwatch.data

import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.delay
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.asStateFlow
import kotlinx.coroutines.withContext

object BoardRepository {
    private val _status = MutableStateFlow<Status?>(null)
    private val _alerts = MutableStateFlow(emptyList<Alert>())
    private val _lastAnswer = MutableStateFlow(0L)
    private val _signedIn = MutableStateFlow(false)

    val status = _status.asStateFlow()
    val alerts = _alerts.asStateFlow()
    val lastAnswer = _lastAnswer.asStateFlow()
    val signedIn = _signedIn.asStateFlow()

    var user = ""
        private set
    var onCritical: ((Alert) -> Unit)? = null

    private var api: ServerApi? = null
    private var lastAlertId = -1

    suspend fun signIn(server: String, name: String, password: String): String? = withContext(Dispatchers.IO) {
        val newApi = ServerApi(server, name, password)
        lastAlertId = -1
        try {
            // a sleeping Render server needs up to a minute to start
            val status = newApi.status(timeoutMs = 60_000)
            update(status)
            api = newApi
            user = name
            _signedIn.value = true
            null
        } catch (e: ServerException) {
            when (e.code) {
                401 -> "Wrong user name or password"
                503 -> "No accounts on the server yet"
                else -> "Server error ${e.code}"
            }
        } catch (e: Exception) {
            "Can't reach the server"
        }
    }

    fun signOut() {
        api = null
        _signedIn.value = false
        _status.value = null
        _alerts.value = emptyList()
        _lastAnswer.value = 0
    }

    suspend fun poll() {
        while (true) {
            delay(2000)
            val current = api ?: break
            val status = try {
                current.status()
            } catch (e: Exception) {
                continue
            }
            if (current === api) update(status)
        }
    }

    suspend fun send(command: String): String? {
        val current = api ?: return "Signed out"
        return withContext(Dispatchers.IO) {
            try {
                current.command(command)
                null
            } catch (e: ServerException) {
                if (e.code == 503) "Board offline" else "Server error ${e.code}"
            } catch (e: Exception) {
                "Can't reach the server"
            }
        }
    }

    private fun update(status: Status) {
        _status.value = status
        _lastAnswer.value = System.currentTimeMillis()

        val newest = status.alerts.lastOrNull()?.id ?: 0
        if (newest < lastAlertId) lastAlertId = 0  // the board restarted and counts from 1 again

        // the first answer after sign-in only sets lastAlertId, so old alerts don't show up as new
        if (lastAlertId >= 0) {
            val list = _alerts.value.toMutableList()
            for (alert in status.alerts) {
                if (alert.id <= lastAlertId) continue
                list.add(0, alert)
                if (alert.critical) onCritical?.invoke(alert)
            }
            _alerts.value = list.take(50)
        }
        lastAlertId = maxOf(lastAlertId, newest)
    }
}
