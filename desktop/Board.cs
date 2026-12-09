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
