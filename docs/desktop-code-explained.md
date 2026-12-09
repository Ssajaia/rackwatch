# RackWatch desktop app — code explained

Nov 29, 2026 · Archil Nikoleishvili

## Big picture

The desktop app is a Windows program that shows what the ESP32 board measures. Every 2 seconds it asks the board for its status, shows the answer on the screen, and saves it on the laptop.

What the app can do:

- Sign in, and create accounts. Accounts are made only here; the phone app can only sign in.
- Show temperature, humidity, fire, water leak, ventilation and power.
- Show the room state: Normal, Warning, Critical or Board offline.
- Draw a temperature chart for the last 5 minutes.
- List the alerts (fire, leak, high temperature and so on).
- Send two commands to the board: Restore power and Test ventilation.

**The board decides, the app only shows.** The ESP32 decides if the room is normal or critical, and it turns the relays on and off by itself. If the laptop is closed, the board still protects the room.

How one reading travels from the board to the screen:

1. The DHT22 on the board measures 24.6 °C.
2. Every 2 s, `Board.cs` sends `GET http://<board address>/status` to the board.
3. The board answers with JSON text: `{"temp":24.6,"hum":45,...}`.
4. `Board.cs` turns that text into a `Status` object (made in `Models.cs`).
5. `Db.cs` saves it in `history.db`, so the chart still has data after a restart.
6. `Board.cs` calls `OnStatus`, and `MainPage.cs` writes "24.6 °C" in the tile and adds a point to the chart.
7. If the answer has a new alert, it is saved too and added to the alert list.

The laptop and the board must be on the same Wi-Fi, because the app uses the board's local address (like `192.168.43.20`).

## The files

The app has 9 code files and a few small settings files. The screens are built in C# code, not in XAML, so you only need to read one language.

| File | Job |
| --- | --- |
| `RackWatch.csproj` | Project settings: .NET version, Windows, and the two NuGet packages (MAUI and SQLite). |
| `MauiProgram.cs` | Starts the MAUI app. |
| `Platforms/Windows/App.xaml` and `App.xaml.cs` | The Windows start point that MAUI needs. You never change it. |
| `App.xaml` and `App.xaml.cs` | Starts the board connection and opens the window. Also holds `Ui`: colors, labels, cards, buttons. |
| `Models.cs` | The shape of the data: `Status`, `Alert`, `User`, and a small `Json` helper. |
| `Db.cs` | Everything saved on the laptop: accounts, board address, history. |
| `Board.cs` | Talks to the ESP32 over Wi-Fi with HTTP. |
| `LoginPage.cs` | The sign-in screen. |
| `MainPage.cs` | The main screen: tiles, chart, buttons, alerts. |
| `publish.bat` | Makes a `RackWatch.exe` that runs on other PCs. |
| `app.manifest`, `launchSettings.json`, `appicon.svg` | Small settings files and the app icon. |

The app saves three files in `Documents\RackWatch\` on the laptop:

- `users.json` — the accounts (name and password).
- `board.txt` — the board address you typed last time.
- `history.db` — a SQLite database with all readings and alerts.

![How the desktop files work together](images/desktop-parts.png)

Every 2 s `Board.cs` asks the board for its status, saves the answer through `Db.cs`, and passes it to `MainPage.cs`. The pages never talk to the board themselves.

## RackWatch.csproj — the project file

This file tells Visual Studio what kind of app this is and which packages to download. You open this file to open the project.

```xml
<Project Sdk="Microsoft.NET.Sdk">

  <PropertyGroup>
    <!-- .NET 10 on Visual Studio 2026, .NET 9 on Visual Studio 2022 -->
    <TargetFrameworks Condition="$([MSBuild]::VersionGreaterThanOrEquals('$(NETCoreSdkVersion)', '10.0'))">net10.0-windows10.0.19041.0</TargetFrameworks>
    <TargetFrameworks Condition="'$(TargetFrameworks)' == ''">net9.0-windows10.0.19041.0</TargetFrameworks>
    <OutputType>Exe</OutputType>
    <RootNamespace>RackWatch</RootNamespace>
    <UseMaui>true</UseMaui>
    <SingleProject>true</SingleProject>
    <ImplicitUsings>enable</ImplicitUsings>
    <Nullable>enable</Nullable>

    <ApplicationTitle>RackWatch</ApplicationTitle>
    <ApplicationId>com.rackwatch.desktop</ApplicationId>
    <ApplicationDisplayVersion>1.0</ApplicationDisplayVersion>
    <ApplicationVersion>1</ApplicationVersion>

    <WindowsPackageType>None</WindowsPackageType>
    <SupportedOSPlatformVersion>10.0.17763.0</SupportedOSPlatformVersion>
    <TargetPlatformMinVersion>10.0.17763.0</TargetPlatformMinVersion>
  </PropertyGroup>

  <!-- Needed by publish.bat (Windows App SDK issue 3337) -->
  <PropertyGroup Condition="$([MSBuild]::GetTargetPlatformIdentifier('$(TargetFramework)')) == 'windows' and '$(RuntimeIdentifierOverride)' != ''">
    <RuntimeIdentifier>$(RuntimeIdentifierOverride)</RuntimeIdentifier>
  </PropertyGroup>

  <ItemGroup>
    <MauiIcon Include="Resources\AppIcon\appicon.svg" />
  </ItemGroup>

  <ItemGroup>
    <PackageReference Include="Microsoft.Maui.Controls" Version="$(MauiVersion)" />
    <PackageReference Include="Microsoft.Data.Sqlite" Version="9.*" />
  </ItemGroup>

</Project>
```

- **TargetFrameworks** (two lines): which .NET to use. If your Visual Studio has .NET 10, it uses .NET 10; if not, .NET 9. The `windows10.0.19041.0` part means "build for Windows 10 and 11".
- **OutputType Exe**: the result is a program you can run.
- **RootNamespace RackWatch**: every class lives in the `RackWatch` namespace (like a family name for our code).
- **UseMaui**: use .NET MAUI, the library that gives us windows, pages, labels and buttons.
- **SingleProject**: one project for all platforms. We only build for Windows.
- **ImplicitUsings**: common `using` lines (like `System.IO` and `System.Linq`) are added for you. This is why our files have so few `using` lines.
- **Nullable**: C# warns you when a value could be empty (`null`). A `?` after a type, like `double?`, means "this can be empty".
- **ApplicationTitle, Id, Version**: the app's name and version.
- **WindowsPackageType None**: make a normal `.exe`, not a Microsoft Store package.
- **SupportedOSPlatformVersion**: the oldest Windows it runs on (Windows 10, version 1809).
- **The second PropertyGroup**: only used by `publish.bat`. It fixes a known Windows App SDK problem. You can ignore it.
- **MauiIcon**: the app icon is made from `appicon.svg`.
- **PackageReference**: the two NuGet packages. `Microsoft.Maui.Controls` gives the screens and controls. `Microsoft.Data.Sqlite` gives the database. Visual Studio downloads both on the first build.

## Start-up files — MauiProgram.cs, Platforms/Windows, App.xaml

These files only start the app. They come from the MAUI template, and you never need to change them.

What happens when you press ▶:

1. Windows starts `Platforms/Windows/App`.
2. It calls `MauiProgram.CreateMauiApp()`.
3. That creates our `App` class (in `App.xaml.cs`).
4. `App` starts the board connection and opens the window with the `LoginPage`.

**MauiProgram.cs**

```csharp
namespace RackWatch;

