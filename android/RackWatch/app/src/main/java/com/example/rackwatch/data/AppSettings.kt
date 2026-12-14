package com.example.rackwatch.data

import android.content.Context

// Your server on Render
const val DEFAULT_SERVER = "https://your-app.onrender.com"

class AppSettings(context: Context) {
    private val prefs = context.getSharedPreferences("rackwatch", Context.MODE_PRIVATE)

    var server: String
        get() = prefs.getString("server", null) ?: DEFAULT_SERVER
        set(value) {
            val editor = prefs.edit()
            if (value == DEFAULT_SERVER) {
                editor.remove("server")  // not stored, so a new DEFAULT_SERVER still applies
            } else {
                editor.putString("server", value)
            }
            editor.apply()
        }

    var user: String
        get() = prefs.getString("user", null) ?: ""
        set(value) {
            prefs.edit().putString("user", value).apply()
        }
}
