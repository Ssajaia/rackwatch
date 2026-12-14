using System.Net.Http.Headers;
using System.Text;

namespace RackWatch;

// The part of the app that talks to the ESP32 (its web server on port 80):
//   GET  /status     every 2 s: the board's values, state and alerts
//   POST /reset      the "Restore power" button
//   POST /test_vent  the "Test ventilation" button
//   POST /users      the accounts, so the board can pass them to the server for the phone app
// The board decides the state; the app only shows it and saves it.
public static class Board
{
    // The password of the board's web server
    const string User = "rackwatch";
    const string Password = "rackpass";

    static readonly HttpClient Http = CreateHttpClient();
    static DateTime lastSeen;          // when the board answered last
    static DateTime lastAccountsCopy;  // when the accounts were copied last
    static int lastAlertId = -1;       // the newest alert number seen so far (-1 = no answer yet)

    public static string Address { get; set; } = Db.BoardAddress;
    public static Status? Last { get; private set; }                // the board's last answer
    public static Action<Status>? OnStatus;                         // MainPage: show the new values
    public static Action<Alert>? OnAlert;                           // MainPage: add a new alert

    // Online while the answers keep coming
    public static bool Online => DateTime.Now - lastSeen < TimeSpan.FromSeconds(10);

    public static void Start()
    {
        Task.Run(Poll);
    }

    // Sends a button command: "reset" or "test_vent"
    public static async Task Send(string command)
    {
        try
        {
            await Http.PostAsync(Url(command), null);
        }
        catch
        {
            // the board can't be reached: the header already shows "Board offline"
        }
    }

    // After a new account: copy the accounts with the next answer, not a minute later
    public static void CopyAccountsSoon()
    {
        lastAccountsCopy = DateTime.MinValue;
    }

    // One HttpClient for the whole app. It sends the board's password with every request
    // and gives up after 1.5 s, so a missing board never blocks the app.
    static HttpClient CreateHttpClient()
    {
        var handler = new HttpClientHandler { UseProxy = false };  // the board is in the local network
        var http = new HttpClient(handler) { Timeout = TimeSpan.FromSeconds(1.5) };

        byte[] login = Encoding.UTF8.GetBytes(User + ":" + Password);
        string encoded = Convert.ToBase64String(login);
        http.DefaultRequestHeaders.Authorization = new AuthenticationHeaderValue("Basic", encoded);
        return http;
    }

    static string Url(string path)
    {
        return "http://" + Address + "/" + path;
    }

    static async Task Poll()
    {
        while (true)
        {
            try
            {
                string json = await Http.GetStringAsync(Url("status"));
                Update(Json.Parse<Status>(json));

                if (DateTime.Now - lastAccountsCopy > TimeSpan.FromMinutes(1))
                {
                    await CopyAccounts();
                }
            }
            catch
            {
                // no answer: after 10 s the app shows "Board offline"
            }
            await Task.Delay(2000);
        }
    }

    // POST /users with all accounts as JSON
    static async Task CopyAccounts()
    {
        string json = Json.Write(Db.Users);
        var body = new StringContent(json, Encoding.UTF8, "application/json");
        HttpResponseMessage answer = await Http.PostAsync(Url("users"), body);
        if (answer.IsSuccessStatusCode)
        {
            lastAccountsCopy = DateTime.Now;
        }
    }

    // A new answer from the board: save it, show it and pass on the new alerts
    static void Update(Status status)
    {
        lastSeen = DateTime.Now;
        Last = status;
        Db.Save(status);
        OnStatus?.Invoke(status);

        // The board numbers its alerts 1, 2, 3, ... so a higher number means a new alert
        Alert[] alerts = status.Alerts ?? Array.Empty<Alert>();
        int newest = 0;
        if (alerts.Length > 0) newest = alerts[alerts.Length - 1].Id;

        if (newest < lastAlertId) lastAlertId = 0;  // the board restarted and counts from 1 again

        // The first answer only remembers the newest number: alerts from before the app started are skipped
        if (lastAlertId >= 0)
        {
            foreach (Alert alert in alerts)
            {
                if (alert.Id <= lastAlertId) continue;  // already seen
                Db.Save(alert);
                OnAlert?.Invoke(alert);
            }
        }
        lastAlertId = Math.Max(lastAlertId, newest);
    }
}