public static class MauiProgram
{
    public static MauiApp CreateMauiApp() => MauiApp.CreateBuilder().UseMauiApp<App>().Build();
}
```

- `CreateBuilder()` makes an empty app builder.
- `UseMauiApp<App>()` says "our main class is `App`".
- `Build()` makes the finished app.
- `=>` means "this method just returns this one thing". It is a short way to write `{ return ...; }`.

**Platforms/Windows/App.xaml.cs**

```csharp
namespace RackWatch.WinUI;

// Windows entry point required by .NET MAUI
public partial class App : MauiWinUIApplication
{
    public App() => InitializeComponent();

    protected override MauiApp CreateMauiApp() => MauiProgram.CreateMauiApp();
}
```

This is the Windows door into the app. Windows runs it first, and it only calls `MauiProgram.CreateMauiApp()`. It has the same name `App` as our main class, but it lives in another namespace (`RackWatch.WinUI`), so they do not mix.

**Platforms/Windows/App.xaml**

```xml
<maui:MauiWinUIApplication
    x:Class="RackWatch.WinUI.App"
    xmlns="http://schemas.microsoft.com/winfx/2006/xaml/presentation"
    xmlns:x="http://schemas.microsoft.com/winfx/2006/xaml"
    xmlns:maui="using:Microsoft.Maui">

</maui:MauiWinUIApplication>
```

**App.xaml** (in the main folder)

```xml
<?xml version="1.0" encoding="UTF-8" ?>
<Application xmlns="http://schemas.microsoft.com/dotnet/2021/maui"
             xmlns:x="http://schemas.microsoft.com/winfx/2009/xaml"
             x:Class="RackWatch.App" />
```

Both XAML files are empty on purpose. MAUI needs a XAML half for each `App` class (that is why the classes are `partial`), but we build everything in C#. `x:Class` links the XAML file to its C# class.

## App.xaml.cs — the App class and the Ui helper

This file does two things: it starts the app, and it holds `Ui`, a box of colors and ready-made parts that both pages use.

**Part 1: the App class**

```csharp
using Microsoft.Maui.Controls.Shapes;

namespace RackWatch;

public partial class App : Application
{
    public App()
    {
        InitializeComponent();
        UserAppTheme = AppTheme.Light;
        Board.Start();
    }

    protected override Window CreateWindow(IActivationState? activationState) =>
        new(new LoginPage()) { Title = "RackWatch", Width = 1200, Height = 780, MinimumWidth = 980, MinimumHeight = 660 };
}
```

- `using Microsoft.Maui.Controls.Shapes;` is needed for `RoundRectangle` (round corners), used below.
- `App : Application` means our `App` is a MAUI application. It gets all the normal app behavior for free.
- `public App()` is the **constructor**: it runs once, when the app starts.
    - `InitializeComponent()` loads `App.xaml`.
    - `UserAppTheme = AppTheme.Light` keeps the app light, even when Windows is in dark mode. Our colors are made for a light background.
    - `Board.Start()` starts asking the board for its status every 2 s. It starts before sign-in, so data is ready when the main page opens.
- `CreateWindow` makes the window. The first page is `LoginPage`. The window is 1200 × 780 and cannot be made smaller than 980 × 660.

**Part 2: the Ui helper**

```csharp
// Colors and building blocks shared by both pages
public static class Ui
{
    public static readonly Color
        Background = Color.FromArgb("#F4F6FA"), Surface = Colors.White, Outline = Color.FromArgb("#E5E7EB"),
        Ink = Color.FromArgb("#111827"), Muted = Color.FromArgb("#6B7280"), Blue = Color.FromArgb("#2563EB"),
        Green = Color.FromArgb("#16A34A"), Amber = Color.FromArgb("#D97706"), Red = Color.FromArgb("#DC2626"),
        Gray = Color.FromArgb("#9CA3AF");

    public static Label Label(string text = "", double size = 14, Color? color = null, bool bold = false) => new()
    {
        Text = text,
        FontSize = size,
        TextColor = color ?? Ink,
        FontAttributes = bold ? FontAttributes.Bold : FontAttributes.None
    };

    public static Border Card(View content, double padding = 20) => new()
    {
        Content = content,
        Padding = padding,
        BackgroundColor = Surface,
        Stroke = Outline,
        StrokeThickness = 1,
        StrokeShape = new RoundRectangle { CornerRadius = 14 }
    };

