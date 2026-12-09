package com.example.rackwatch.data

import java.net.HttpURLConnection
import java.net.URI
import java.util.Base64

// The RackWatch server's API for the app: GET /status, POST /reset, POST /test_vent (user name and password)
class ServerApi(private val server: String, user: String, password: String) {
    private val auth = "Basic " + Base64.getEncoder().encodeToString("$user:$password".toByteArray())

    fun status(timeoutMs: Int = 10_000) = Status.parse(request("GET", "status", timeoutMs))

    fun command(name: String) {
        request("POST", name, 10_000)
    }

    private fun request(method: String, path: String, timeoutMs: Int): String {
        val connection = URI("${server.trimEnd('/')}/$path").toURL().openConnection() as HttpURLConnection
        connection.requestMethod = method
        connection.connectTimeout = timeoutMs
        connection.readTimeout = timeoutMs
        connection.setRequestProperty("Authorization", auth)
        if (method == "POST") {
            connection.doOutput = true
            connection.setFixedLengthStreamingMode(0)
            connection.outputStream.close()
        }
        val code = connection.responseCode
        // Reading the whole answer lets the connection be used again for the next request
        val body = (if (code < 400) connection.inputStream else connection.errorStream)?.bufferedReader()?.use { it.readText() }
        if (code != 200) throw ServerException(code)
        return body ?: ""
    }
}

// The server answered with an error, e.g. 401 (wrong password) or 503 (board offline)
class ServerException(val code: Int) : Exception("HTTP $code")
