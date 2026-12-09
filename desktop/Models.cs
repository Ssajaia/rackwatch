using System.Text.Json;

namespace RackWatch;

// GET /status from the board, e.g. {"temp":24.6,"hum":45,"flame":false,"leak":false,"vent":false,"power":true,
// "state":"normal","alerts":[{"id":1,"type":"fire","level":"critical"}]}
public record Status(double? Temp, double? Hum, bool Flame, bool Leak, bool Vent, bool Power, string State, Alert[]? Alerts = null);

// One alert from the board's list. Id counts up from 1 since the board started.
public record Alert(string Type, string Level)
{
    public int Id { get; init; }
    public DateTime Time { get; init; } = DateTime.Now;
    public bool Critical => Level == "critical";
    public string Title => Type switch
    {
        "fire" => "Fire",
        "leak" => "Water leak",
        "heat" => "High temperature",
        "humidity" => "Humidity out of range",
        "sensor_fault" => "Sensor error",
        "emergency_stop" => "Emergency stop",
        _ => Type
    };
}

// One account in users.json. For now the password is kept as plain text.
public record User(string Name, string Password);

public static class Json
{
    static readonly JsonSerializerOptions Options = new(JsonSerializerDefaults.Web) { WriteIndented = true };

    public static T Parse<T>(string json) => JsonSerializer.Deserialize<T>(json, Options)!;
    public static string Write<T>(T value) => JsonSerializer.Serialize(value, Options);
}