    public static Button Button(string text, Action onClick, bool primary = true)
    {
        var button = new Button
        {
            Text = text,
            FontAttributes = FontAttributes.Bold,
            CornerRadius = 10,
            Padding = new Thickness(18, 12),
            BackgroundColor = primary ? Ink : Surface,
            TextColor = primary ? Colors.White : Ink,
            BorderColor = Outline,
            BorderWidth = primary ? 0 : 1
        };
        button.Clicked += (_, _) => onClick();
        return button;
    }
}
```

- `static class` means you never make a `Ui` object. You just write `Ui.Red` or `Ui.Label(...)`.
- **The colors** are hex codes (red, green, blue). `Background` is the light gray page, `Surface` the white cards, `Outline` the card borders, `Ink` the main text, `Muted` the gray small text. `Green`, `Amber` and `Red` mean OK, warning and danger. `Gray` means offline, and `Blue` is the chart line.
- **`Label(...)`** makes a piece of text. Every parameter has a default value, so `Ui.Label("Hi")` works, and so does `Ui.Label("Hi", 26, bold: true)`.
    - `color ?? Ink` means "use the color you got; if you got nothing, use Ink".
    - `bold ? A : B` means "if bold is true, A, else B".
- **`Card(...)`** puts any content inside a white box with a thin gray border and round corners (radius 14).
- **`Button(...)`** makes a button. A primary button is dark with white text; the other kind is white with a border.
    - `Action onClick` is a piece of code you give the button, to run later.
    - `button.Clicked += (_, _) => onClick();` means "when the button is clicked, run onClick". The two `_` are values the click event sends that we do not need.

## Models.cs — the shape of the data

This file says what our data looks like: a status from the board, an alert, and an account. It also has a small helper that turns JSON text into C# objects and back.

```csharp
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
```

**Status** is one answer from the board.

- A `record` is a small class that only holds data. The names in the brackets become its properties: `Temp`, `Hum`, `Flame` and so on.
- `double?` means the number can be empty. If the DHT22 breaks, the board sends `null` for the temperature, and the app shows "—".
- `bool` is true or false: fire yes/no, leak yes/no, ventilation on/off, power on/off.
- `State` is the text "normal", "warning" or "critical". The board decides it.
- `Alerts` is the board's list of its last 10 alerts. `= null` means it is fine if it is missing.

**Alert** is one alert.

- `Type` is short text like "fire"; `Level` is "warning" or "critical".
- `Id { get; init; }` is read from the JSON. `init` means it is set once and never changed.
- `Time = DateTime.Now`: the board has no clock, so the time is when the app got the alert.
- `Critical => Level == "critical"` is worked out every time you read it: true or false.
- `Title => Type switch { ... }` turns the short type into a title for the screen. `_ => Type` means "anything else: show the type as it is".

**User** is one account: a name and a password. The password is plain text for now. That is fine for a class project, but a real product must not do this.

**Json** turns text into objects and back.

- `JsonSerializerDefaults.Web` lets small letters in the JSON (`temp`) match big letters in C# (`Temp`).
- `WriteIndented = true` makes `users.json` easy to read, one value per line.
- `Parse<T>` reads text into any type you ask for. `Json.Parse<Status>(text)` gives a `Status`. The `!` at the end says "this is not empty, trust me".
- `Write<T>` turns any object into JSON text.

## Db.cs — everything saved on the laptop

`Db` keeps three things in `Documents\RackWatch\`: the accounts (`users.json`), the board address (`board.txt`) and the history (`history.db`, a SQLite database).

**Part 1: the files and the tables**

```csharp
using Microsoft.Data.Sqlite;

namespace RackWatch;

// Accounts in users.json, measurement history in history.db, board address in board.txt (all in Documents\RackWatch).
// Accounts are made only here; Board.cs copies them to the board, so the phone app can sign in with them too.
public static class Db
{
    static readonly string Folder = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.MyDocuments), "RackWatch");
    static readonly string UsersFile = Path.Combine(Folder, "users.json");
    static readonly string BoardFile = Path.Combine(Folder, "board.txt");
    static readonly string Connection = "Data Source=" + Path.Combine(Folder, "history.db");

    public static string BoardAddress
    {
        get => File.Exists(BoardFile) ? File.ReadAllText(BoardFile).Trim() : "";
        set => File.WriteAllText(BoardFile, value);
    }

    static Db()
    {
        Directory.CreateDirectory(Folder);
        Execute("""
            CREATE TABLE IF NOT EXISTS readings (time TEXT, temp REAL, hum REAL, flame INTEGER, leak INTEGER, vent INTEGER, power INTEGER, state TEXT);
            CREATE TABLE IF NOT EXISTS alerts (time TEXT, type TEXT, level TEXT);
            """);
    }
