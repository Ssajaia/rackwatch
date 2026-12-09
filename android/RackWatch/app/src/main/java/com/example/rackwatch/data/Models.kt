package com.example.rackwatch.data

import org.json.JSONObject

// GET /status from the RackWatch server: the board's last status, plus "online" and "age", e.g.
// {"temp":24.6,"hum":45,"flame":false,"leak":false,"vent":false,"power":true,"state":"normal",
//  "alerts":[{"id":1,"type":"fire","level":"critical"}],"online":true,"age":0.8}
data class Status(
    val temp: Double?,
    val hum: Double?,
    val flame: Boolean,
    val leak: Boolean,
    val vent: Boolean,
    val power: Boolean,
    val state: String,
    val alerts: List<Alert>,
    val online: Boolean,  // the board sent data in the last 10 s
    val age: Double?,     // seconds since the board's last data, null = never
) {
    companion object {
        fun parse(json: String) = JSONObject(json).run {
            val list = optJSONArray("alerts")
            Status(
                temp = number("temp"), hum = number("hum"),
                flame = optBoolean("flame"), leak = optBoolean("leak"), vent = optBoolean("vent"),
                power = optBoolean("power", true), state = optString("state", "normal"),
                alerts = List(list?.length() ?: 0) { Alert.parse(list!!.getJSONObject(it)) },
                online = optBoolean("online", true), age = number("age"),
            )
        }
    }
}

// One alert from the board's list. id counts up from 1 since the board started.
data class Alert(val id: Int, val type: String, val level: String, val time: Long = System.currentTimeMillis()) {
    val critical get() = level == "critical"
    val title get() = when (type) {
        "fire" -> "Fire"
        "leak" -> "Water leak"
        "heat" -> "High temperature"
        "humidity" -> "Humidity out of range"
        "sensor_fault" -> "Sensor error"
        "emergency_stop" -> "Emergency stop"
        else -> type
    }

    companion object {
        fun parse(json: JSONObject) = Alert(json.optInt("id"), json.getString("type"), json.getString("level"))
    }
}

// null for a missing value or "temp":null (sensor error)
private fun JSONObject.number(key: String): Double? = if (isNull(key)) null else getDouble(key)
