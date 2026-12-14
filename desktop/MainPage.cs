namespace RackWatch;

// The main page after sign-in:
//   header  name, board address, state ("Normal", "Warning", "Critical" or "Board offline"), Sign out
//   tiles   the 6 values from the board
//   chart   the temperature of the last 5 minutes
//   right   the two control buttons and the alerts list
public class MainPage : ContentPage
{
    readonly Label temp = Value();
    readonly Label hum = Value();
    readonly Label vent = Value();
    readonly Label power = Value();
    readonly Label fire = Value();
    readonly Label leak = Value();

    readonly Label stateText = Ui.Label(size: 13, color: Colors.White, bold: true);
    readonly Border statePill;
    readonly Grid tiles = new() { ColumnSpacing = 16 };
    readonly VerticalStackLayout alerts = new() { Spacing = 12 };
    readonly Label noAlerts = Ui.Label("No alerts yet", 13, Ui.Muted);
    readonly Button restoreButton;
    readonly Button testVentButton;
    readonly Chart chart = new();
    readonly GraphicsView chartView;

    string state = "normal";
    bool active = true;

    public MainPage()
    {
        BackgroundColor = Ui.Background;

        statePill = Ui.Card(stateText, padding: 0);
        statePill.Padding = new Thickness(14, 6);
        statePill.StrokeThickness = 0;
        statePill.VerticalOptions = LayoutOptions.Center;

        chartView = new GraphicsView { Drawable = chart };
        restoreButton = Ui.Button("Restore power", RestorePower);
        testVentButton = Ui.Button("Test ventilation (3 s)", TestVentilation, primary: false);

        var header = Columns(12,
            (HeaderTitle(), GridLength.Star),
            (statePill, GridLength.Auto),
            (Ui.Button("Sign out", SignOut, primary: false), GridLength.Auto));

        AddTile("Temperature", temp);
        AddTile("Humidity", hum);
        AddTile("Ventilation", vent);
        AddTile("Server power", power);
        AddTile("Fire", fire);
        AddTile("Water leak", leak);

        var chartTitle = new VerticalStackLayout
        {
            Spacing = 2,
            Children =
            {
                Ui.Label("Temperature", 16, bold: true),
                Ui.Label("Last 5 minutes · limits 27 °C and 30 °C", 13, Ui.Muted),
            },
        };
        var chartCard = Ui.Card(Rows(16, chartTitle, chartView));

        var controls = Ui.Card(new VerticalStackLayout
        {
            Spacing = 10,
            Children =
            {
                Ui.Label("Controls", 16, bold: true),
                restoreButton,
                testVentButton,
                Ui.Label("Power comes back only when there is no fire or leak.", 12, Ui.Muted),
            },
        });

        // The alerts list starts with "No alerts yet"; the first alert replaces it
        alerts.Children.Add(noAlerts);
        var alertsTitle = Ui.Label("Alerts", 16, bold: true);
        var alertCard = Ui.Card(Rows(12, alertsTitle, new ScrollView { Content = alerts }));

        var right = Rows(20, controls, alertCard);
        var bottom = Columns(20, (chartCard, new GridLength(2, GridUnitType.Star)), (right, GridLength.Star));

        var page = Rows(20, header, tiles, bottom);
        page.Padding = 28;
        Content = page;

        Board.OnStatus = OnBoardStatus;
        Board.OnAlert = OnBoardAlert;

        foreach (double t in Db.RecentTemps(TimeSpan.FromMinutes(5))) chart.Add(t);
        foreach (Alert a in Db.RecentAlerts(50)) AddAlert(a);
        if (Board.Last != null) Show(Board.Last);
        UpdateState();

        Dispatcher.StartTimer(TimeSpan.FromSeconds(1), () =>
        {
            UpdateState();
            return active;
        });
    }

    static View HeaderTitle()
    {
        var name = Ui.Label("RackWatch", 26, bold: true);
        var place = Ui.Label("Server room · board " + Board.Address, color: Ui.Muted);
        return new VerticalStackLayout { Children = { name, place } };
    }

    void AddTile(string title, Label value)
    {
        var content = new VerticalStackLayout
        {
            Spacing = 6,
            Children = { Ui.Label(title, 13, Ui.Muted), value },
        };
        tiles.ColumnDefinitions.Add(new ColumnDefinition(GridLength.Star));
        int column = tiles.ColumnDefinitions.Count - 1;
        tiles.Add(Ui.Card(content), column);
    }

    async void RestorePower()
    {
        await Board.Send("reset");
    }

    async void TestVentilation()
    {
        await Board.Send("test_vent");
    }

    void OnBoardStatus(Status status)
    {
        MainThread.BeginInvokeOnMainThread(() => ShowStatus(status));
    }

    void OnBoardAlert(Alert alert)
    {
        MainThread.BeginInvokeOnMainThread(() => AddAlert(alert));
    }

    void ShowStatus(Status status)
    {
        Show(status);
        if (status.Temp != null) chart.Add(status.Temp.Value);
        chartView.Invalidate();
    }

    void Show(Status s)
    {
        state = s.State;

        if (s.Temp is double t) Set(temp, $"{t:0.0} °C", TempColor(t));
        else Set(temp, "—", Ui.Ink);

        if (s.Hum is double h) Set(hum, $"{h:0} %", HumColor(h));
        else Set(hum, "—", Ui.Ink);

        Set(vent, s.Vent ? "On" : "Off", s.Vent ? Ui.Blue : Ui.Ink);
        Set(power, s.Power ? "On" : "Off", s.Power ? Ui.Green : Ui.Red);
        Set(fire, s.Flame ? "Detected" : "OK", s.Flame ? Ui.Red : Ui.Green);
        Set(leak, s.Leak ? "Detected" : "OK", s.Leak ? Ui.Red : Ui.Green);
        UpdateState();
    }