```

- `GetFolderPath(MyDocuments)` finds your Documents folder. `Path.Combine` joins folder and file names with `\`.
- `Connection` tells SQLite which file to open. If `history.db` does not exist yet, SQLite makes it.
- **BoardAddress** looks like a variable, but it reads and writes a file. `Db.BoardAddress` reads `board.txt` (or gives "" if there is no file). `Db.BoardAddress = "192.168.43.20"` saves it.
- `static Db()` runs once, the first time anything in `Db` is used. It makes the folder and the two tables, but only if they do not exist yet.
    - Table `readings`: one row every 2 s with time, temperature, humidity, fire, leak, ventilation, power and state.
    - Table `alerts`: one row per alert with time, type and level.
    - `"""` starts text that can go over many lines.

**Part 2: accounts**

```csharp
    // Accounts saved by the older version (no plain password) are left out, so their names can be used again
    public static List<User> Users =>
        File.Exists(UsersFile) ? Json.Parse<List<User>>(File.ReadAllText(UsersFile)).Where(u => u.Password != null).ToList() : [];

    public static bool Login(string name, string password) =>
        Users.Any(u => u.Name == name && u.Password == password);

    public static bool Register(string name, string password)
    {
        var users = Users;
        if (users.Any(u => u.Name == name)) return false;
        users.Add(new User(name, password));
        File.WriteAllText(UsersFile, Json.Write(users));
        return true;
    }
```

- **Users** reads `users.json` into a list of `User`. If the file is missing, it gives an empty list (`[]`).
    - `.Where(u => u.Password != null)` drops accounts from our older version that had encrypted passwords.
- **Login** gives true if any account has this name and this password. `Any(...)` means "is there at least one that matches?".
- **Register** first checks if the name is taken (then it gives false). If not, it adds the new account and writes the whole list back to `users.json`.

**Part 3: history**

```csharp
    public static void Save(Status s) =>
        Execute("INSERT INTO readings VALUES ($time, $temp, $hum, $flame, $leak, $vent, $power, $state)",
            ("$time", DateTime.Now.ToString("s")), ("$temp", s.Temp), ("$hum", s.Hum), ("$flame", s.Flame),
            ("$leak", s.Leak), ("$vent", s.Vent), ("$power", s.Power), ("$state", s.State));

    public static void Save(Alert a) =>
        Execute("INSERT INTO alerts VALUES ($time, $type, $level)",
            ("$time", a.Time.ToString("s")), ("$type", a.Type), ("$level", a.Level));

    public static List<double> RecentTemps(TimeSpan period) =>
        Query($"SELECT temp FROM readings WHERE temp IS NOT NULL AND time >= '{DateTime.Now - period:s}' ORDER BY rowid DESC",
            r => r.GetDouble(0));

    public static List<Alert> RecentAlerts(int count) =>
        Query($"SELECT time, type, level FROM alerts ORDER BY rowid DESC LIMIT {count}",
            r => new Alert(r.GetString(1), r.GetString(2)) { Time = DateTime.Parse(r.GetString(0)) });
```

- **Save(Status)** adds one row to `readings`. `$time`, `$temp` and so on are **parameters**: the values are sent apart from the SQL text, which is the safe way.
- `ToString("s")` writes the time like `2026-11-29T14:05:00`. This format sorts in time order even as text.
- **Save(Alert)** adds one row to `alerts`. There are two `Save` methods; C# picks the right one by the type you give it.
- **RecentTemps** gets the temperatures of the last 5 minutes for the chart. Empty readings are skipped.
- **RecentAlerts** gets the last 50 alerts for the alert list.
- `$"...{count}..."` puts a value inside text. We only do this with our own numbers and dates, never with text a user typed.

**Part 4: two helpers that talk to SQLite**

```csharp
    static void Execute(string sql, params (string Name, object? Value)[] parameters)
    {
        using var db = new SqliteConnection(Connection);
        db.Open();
        using var command = db.CreateCommand();
        command.CommandText = sql;
        foreach (var (name, value) in parameters)
            command.Parameters.AddWithValue(name, value ?? DBNull.Value);
        command.ExecuteNonQuery();
    }

    // Runs a newest-first query and returns the rows oldest first (ready for the chart and alert list)
    static List<T> Query<T>(string sql, Func<SqliteDataReader, T> read)
    {
        using var db = new SqliteConnection(Connection);
        db.Open();
        using var command = db.CreateCommand();
        command.CommandText = sql;
        using var reader = command.ExecuteReader();
        var rows = new List<T>();
        while (reader.Read()) rows.Add(read(reader));
        rows.Reverse();
        return rows;
    }
}
```

- **Execute** runs SQL that changes data (CREATE, INSERT).
    - `params (string Name, object? Value)[]` means you can pass any number of name/value pairs.
    - `using var` closes the connection by itself at the end of the method.
    - `value ?? DBNull.Value`: C# `null` becomes SQL `NULL` (for example, no temperature).
- **Query** runs a SELECT and gives back a list.
    - `Func<SqliteDataReader, T> read` is a small piece of code that turns one row into one item, like `r => r.GetDouble(0)`.
    - The SQL asks newest first, and `rows.Reverse()` flips the list to oldest first. The chart draws left to right, old to new.

## Board.cs — talking to the ESP32

`Board` is the only file that talks to the ESP32. Every 2 s it sends `GET /status` and passes the answer to the screen and the database. It also sends the two commands and copies the accounts to the board.

**Part 1: settings and shared values**

```csharp
using System.Net.Http.Headers;
using System.Text;

namespace RackWatch;

// Talks to the ESP32's web server: asks for the status every 2 s and sends commands.
// The board decides the state; the app only shows it and stores it.
public static class Board
{
    const string User = "rackwatch", Password = "rackpass";
    static readonly HttpClient Http = new(new HttpClientHandler { UseProxy = false }) { Timeout = TimeSpan.FromSeconds(1.5) };
    static DateTime lastSeen, lastAccountsCopy;
    static int lastAlertId = -1;  // -1 = no answer yet

    public static string Address { get; set; } = Db.BoardAddress;
    public static Action<Status>? OnStatus;
    public static Action<Alert>? OnAlert;
    public static Status? Last { get; private set; }

    // Online while answers keep coming (every 2 s)
    public static bool Online => DateTime.Now - lastSeen < TimeSpan.FromSeconds(10);
```

- `User` and `Password` are the board's web password. They must be the same as in the ESP32 code.
- `HttpClient` is the object that sends HTTP requests.
    - `UseProxy = false`: talk straight to the board. Some PCs have a proxy that breaks local addresses.
    - `Timeout = 1.5 s`: if the board does not answer in 1.5 s, give up and try again later.
- `lastSeen` is the time of the last answer. `lastAccountsCopy` is the time we last copied the accounts.
- `lastAlertId` remembers the newest alert number we have seen. -1 means "no answer yet".
- `Address` is the board address. At the start it is the one saved in `board.txt`.
- **OnStatus** and **OnAlert** are empty slots for code. `MainPage` puts its own code in them, and `Board` runs that code when new data comes. This way `Board` does not need to know anything about the screen.
- `Last` is the last status. `MainPage` uses it to show data right away when it opens. `private set` means only `Board` can change it.
- **Online** is true if the last answer came less than 10 s ago. That is about 5 missed answers.

**Part 2: start, commands, accounts**

```csharp
    public static void Start()
    {
        Http.DefaultRequestHeaders.Authorization = new AuthenticationHeaderValue("Basic",
            Convert.ToBase64String(Encoding.UTF8.GetBytes($"{User}:{Password}")));
        _ = Task.Run(Poll);
    }

    // "reset" restores power, "test_vent" runs the ventilation for 3 s
    public static async Task Send(string command)
    {
        try
        {
            await Http.PostAsync(Url(command), null);
        }
        catch
        {
            // board not reachable: the header already shows "Board offline"
        }
    }

    // After a new account: copy the accounts to the board with the next answer, not in a minute
    public static void CopyAccountsSoon() => lastAccountsCopy = DateTime.MinValue;

    static string Url(string path) => $"http://{Address}/{path}";

    // POST /users: the board keeps the accounts and passes them to the server for the phone app
    static async Task CopyAccounts()
    {
        var accounts = new StringContent(Json.Write(Db.Users), Encoding.UTF8, "application/json");
        if ((await Http.PostAsync(Url("users"), accounts)).IsSuccessStatusCode) lastAccountsCopy = DateTime.Now;
    }
```

- **Start** runs once, from `App`.
    - It sets the password for every request. Basic auth sends `rackwatch:rackpass` in Base64 form.
    - `Task.Run(Poll)` runs the `Poll` loop in the background, so the window never freezes. `_ =` means "start it, but don't wait for it".
- **Send** posts a command: `http://<board>/reset` or `http://<board>/test_vent`.
    - `async` and `await` let it wait for the board without freezing the window.
    - `try`/`catch`: if the board cannot be reached, do nothing. The header already shows "Board offline".
- **CopyAccountsSoon** sets the last copy time to the oldest date possible. So the next loop thinks a minute has passed and copies right away.
- **Url** builds the full address, like `http://192.168.43.20/status`.
- **CopyAccounts** sends all accounts as JSON with `POST /users`. If the board says OK, it saves the time.

**Part 3: the loop and the alerts**

```csharp
    static async Task Poll()
    {
        while (true)
        {
            try
            {
                Update(Json.Parse<Status>(await Http.GetStringAsync(Url("status"))));
                if (DateTime.Now - lastAccountsCopy > TimeSpan.FromMinutes(1)) await CopyAccounts();
            }
            catch
            {
                // no answer: after 10 s the app shows "Board offline"
            }
            await Task.Delay(2000);
        }
    }

    static void Update(Status status)
    {
        lastSeen = DateTime.Now;
        Last = status;
        Db.Save(status);
        OnStatus?.Invoke(status);

        // New alerts have a higher id. Alerts already in the list when the app starts are skipped.
        var alerts = status.Alerts ?? [];
        var newest = alerts.Length > 0 ? alerts[^1].Id : 0;
        if (newest < lastAlertId) lastAlertId = 0;  // the board restarted and counts from 1 again
        if (lastAlertId >= 0)
        {
            foreach (var alert in alerts.Where(a => a.Id > lastAlertId))
            {
                Db.Save(alert);
                OnAlert?.Invoke(alert);
            }
        }
        lastAlertId = Math.Max(lastAlertId, newest);
    }
}
```

- **Poll** is a loop that never ends (`while (true)`). Each round:
    1. Ask `GET /status`, turn the JSON into a `Status`, and pass it to `Update`.
    2. If the last account copy was more than 1 minute ago, copy the accounts again.
    3. If anything fails (board off, wrong address, Wi-Fi down), `catch` ignores it.
    4. Wait 2 s (`Task.Delay(2000)`), then start again.
- **Update** handles one answer:
    - It saves the time, keeps the status in `Last`, saves it in the database, and runs `OnStatus`.
    - `?.Invoke` means "run it only if the slot is not empty". On the login page the slot is empty.
- **How new alerts are found.** The board numbers its alerts 1, 2, 3… and sends its last 10 each time. The app remembers the highest number it has seen. Any alert with a higher number is new.
    - `alerts[^1]` is the last item in the list, which is the newest alert.
    - On the first answer, `lastAlertId` is -1, so old alerts are not shown as new. The app only remembers the newest number.
    - If the newest number is suddenly smaller, the board restarted and counts from 1 again. The app starts counting from 0 too.
    - Each new alert is saved and passed to `OnAlert`, so it appears in the alert list.

## LoginPage.cs — sign in and create account

The first screen. It has three boxes (username, password, board address), two buttons, and a red line for errors.

**Part 1: the boxes and the layout**

```csharp
namespace RackWatch;

public class LoginPage : ContentPage
{
    readonly Entry nameEntry = new() { Placeholder = "Username" };
    readonly Entry passwordEntry = new() { Placeholder = "Password", IsPassword = true };
    readonly Entry boardEntry = new() { Placeholder = "Board address, e.g. 192.168.43.20", Text = Db.BoardAddress };
    readonly Label error = Ui.Label(size: 13, color: Ui.Red);

    string UserName => nameEntry.Text?.Trim() ?? "";
    string Password => passwordEntry.Text ?? "";
    string BoardAddress => (boardEntry.Text ?? "").Trim().Replace("http://", "").TrimEnd('/');

    public LoginPage()
    {
        BackgroundColor = Ui.Background;
        error.IsVisible = false;
        passwordEntry.Completed += (_, _) => SignIn();

        var card = Ui.Card(new VerticalStackLayout
        {
            Spacing = 12,
            Children =
            {
                new VerticalStackLayout
                {
                    Spacing = 2,
                    Margin = new Thickness(0, 0, 0, 12),
                    Children = { Ui.Label("RackWatch", 28, bold: true), Ui.Label("Server room monitoring", color: Ui.Muted) }
                },
                nameEntry,
                passwordEntry,
                boardEntry,
                error,
                Ui.Button("Sign in", SignIn),
                Ui.Button("Create account", Register, primary: false),
                Ui.Label("Accounts are made only here. They also work in the phone app.", 12, Ui.Muted)
            }
        }, padding: 32);
        card.WidthRequest = 380;
        card.HorizontalOptions = card.VerticalOptions = LayoutOptions.Center;
        Content = card;
    }
```

- `LoginPage : ContentPage` means it is a page that shows one piece of content (here, one card).
- An `Entry` is a text box. `Placeholder` is the gray hint inside it. `IsPassword = true` hides the letters.
- The board address box starts with the address saved last time (`Db.BoardAddress`), so you don't type it every time.
- `error` is the red message line. It is hidden until something goes wrong.
- Three short properties read the boxes:
    - `UserName` removes spaces at the start and end. `?.` and `?? ""` mean "if the box is empty, use empty text".
    - `BoardAddress` also removes `http://` and a `/` at the end, in case someone types the full link.
- `passwordEntry.Completed` runs when you press Enter in the password box. Enter = Sign in.
- A `VerticalStackLayout` puts things one under another: title, subtitle, three boxes, error, two buttons, a small note.
- The card is 380 wide and sits in the middle of the window.

**Part 2: what the buttons do**

```csharp
    void SignIn()
    {
        if (BoardAddress == "") Fail("Enter the board address from the Serial Monitor or the board's screen");
        else if (Db.Login(UserName, Password)) Open();
        else Fail("Wrong username or password");
    }

    void Register()
    {
        if (BoardAddress == "") Fail("Enter the board address from the Serial Monitor or the board's screen");
        else if (UserName.Length < 3 || Password.Length < 4) Fail("Use at least 3 letters for the name and 4 for the password");
        else if (!Db.Register(UserName, Password)) Fail("This username already exists");
        else
        {
            Board.CopyAccountsSoon();
            Open();
        }
    }

    void Fail(string message)
    {
        error.Text = message;
        error.IsVisible = true;
    }

    void Open()
    {
        Board.Address = Db.BoardAddress = BoardAddress;
        Application.Current!.Windows[0].Page = new MainPage();
    }
}
```

- **SignIn** checks three things in order:
    1. Is there a board address? If not, show an error.
    2. Are the name and password right (`Db.Login`)? Then open the main page.
    3. If not, show "Wrong username or password".
- **Register** checks: board address, name at least 3 letters, password at least 4, name not taken. If all is fine, it saves the account, asks `Board` to copy the accounts to the board soon, and opens the main page.
- `||` means "or". `!` means "not": `!Db.Register(...)` is true when saving failed.
- **Fail** writes the message in the red line and shows it.
- **Open** saves the board address in two places at once: in `Board` (used now) and in `board.txt` (used next time). Then it swaps the window's page for a new `MainPage`.

## MainPage.cs, part 1 — building the screen

The main screen has a header, six tiles, a temperature chart (two thirds of the width), and a column with the controls and the alert list (one third).

![Main page layout (example values)](images/main-page-layout.png)

The code builds this with `Rows` (header, tiles, bottom row) and `Columns` (chart `2*`, right column `1*`). The values shown are examples.

**The fields: the parts we change later**

```csharp
namespace RackWatch;

public class MainPage : ContentPage
{
    readonly Label temp = Value(), hum = Value(), vent = Value(), power = Value(), fire = Value(), leak = Value();
    readonly Label stateText = Ui.Label(size: 13, color: Colors.White, bold: true);
    readonly Border statePill;
    readonly Grid tiles = new() { ColumnSpacing = 16 };
    readonly VerticalStackLayout alerts = new() { Spacing = 12 };
    readonly Chart chart = new();
    readonly GraphicsView chartView;
    string state = "normal";
    bool active = true;
```

- Six big value labels, one per tile. `Value()` (at the end of the file) makes a big bold "—".
- `stateText` and `statePill`: the colored box in the header that says Normal, Warning, Critical or Board offline.
- `tiles` is the row of six tiles. `alerts` is the list of alerts, newest at the top.
- `chart` holds the temperatures and knows how to draw them. `chartView` is the control that shows that drawing on the screen.
- `state` is the last state the board sent. `active` is true while this page is open.
- `readonly` means the field is set once and then never pointed at something else.

**The constructor: building the layout**

```csharp
    public MainPage()
    {
        BackgroundColor = Ui.Background;
        statePill = Ui.Card(stateText, padding: 0);
        statePill.Padding = new Thickness(14, 6);
        statePill.StrokeThickness = 0;
        statePill.VerticalOptions = LayoutOptions.Center;
        chartView = new GraphicsView { Drawable = chart };

        var header = Columns(12,
            (new VerticalStackLayout { Children = { Ui.Label("RackWatch", 26, bold: true), Ui.Label($"Server room · board {Board.Address}", color: Ui.Muted) } }, GridLength.Star),
            (statePill, GridLength.Auto),
            (Ui.Button("Sign out", SignOut, primary: false), GridLength.Auto));

        foreach (var (title, value) in new[] { ("Temperature", temp), ("Humidity", hum), ("Ventilation", vent), ("Server power", power), ("Fire", fire), ("Water leak", leak) })
        {
            tiles.ColumnDefinitions.Add(new ColumnDefinition(GridLength.Star));
            tiles.Add(Ui.Card(new VerticalStackLayout { Spacing = 6, Children = { Ui.Label(title, 13, Ui.Muted), value } }), tiles.ColumnDefinitions.Count - 1);
        }

        var chartCard = Ui.Card(Rows(16,
            new VerticalStackLayout { Spacing = 2, Children = { Ui.Label("Temperature", 16, bold: true), Ui.Label("Last 5 minutes · limits 27 °C and 30 °C", 13, Ui.Muted) } },
            chartView));

        var controls = Ui.Card(new VerticalStackLayout
        {
            Spacing = 10,
            Children =
            {
                Ui.Label("Controls", 16, bold: true),
                Ui.Button("Restore power", () => _ = Board.Send("reset")),
                Ui.Button("Test ventilation (3 s)", () => _ = Board.Send("test_vent"), primary: false),
                Ui.Label("Power comes back only when there is no fire or leak.", 12, Ui.Muted)
            }
        });

        var alertCard = Ui.Card(Rows(12, Ui.Label("Alerts", 16, bold: true), new ScrollView { Content = alerts }));

        var page = Rows(20, header, tiles, Columns(20,
            (chartCard, new GridLength(2, GridUnitType.Star)),
            (Rows(20, controls, alertCard), GridLength.Star)));
        page.Padding = 28;
        Content = page;
```

- **The pill** is a card with no border and small padding. Its color changes with the state.
- `new GraphicsView { Drawable = chart }` means "draw this area with our `Chart` class".
- **The header** is three columns:
    - The title and the board address. `GridLength.Star` means "take all the free space".
    - The state pill. `GridLength.Auto` means "only as wide as needed".
    - The Sign out button.
- **The tiles** come from a loop over six pairs (title, value label). For each pair, it adds one equal-width column and puts a card in it: a small gray title over the big value.
- **The chart card** has a title on top, and the chart fills the rest of the card.
- **The controls card** has two buttons.
    - Restore power sends `reset`. Test ventilation sends `test_vent`.
    - `() => _ = Board.Send("reset")` is a tiny piece of code for the button. `_ =` means "send it, don't wait for the answer".
    - The board only turns the power back on if there is no fire and no leak. The app cannot force it.
- **The alert card** has a title and a `ScrollView`, so you can scroll when the list is long.
- **The page** is three rows: header, tiles, and a bottom row. The bottom row has two columns: the chart gets `2*` (two parts), and controls + alerts get `1*` (one part). So the chart is two thirds of the width. `Padding = 28` keeps space around the edges.

## MainPage.cs, part 2 — new data, offline state, alerts, sign out

The rest of the constructor connects the page to `Board`. Then come the methods that update the screen.

**Connecting to Board and loading history** (end of the constructor)

```csharp
        Board.OnStatus = s => MainThread.BeginInvokeOnMainThread(() =>
        {
            Show(s);
            if (s.Temp is double t) chart.Add(t);
            chartView.Invalidate();
        });
        Board.OnAlert = a => MainThread.BeginInvokeOnMainThread(() => AddAlert(a));

        foreach (var t in Db.RecentTemps(TimeSpan.FromMinutes(5))) chart.Add(t);
        foreach (var a in Db.RecentAlerts(50)) AddAlert(a);
        if (Board.Last is { } last) Show(last);
        UpdateState();
        Dispatcher.StartTimer(TimeSpan.FromSeconds(1), () =>
        {
            UpdateState();
            return active;
        });
    }
```

- **OnStatus**: the page puts its code into Board's empty slot. Every new status will run this code.
    - `MainThread.BeginInvokeOnMainThread(...)`: `Board` runs in the background, but only the main thread may change the screen. This line asks the main thread to run the code.
    - `Show(s)` writes the new values in the tiles.
    - `s.Temp is double t` means "if there is a temperature, call it `t`". Then it is added to the chart.
    - `chartView.Invalidate()` tells the chart to draw itself again.
- **OnAlert** does the same for new alerts.
- Then the page fills itself from the database: the last 5 minutes of temperatures and the last 50 alerts. So after a restart the chart is not empty.
- `Board.Last is { } last` means "if there is a last status, call it `last`". It is shown at once, without waiting 2 s.
- **The timer** runs `UpdateState()` every 1 s. This is how "Board offline" appears even when no answers come. `return active;` keeps the timer going while the page is open.

**Show: write the values and pick the colors**

```csharp
    void Show(Status s)
    {
        state = s.State;
        Set(temp, s.Temp is double t ? $"{t:0.0} °C" : "—", s.Temp > 30 ? Ui.Red : s.Temp > 27 ? Ui.Amber : Ui.Ink);
        Set(hum, s.Hum is double h ? $"{h:0} %" : "—", s.Hum is < 30 or > 60 ? Ui.Amber : Ui.Ink);
        Set(vent, s.Vent ? "On" : "Off", s.Vent ? Ui.Blue : Ui.Ink);
        Set(power, s.Power ? "On" : "Off", s.Power ? Ui.Green : Ui.Red);
        Set(fire, s.Flame ? "Detected" : "OK", s.Flame ? Ui.Red : Ui.Green);
        Set(leak, s.Leak ? "Detected" : "OK", s.Leak ? Ui.Red : Ui.Green);
        UpdateState();
    }
```

| Tile | Text | Color |
| --- | --- | --- |
| Temperature | `24.6 °C` (one decimal), or — if empty | red above 30 °C, amber above 27 °C, else dark |
| Humidity | `45 %`, or — if empty | amber below 30 % or above 60 % |
| Ventilation | On / Off | blue when on |
| Server power | On / Off | green when on, red when off |
| Fire | Detected / OK | red / green |
| Water leak | Detected / OK | red / green |

- `{t:0.0}` writes the number with one decimal. `{h:0}` writes it with none.
- `s.Hum is < 30 or > 60` means "humidity is below 30 or above 60".
- These colors only help the eye. The real state (Normal, Warning, Critical) comes from the board.

**UpdateState: the header pill**

```csharp
    // Header pill: "Board offline" first, then the state decided by the board
    void UpdateState()
    {
        var online = Board.Online;
        (stateText.Text, statePill.BackgroundColor) =
            !online ? ("Board offline", Ui.Gray) :
            state switch { "normal" => ("Normal", Ui.Green), "warning" => ("Warning", Ui.Amber), _ => ("Critical", Ui.Red) };
        tiles.Opacity = online ? 1 : 0.5;
    }
```

- It sets the pill's text and color together, as a pair.
- If the board is offline: gray "Board offline". Else it follows the board's state: green Normal, amber Warning, red Critical.
- When offline, the tiles fade to half (`Opacity = 0.5`), to show the numbers are old.

**AddAlert and SignOut**

```csharp
    void AddAlert(Alert a)
    {
        var time = a.Time.ToString(a.Time.Date == DateTime.Today ? "HH:mm:ss" : "d MMM HH:mm");
        alerts.Children.Insert(0, Columns(10,
            (Ui.Label("●", 12, a.Critical ? Ui.Red : Ui.Amber), GridLength.Auto),
            (Ui.Label(a.Title, bold: true), GridLength.Star),
            (Ui.Label(time, 13, Ui.Muted), GridLength.Auto)));
        if (alerts.Children.Count > 50) alerts.Children.RemoveAt(50);
    }

    void SignOut()
    {
        active = false;
        Board.OnStatus = null;
        Board.OnAlert = null;
        Application.Current!.Windows[0].Page = new LoginPage();
    }
```

- **AddAlert** makes one row: a dot (red if critical, amber if warning), the title, and the time.
    - Alerts from today show `14:05:09`. Older ones show the day too, like `29 Nov 14:05`.
    - `Insert(0, ...)` puts the row at the top. If there are more than 50 rows, the oldest is removed.
- **SignOut** stops the timer (`active = false`), empties Board's two slots so it stops updating this page, and shows the login page again.

**Small helpers**

```csharp
    static Label Value() => Ui.Label("—", 26, bold: true);

    static void Set(Label label, string text, Color color)
    {
        label.Text = text;
        label.TextColor = color;
    }

    // Rows fit their content, the last row fills the remaining height
    static Grid Rows(double spacing, params View[] views)
    {
        var grid = new Grid { RowSpacing = spacing };
        for (var i = 0; i < views.Length; i++)
        {
            grid.RowDefinitions.Add(new RowDefinition(i == views.Length - 1 ? GridLength.Star : GridLength.Auto));
            grid.Add(views[i], 0, i);
        }
        return grid;
    }

    static Grid Columns(double spacing, params (View View, GridLength Width)[] cells)
    {
        var grid = new Grid { ColumnSpacing = spacing };
        for (var i = 0; i < cells.Length; i++)
        {
            grid.ColumnDefinitions.Add(new ColumnDefinition(cells[i].Width));
            grid.Add(cells[i].View, i);
        }
        return grid;
    }
}
```

- **Value** makes a big bold "—" label for a tile.
- **Set** changes a label's text and color in one line.
- **Rows** puts views one under another in a `Grid`. Each row is as tall as its content, except the last row, which fills the rest of the height.
- **Columns** puts views side by side. You give each one a width: `Auto` (as needed), `Star` (free space), or `2*` (two parts of the free space).
- `for (var i = 0; i < n; i++)` repeats the code for i = 0, 1, 2… up to n − 1.

## MainPage.cs, part 3 — the temperature chart

The chart is a small class at the end of `MainPage.cs`. It keeps the last 150 temperatures (5 minutes) and draws them as a blue line, with dashed lines at 27 °C and 30 °C.

```csharp
// Temperature line of the last 5 minutes with dashed 27 °C and 30 °C limits
class Chart : IDrawable
{
    public const int Size = 150;    // 150 readings x 2 s = 5 minutes
    readonly List<double> temps = [];

    public void Add(double temp)
    {
        temps.Add(temp);
        if (temps.Count > Size) temps.RemoveAt(0);
    }

    public void Draw(ICanvas canvas, RectF rect)
    {
        const double min = 15, max = 40;
        var area = rect.Inflate(-8, -12);
        float Y(double t) => area.Bottom - (float)((Math.Clamp(t, min, max) - min) / (max - min)) * area.Height;

        canvas.FontSize = 11;
        canvas.FontColor = Ui.Muted;
        canvas.SaveState();
        canvas.StrokeSize = 1;
        canvas.StrokeDashPattern = [4, 4];
        foreach (var (limit, color) in new[] { (27, Ui.Amber), (30, Ui.Red) })
        {
            canvas.StrokeColor = color;
            canvas.DrawLine(area.Left, Y(limit), area.Right, Y(limit));
            canvas.DrawString($"{limit} °C", area.Right, Y(limit) - 4, HorizontalAlignment.Right);
        }
        canvas.RestoreState();

        if (temps.Count < 2) return;
        var line = new PathF(area.Left, Y(temps[0]));
        for (var i = 1; i < temps.Count; i++)
            line.LineTo(area.Left + i * area.Width / (Size - 1), Y(temps[i]));
        canvas.StrokeColor = Ui.Blue;
        canvas.StrokeSize = 2.5f;
        canvas.StrokeLineJoin = LineJoin.Round;
        canvas.DrawPath(line);
    }
}
```

- `Chart : IDrawable` means "this class knows how to draw itself". The `GraphicsView` calls `Draw` every time we call `Invalidate()`.
- **Size = 150**: one reading every 2 s, so 150 readings = 5 minutes. `const` means the value never changes.
- **Add** puts a new temperature at the end of the list. If the list has more than 150, the oldest (number 0) is removed. So the chart always shows the last 5 minutes.
- **Draw** gets a `canvas` (what we draw on) and `rect` (the size of the area).
    - The chart shows 15 °C at the bottom and 40 °C at the top.
    - `rect.Inflate(-8, -12)` makes the area a bit smaller, to leave a margin.
    - **Y(t)** turns a temperature into a height in pixels. 15 °C is the bottom, 40 °C is the top, and 27.5 °C is the middle. `Math.Clamp` keeps values outside 15–40 on the edge of the chart.
- **The limit lines**: dashed (4 px line, 4 px gap), amber at 27 °C and red at 30 °C, each with a small label on the right.
    - `SaveState()` and `RestoreState()` remember the drawing settings and bring them back, so the blue line is not dashed.
- **The blue line**:
    - A line needs two points, so with fewer than 2 temperatures we stop (`return`).
    - `PathF` starts at the left with the first temperature. Each next point is one step to the right.
    - The step is the width divided by 149, so 150 points fill the whole width. With fewer points, the line fills only the left part and grows to the right.

## Small extra files

You rarely open these. They are here so you know what each one is for.

**publish.bat** — makes the ready-to-run app

```bat
@echo off
rem Builds RackWatch.exe into the "publish" folder. That folder runs on any Windows 10/11 PC, nothing to install.
cd /d "%~dp0"
set TFM=net9.0-windows10.0.19041.0
for /f %%v in ('dotnet --version') do set SDK=%%v
if "%SDK:~0,3%"=="10." set TFM=net10.0-windows10.0.19041.0
dotnet publish RackWatch.csproj -f %TFM% -c Release -p:RuntimeIdentifierOverride=win-x64 -p:WindowsPackageType=None -p:WindowsAppSDKSelfContained=true -p:SelfContained=true -o publish
pause
```

1. `@echo off` hides the commands; `rem` is a comment.
2. `cd /d "%~dp0"` goes to the folder where the `.bat` file is.
3. It uses .NET 9, or .NET 10 if your installed .NET version starts with "10.".
4. `dotnet publish` builds a Release version for 64-bit Windows into the `publish` folder. `SelfContained` puts .NET inside the folder, so the other PC needs nothing installed.
5. `pause` keeps the window open so you can read the result.

**Platforms/Windows/app.manifest** — Windows settings

```xml
<?xml version="1.0" encoding="utf-8"?>
<assembly manifestVersion="1.0" xmlns="urn:schemas-microsoft-com:asm.v1">
  <assemblyIdentity version="1.0.0.0" name="RackWatch.WinUI.app"/>

  <application xmlns="urn:schemas-microsoft-com:asm.v3">
    <windowsSettings>
      <dpiAware xmlns="http://schemas.microsoft.com/SMI/2005/WindowsSettings">true/PM</dpiAware>
      <dpiAwareness xmlns="http://schemas.microsoft.com/SMI/2016/WindowsSettings">PerMonitorV2, PerMonitor</dpiAwareness>
      <longPathAware xmlns="http://schemas.microsoft.com/SMI/2016/WindowsSettings">true</longPathAware>
    </windowsSettings>
  </application>
</assembly>
```

- `dpiAware` and `dpiAwareness` keep text sharp on high-resolution screens and when you move the window to another monitor.
- `longPathAware` allows very long file paths.

**Properties/launchSettings.json** — how Visual Studio runs the app

```json
{
  "profiles": {
    "Windows Machine": {
      "commandName": "Project",
      "nativeDebugging": false
    }
  }
}
```

This makes the "Windows Machine" choice next to the ▶ button.

**Resources/AppIcon/appicon.svg** — the app icon

A dark square with three light rows, like servers in a rack. Each row has a dot: two green and one amber. The project file turns it into the Windows icon.

## C# words to know

The C# words and signs used in this app, each with an example from our code.

| Word or sign | Meaning | Example in our code |
| --- | --- | --- |
| `namespace` | A family name for our classes. | `namespace RackWatch;` |
| `class` | A plan for an object: its data and its methods. | `class Chart : IDrawable` |
| `static` | Belongs to the class itself. You use it without making an object. | `Board.Send("reset")` |
| `record` | A small class that only holds data. | `record User(string Name, string Password)` |
| `: Something` | "Is a kind of" Something, and gets its behavior. | `LoginPage : ContentPage` |
| constructor | Code that runs once when the object is made. Same name as the class. | `public MainPage() { ... }` |
| property | A value with `get` and `set`. It can read or write something behind it. | `Db.BoardAddress` reads `board.txt` |
| `readonly` | Set once, then never pointed at something else. | `readonly Chart chart = new();` |
| `const` | A fixed value, known when the code is built. | `const int Size = 150;` |
| `=>` | Short form for "return this". | `static string Url(string path) => $"http://{Address}/{path}";` |
| lambda | A small piece of code you pass around, written with `=>`. | `u => u.Name == name` |
| `Action` | A slot for a piece of code to run later. | `Action<Status>? OnStatus` |
| `?` after a type | The value can be empty (`null`). | `double? Temp` |
| `?.` | "Only if not empty." | `OnStatus?.Invoke(status)` |
| `??` | "If empty, use this instead." | `color ?? Ink` |
| `a ? b : c` | If a is true, b, else c. | `s.Vent ? "On" : "Off"` |
| `$"...{x}..."` | Text with values put inside. | `$"{t:0.0} °C"` |
| `is double t` | "If it has a value, call it t." | `if (s.Temp is double t)` |
| `switch` | Pick a result by the value. `_` means "anything else". | `state switch { "normal" => ... }` |
| `(a, b)` | A pair of values (a tuple). | `("Board offline", Ui.Gray)` |
| `List<T>` | A list that grows. `T` is the type of the items. | `List<double> temps` |
| `[]` | An empty list. | `readonly List<double> temps = [];` |
| `async` / `await` | Wait for something slow (like the network) without freezing the window. | `await Http.GetStringAsync(...)` |
| `Task` | Work that runs or finishes later. | `Task.Run(Poll)`, `Task.Delay(2000)` |
| `_ =` | "I don't need the result." | `_ = Board.Send("reset")` |
| `try` / `catch` | Try the code; if it fails, run `catch` instead of crashing. | the loop in `Board.Poll` |
| `using var` | Close this thing by itself at the end of the method. | `using var db = new SqliteConnection(...)` |
| `foreach` | Do this for each item in a list. | `foreach (var a in Db.RecentAlerts(50))` |
| `Where` / `Any` | Filter a list / check if any item matches. | `Users.Any(u => u.Name == name)` |
| HTTP GET / POST | Ask for data / send data or a command. | `GET /status`, `POST /reset` |
| JSON | Text format for data: `{"temp":24.6}`. | the board's answer |
| SQLite | A small database stored in one file. | `history.db` |
