package com.example.rackwatch.data

import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.delay
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.asStateFlow
import kotlinx.coroutines.withContext

// The app's live data. MonitorService runs poll() in the background; the screens only read the StateFlows.
object BoardRepository {
    private val _status = MutableStateFlow<Status?>(null)
    private val _alerts = MutableStateFlow(emptyList<Alert>())
    private val _lastAnswer = MutableStateFlow(0L)
    private val _signedIn = MutableStateFlow(false)
    val status = _status.asStateFlow()
    val alerts = _alerts.asStateFlow()          // newest first
    val lastAnswer = _lastAnswer.asStateFlow()  // time of the server's last answer, 0 = none
    val signedIn = _signedIn.asStateFlow()

    var user = ""
        private set
    var onCritical: ((Alert) -> Unit)? = null
    private var api: ServerApi? = null
    private var lastAlertId = -1  // -1 = no answer yet

    // Checks the user name and password with one request. Returns null when it worked, otherwise the reason.
    suspend fun signIn(server: String, user: String, password: String): String? = withContext(Dispatchers.IO) {
        val api = ServerApi(server, user, password)
        lastAlertId = -1
        try {
            update(api.status(timeoutMs = 60_000))  // a sleeping free server needs up to a minute to wake up
            this@BoardRepository.api = api
            this@BoardRepository.user = user
            _signedIn.value = true
            null
        } catch (e: ServerException) {
            when (e.code) {
                401 -> "Wrong user name or password."
                503 -> "The server can't check accounts yet: the board has to be online first."
                else -> "The server answered with error ${e.code}."
            }
        } catch (e: Exception) {
            "Can't reach the server. Check the internet connection and the server address."
        }
    }

    fun signOut() {
        api = null
        _signedIn.value = false
        _status.value = null
        _alerts.value = emptyList()
        _lastAnswer.value = 0
    }

    // Asks the server every 2 s until sign-out. No answer for 10 s: the screens show "No connection".
    suspend fun poll() {
        while (true) {
            delay(2000)
            val api = api ?: break
            val status = runCatching { api.status() }.getOrNull() ?: continue
            if (api === this.api) update(status)  // not after a sign-out in the meantime
        }
    }

    // "reset" restores power, "test_vent" runs the ventilation for 3 s. Returns null when sent, otherwise the reason.
    suspend fun send(command: String): String? = withContext(Dispatchers.IO) {
        val api = api ?: return@withContext "You are signed out."
        try {
            api.command(command)
            null
        } catch (e: ServerException) {
            if (e.code == 503) "The board is offline, so the command was not sent." else "The server answered with error ${e.code}."
        } catch (e: Exception) {
            "Can't reach the server. Check the internet connection."
        }
    }

    private fun update(status: Status) {
        _status.value = status
        _lastAnswer.value = System.currentTimeMillis()
        // New alerts have a higher id. The first answer only fills the list, without notifications.
        val newest = status.alerts.lastOrNull()?.id ?: 0
        if (newest < lastAlertId) lastAlertId = 0  // the board restarted and counts from 1 again
        val fresh = status.alerts.filter { it.id > lastAlertId }
        _alerts.value = (fresh.reversed() + _alerts.value).take(50)
        if (lastAlertId >= 0) fresh.filter { it.critical }.forEach { onCritical?.invoke(it) }
        lastAlertId = maxOf(lastAlertId, newest)
    }
}