    // Red above 30 °C, orange above 27 °C: the same limits as the board
    static Color TempColor(double t)
    {
        if (t > 30) return Ui.Red;
        if (t > 27) return Ui.Amber;
        return Ui.Ink;
    }

    // Orange below 30 % or above 60 %
    static Color HumColor(double h)
    {
        if (h < 30 || h > 60) return Ui.Amber;
        return Ui.Ink;
    }

    // The state in the header. "Board offline" when no answer came for 10 s.
    void UpdateState()
    {
        bool online = Board.Online;

        if (!online) SetState("Board offline", Ui.Gray);
        else if (state == "normal") SetState("Normal", Ui.Green);
        else if (state == "warning") SetState("Warning", Ui.Amber);
        else SetState("Critical", Ui.Red);

        // While the board is offline, the old values are faded and the buttons are off
        tiles.Opacity = online ? 1 : 0.5;
        restoreButton.IsEnabled = online;
        testVentButton.IsEnabled = online;
        restoreButton.Opacity = online ? 1 : 0.5;
        testVentButton.Opacity = online ? 1 : 0.5;
    }

    void SetState(string text, Color color)
    {
        stateText.Text = text;
        statePill.BackgroundColor = color;
    }

    // Adds an alert at the top of the list (the list keeps the newest 50)
    void AddAlert(Alert a)
    {
        string format = "HH:mm:ss";
        if (a.Time.Date != DateTime.Today) format = "d MMM HH:mm";  // older alerts also show the day

        var dot = Ui.Label("●", 12, a.Critical ? Ui.Red : Ui.Amber);
        var title = Ui.Label(a.Title, bold: true);
        var time = Ui.Label(a.Time.ToString(format), 13, Ui.Muted);
        var row = Columns(10, (dot, GridLength.Auto), (title, GridLength.Star), (time, GridLength.Auto));

        alerts.Children.Remove(noAlerts);  // there is an alert now
        alerts.Children.Insert(0, row);
        if (alerts.Children.Count > 50) alerts.Children.RemoveAt(50);
    }

    void SignOut()
    {
        active = false;
        Board.OnStatus = null;
        Board.OnAlert = null;

        var window = Application.Current!.Windows[0];
        window.Page = new LoginPage();
    }

    static Label Value()
    {
        return Ui.Label("—", 26, bold: true);
    }

    static void Set(Label label, string text, Color color)
    {
        label.Text = text;
        label.TextColor = color;
    }

    static Grid Rows(double spacing, params View[] views)
    {
        var grid = new Grid { RowSpacing = spacing };
        for (int i = 0; i < views.Length; i++)
        {
            bool last = i == views.Length - 1;
            grid.RowDefinitions.Add(new RowDefinition(last ? GridLength.Star : GridLength.Auto));
            grid.Add(views[i], 0, i);
        }
        return grid;
    }

    static Grid Columns(double spacing, params (View View, GridLength Width)[] cells)
    {
        var grid = new Grid { ColumnSpacing = spacing };
        for (int i = 0; i < cells.Length; i++)
        {
            grid.ColumnDefinitions.Add(new ColumnDefinition(cells[i].Width));
            grid.Add(cells[i].View, i);
        }
        return grid;
    }
}

// The temperature line of the last 5 minutes, with dashed lines at 27 °C and 30 °C
class Chart : IDrawable
{
    public const int Size = 150;
    const double Min = 15, Max = 40;
    readonly List<double> temps = new();

    // Adds a reading; after 5 minutes the oldest one drops out
    public void Add(double temp)
    {
        temps.Add(temp);
        if (temps.Count > Size) temps.RemoveAt(0);
    }

    public void Draw(ICanvas canvas, RectF rect)
    {
        var area = new RectF(rect.X + 8, rect.Y + 12, rect.Width - 16, rect.Height - 36);
        canvas.FontSize = 11;
        canvas.FontColor = Ui.Muted;

        DrawLimit(canvas, area, 27, Ui.Amber);
        DrawLimit(canvas, area, 30, Ui.Red);

        // The time labels: the oldest reading is on the left, the newest on the right
        canvas.DrawString("5 min ago", area.Left, area.Bottom + 20, HorizontalAlignment.Left);
        canvas.DrawString("now", area.Right, area.Bottom + 20, HorizontalAlignment.Right);

        if (temps.Count < 2) return;

        // The newest reading is at the right edge ("now"), the older ones go to the left
        float step = area.Width / (Size - 1);
        int count = temps.Count;
        var line = new PathF(area.Right - (count - 1) * step, Y(area, temps[0]));
        for (int i = 1; i < count; i++)
        {
            float x = area.Right - (count - 1 - i) * step;
            line.LineTo(x, Y(area, temps[i]));
        }

        canvas.StrokeColor = Ui.Blue;
        canvas.StrokeSize = 2.5f;
        canvas.StrokeLineJoin = LineJoin.Round;
        canvas.DrawPath(line);
    }

    static void DrawLimit(ICanvas canvas, RectF area, double limit, Color color)
    {
        float y = Y(area, limit);
        canvas.SaveState();
        canvas.StrokeColor = color;
        canvas.StrokeSize = 1;
        canvas.StrokeDashPattern = new float[] { 4, 4 };
        canvas.DrawLine(area.Left, y, area.Right, y);
        canvas.RestoreState();
        canvas.DrawString($"{limit} °C", area.Right, y - 4, HorizontalAlignment.Right);
    }

    static float Y(RectF area, double t)
    {
        double clamped = Math.Clamp(t, Min, Max);
        double part = (clamped - Min) / (Max - Min);
        return area.Bottom - (float)part * area.Height;
    }
}
