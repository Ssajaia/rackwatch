package com.example.rackwatch.data

import android.content.Context

// The RackWatch server on Render. Put your own address here before building the app.
const val DEFAULT_SERVER = "https://your-app.onrender.com"

// Kept between app starts: the server address and the last user name (never the password)
class AppSettings(context: Context) {
    private val prefs = context.getSharedPreferences("rackwatch", Context.MODE_PRIVATE)

    var server: String
        get() = prefs.getString("server", null) ?: DEFAULT_SERVER
        set(value) = prefs.edit().apply { if (value == DEFAULT_SERVER) remove("server") else putString("server", value) }.apply()

    var user: String
        get() = prefs.getString("user", null) ?: ""
        set(value) = prefs.edit().putString("user", value).apply()
}
