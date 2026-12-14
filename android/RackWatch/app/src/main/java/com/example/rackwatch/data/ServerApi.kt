package com.example.rackwatch.data

import java.net.HttpURLConnection
import java.net.URI
import java.util.Base64

class ServerApi(private val server: String, user: String, password: String) {
    private val auth = "Basic " + Base64.getEncoder().encodeToString("$user:$password".toByteArray())

    fun status(timeoutMs: Int = 10_000): Status {
        return Status.parse(request("GET", "status", timeoutMs))
    }

    // name: "reset" or "test_vent"
    fun command(name: String) {
        request("POST", name, 10_000)
    }

    private fun request(method: String, path: String, timeoutMs: Int): String {
        val url = URI(server.trimEnd('/') + "/" + path).toURL()
        val connection = url.openConnection() as HttpURLConnection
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
        val stream = if (code < 400) connection.inputStream else connection.errorStream
        val body = stream?.bufferedReader()?.use { it.readText() } ?: ""
        if (code != 200) throw ServerException(code)
        return body
    }
}

class ServerException(val code: Int) : Exception("HTTP $code")
