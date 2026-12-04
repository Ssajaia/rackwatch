using System.Diagnostics;
using System.Text.Json;

if (args.Length == 0)
{
    Console.WriteLine("PLACEHOLDER ONLY - NOT LIVE SENSOR DATA");
    Console.WriteLine("{\"temp\":9999,\"hum\":-9999,\"flame\":true,\"leak\":true,\"vent\":true,\"power\":false,\"state\":\"INVALID_PLACEHOLDER\"}");
    Console.WriteLine("Press Enter to close.");
    Console.ReadLine();
    return 0;
}

if (args.Length != 1)
{
    Console.Error.WriteLine("Pass one compiled simulator executable path.");
    return 2;
}

var start = new ProcessStartInfo(args[0])
{
    RedirectStandardOutput = true,
    RedirectStandardError = true,
    UseShellExecute = false
};

using var process = Process.Start(start);
if (process is null)
{
    Console.Error.WriteLine("Could not start simulator.");
    return 2;
}

var lines = new List<string>();
while (await process.StandardOutput.ReadLineAsync() is { } line)
    lines.Add(line);

await process.WaitForExitAsync();
if (process.ExitCode != 0)
{
    Console.Error.WriteLine(await process.StandardError.ReadToEndAsync());
    return process.ExitCode;
}

string[] states = ["normal", "warning", "critical", "critical"];
if (lines.Count != states.Length)
{
    Console.Error.WriteLine($"Expected {states.Length} status messages, received {lines.Count}.");
    return 1;
}

for (var i = 0; i < lines.Count; i++)
{
    using var json = JsonDocument.Parse(lines[i]);
    var status = json.RootElement;
    var state = status.GetProperty("state").GetString();
    var power = status.GetProperty("power").GetBoolean();
    var vent = status.GetProperty("vent").GetBoolean();
    var flame = status.GetProperty("flame").GetBoolean();

    if (state != states[i] || (i < 3 && !power) || (i == 3 && power) || (i == 1 && !vent) || (i == 3 && !flame))
    {
        Console.Error.WriteLine($"Status {i + 1} did not match the expected ESP32 output: {lines[i]}");
        return 1;
    }
}

Console.WriteLine($"Validated {lines.Count} ESP32 status messages.");
return 0;
