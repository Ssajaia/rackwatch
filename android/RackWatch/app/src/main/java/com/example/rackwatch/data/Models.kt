package com.example.rackwatch.data

import org.json.JSONObject

data class Status(
    val temp: Double?,  // null on a sensor error
    val hum: Double?,
    val flame: Boolean,
    val leak: Boolean,
    val vent: Boolean,
    val power: Boolean,
    val state: String,
    val alerts: List<Alert>,
    val online: Boolean,
    val age: Double?,  // seconds since the board's last data
) {
    companion object {
        fun parse(text: String): Status {
            val json = JSONObject(text)
            val alerts = mutableListOf<Alert>()
            val list = json.optJSONArray("alerts")
            if (list != null) {
                for (i in 0 until list.length()) {
                    alerts.add(Alert.parse(list.getJSONObject(i)))
                }
            }

            return Status(
                temp = numberOrNull(json, "temp"),
                hum = numberOrNull(json, "hum"),
                flame = json.optBoolean("flame"),
                leak = json.optBoolean("leak"),
                vent = json.optBoolean("vent"),
                power = json.optBoolean("power", true),
                state = json.optString("state", "normal"),
                alerts = alerts,
                online = json.optBoolean("online", true),
                age = numberOrNull(json, "age"),
            )
        }
    }
}

data class Alert(
    val id: Int,
    val type: String,
    val level: String,
    val time: Long = System.currentTimeMillis(),
) {
    val critical: Boolean
        get() = level == "critical"

    val title: String
        get() = when (type) {
            "fire" -> "Fire"
            "leak" -> "Water leak"
            "heat" -> "High temperature"
            "humidity" -> "Humidity out of range"
            "sensor_fault" -> "Sensor error"
            "emergency_stop" -> "Emergency stop"
            else -> type
        }

    companion object {
        fun parse(json: JSONObject): Alert {
            return Alert(json.optInt("id"), json.getString("type"), json.getString("level"))
        }
    }
}

private fun numberOrNull(json: JSONObject, key: String): Double? {
    return if (json.isNull(key)) null else json.getDouble(key)
}
