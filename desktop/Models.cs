using System.Text.Json;

namespace RackWatch;

// The board's answer to GET /status, for example:
// {"temp":24.6,"hum":45,"flame":false,"leak":false,"vent":false,"power":true,
//  "state":"normal","alerts":[{"id":1,"type":"fire","level":"critical"}]}
// Temp and Hum are null when the sensor has an error.
public record Status(double? Temp, double? Hum, bool Flame, bool Leak, bool Vent, bool Power, string State, Alert[]? Alerts = null);

// One alert from the board's list. The board numbers them 1, 2, 3, ... after every restart.
public record Alert(string Type, string Level)
{
    public int Id { get; init; }
    public DateTime Time { get; init; } = DateTime.Now;  // when the app received it

    public bool Critical => Level == "critical";

    // The text shown in the alerts list
    public string Title => Type switch
    {
        "fire" => "Fire",
        "leak" => "Water leak",
        "heat" => "High temperature",
        "humidity" => "Humidity out of range",
        "sensor_fault" => "Sensor error",
        "emergency_stop" => "Emergency stop",
        _ => Type,
    };
}

public record User(string Name, string Password);

public static class Json
{
    static readonly JsonSerializerOptions Options = new(JsonSerializerDefaults.Web) { WriteIndented = true };

    public static T Parse<T>(string json)
    {
        T? value = JsonSerializer.Deserialize<T>(json, Options);
        if (value == null) throw new JsonException("The JSON is empty");
        return value;
    }

    public static string Write<T>(T value)
    {
        return JsonSerializer.Serialize(value, Options);
    }
}
