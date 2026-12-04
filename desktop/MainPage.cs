namespace RackWatch;

public sealed class MainPage : Form
{
    private readonly Label temp = Value(), hum = Value(), vent = Value(), power = Value(), fire = Value(), leak = Value();
    private readonly Label stateText = new() { AutoSize = true, Font = new Font("Segoe UI", 10, FontStyle.Bold), Padding = new Padding(12, 8, 12, 8) };
    private readonly Panel statePill = new() { AutoSize = true, AutoSizeMode = AutoSizeMode.GrowAndShrink };
    private readonly TableLayoutPanel tiles = new() { Dock = DockStyle.Fill, ColumnCount = 6, RowCount = 1, Padding = new Padding(0, 8, 0, 8) };
    private readonly FlowLayoutPanel alerts = new() { Dock = DockStyle.Fill, FlowDirection = FlowDirection.TopDown, WrapContents = false, AutoScroll = true };
    private readonly TemperatureChart chart = new() { Dock = DockStyle.Fill, BackColor = Color.White };
    private readonly System.Windows.Forms.Timer stateTimer = new() { Interval = 1000 };
    private string state = "normal";

    public MainPage()
    {
        Text = "RackWatch — Server room";
        StartPosition = FormStartPosition.CenterParent;
        ClientSize = new Size(1180, 760);
        MinimumSize = new Size(980, 640);
        BackColor = Color.FromArgb(244, 246, 250);
        Font = new Font("Segoe UI", 10);

        var root = new TableLayoutPanel { Dock = DockStyle.Fill, Padding = new Padding(24), ColumnCount = 1, RowCount = 3 };
        root.RowStyles.Add(new RowStyle(SizeType.Absolute, 72));
        root.RowStyles.Add(new RowStyle(SizeType.Absolute, 116));
        root.RowStyles.Add(new RowStyle(SizeType.Percent, 100));
        Controls.Add(root);

        var header = new TableLayoutPanel { Dock = DockStyle.Fill, ColumnCount = 3, RowCount = 1 };
        header.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 100));
        header.ColumnStyles.Add(new ColumnStyle(SizeType.AutoSize));
        header.ColumnStyles.Add(new ColumnStyle(SizeType.AutoSize));
        header.Controls.Add(new Label { Text = "RackWatch\nServer room · room1", Dock = DockStyle.Fill, Font = new Font("Segoe UI", 16, FontStyle.Bold), ForeColor = Color.FromArgb(17, 24, 39) }, 0, 0);
        statePill.Controls.Add(stateText);
        header.Controls.Add(statePill, 1, 0);
        header.Controls.Add(MakeButton("Sign out", () => Close(), false), 2, 0);
        root.Controls.Add(header, 0, 0);

        var metricData = new[] { ("Temperature", temp), ("Humidity", hum), ("Ventilation", vent), ("Server power", power), ("Fire", fire), ("Water leak", leak) };
        for (var i = 0; i < metricData.Length; i++)
        {
            tiles.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 100f / metricData.Length));
            var tile = Card();
            var content = new TableLayoutPanel { Dock = DockStyle.Fill, RowCount = 2, ColumnCount = 1 };
            content.RowStyles.Add(new RowStyle(SizeType.Percent, 42));
            content.RowStyles.Add(new RowStyle(SizeType.Percent, 58));
            content.Controls.Add(new Label { Text = metricData[i].Item1, Dock = DockStyle.Fill, ForeColor = Color.FromArgb(107, 114, 128), Font = new Font("Segoe UI", 9) }, 0, 0);
            content.Controls.Add(metricData[i].Item2, 0, 1);
            tile.Controls.Add(content);
            tiles.Controls.Add(tile, i, 0);
        }
        root.Controls.Add(tiles, 0, 1);

        var lower = new TableLayoutPanel { Dock = DockStyle.Fill, ColumnCount = 2, RowCount = 1, Padding = new Padding(0, 8, 0, 0) };
        lower.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 68));
        lower.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 32));
        root.Controls.Add(lower, 0, 2);

        var chartCard = Card();
        chartCard.Padding = new Padding(16);
        var chartLayout = new TableLayoutPanel { Dock = DockStyle.Fill, ColumnCount = 1, RowCount = 2 };
        chartLayout.RowStyles.Add(new RowStyle(SizeType.Absolute, 52));
        chartLayout.RowStyles.Add(new RowStyle(SizeType.Percent, 100));
        chartLayout.Controls.Add(new Label { Text = "Temperature\nLast 5 minutes · limits 27 °C and 30 °C", Dock = DockStyle.Fill, Font = new Font("Segoe UI", 11, FontStyle.Bold) }, 0, 0);
        chartLayout.Controls.Add(chart, 0, 1);
        chartCard.Controls.Add(chartLayout);
        lower.Controls.Add(chartCard, 0, 0);

        var right = new TableLayoutPanel { Dock = DockStyle.Fill, ColumnCount = 1, RowCount = 2, Padding = new Padding(12, 0, 0, 0) };
        right.RowStyles.Add(new RowStyle(SizeType.Absolute, 178));
        right.RowStyles.Add(new RowStyle(SizeType.Percent, 100));
        lower.Controls.Add(right, 1, 0);

        var controlCard = Card();
        controlCard.Padding = new Padding(16);
        var controlLayout = new FlowLayoutPanel { Dock = DockStyle.Fill, FlowDirection = FlowDirection.TopDown, WrapContents = false };
        controlLayout.Controls.Add(new Label { Text = "Controls", AutoSize = true, Font = new Font("Segoe UI", 12, FontStyle.Bold) });
        controlLayout.Controls.Add(MakeButton("Restore power", () => _ = Mqtt.Send("reset"), true));
        controlLayout.Controls.Add(MakeButton("Test ventilation (3 s)", () => _ = Mqtt.Send("test_vent"), false));
        controlLayout.Controls.Add(new Label { Text = "Power comes back only when there is no fire or leak.", AutoSize = true, ForeColor = Color.FromArgb(107, 114, 128), Font = new Font("Segoe UI", 8) });
        controlCard.Controls.Add(controlLayout);
        right.Controls.Add(controlCard, 0, 0);

        var alertCard = Card();
        alertCard.Padding = new Padding(16);
        var alertLayout = new TableLayoutPanel { Dock = DockStyle.Fill, ColumnCount = 1, RowCount = 2 };
        alertLayout.RowStyles.Add(new RowStyle(SizeType.Absolute, 32));
        alertLayout.RowStyles.Add(new RowStyle(SizeType.Percent, 100));
        alertLayout.Controls.Add(new Label { Text = "Alerts", Dock = DockStyle.Fill, Font = new Font("Segoe UI", 12, FontStyle.Bold) }, 0, 0);
        alertLayout.Controls.Add(alerts, 0, 1);
        alertCard.Controls.Add(alertLayout);
        right.Controls.Add(alertCard, 0, 1);

        Mqtt.OnStatus = s => OnUi(() =>
        {
            ShowStatus(s);
            if (s.Temp is double value) chart.Add(value);
        });
        Mqtt.OnAlert = a => OnUi(() => AddAlert(a));

        foreach (var value in Db.RecentTemps(TimeSpan.FromMinutes(5))) chart.Add(value);
        foreach (var alert in Db.RecentAlerts(50)) AddAlert(alert);
        if (Mqtt.Last is { } last) ShowStatus(last);
        UpdateState();
        stateTimer.Tick += (_, _) => UpdateState();
        stateTimer.Start();
        FormClosed += (_, _) =>
        {
            stateTimer.Stop();
            Mqtt.OnStatus = null;
            Mqtt.OnAlert = null;
        };
    }

    private void ShowStatus(Status s)
    {
        state = s.State;
        Set(temp, s.Temp is double t ? $"{t:0.0} °C" : "—", s.Temp > 30 ? Color.Firebrick : s.Temp > 27 ? Color.DarkOrange : Color.FromArgb(17, 24, 39));
        Set(hum, s.Hum is double h ? $"{h:0} %" : "—", s.Hum is < 30 or > 60 ? Color.DarkOrange : Color.FromArgb(17, 24, 39));
        Set(vent, s.Vent ? "On" : "Off", s.Vent ? Color.RoyalBlue : Color.FromArgb(17, 24, 39));
        Set(power, s.Power ? "On" : "Off", s.Power ? Color.ForestGreen : Color.Firebrick);
        Set(fire, s.Flame ? "Detected" : "OK", s.Flame ? Color.Firebrick : Color.ForestGreen);
        Set(leak, s.Leak ? "Detected" : "OK", s.Leak ? Color.Firebrick : Color.ForestGreen);
        UpdateState();
    }

    private void UpdateState()
    {
        var online = Mqtt.BoardOnline;
        var (text, color) = !Mqtt.Connected ? ("No broker connection", Color.Gray) :
            !online ? ("Board offline", Color.Gray) : state switch
            {
                "normal" => ("Normal", Color.ForestGreen),
                "warning" => ("Warning", Color.DarkOrange),
                _ => ("Critical", Color.Firebrick)
            };
        stateText.Text = text;
        statePill.BackColor = color;
        stateText.ForeColor = Color.White;
        tiles.BackColor = BackColor;
        tiles.Enabled = online;
        tiles.ForeColor = Color.FromArgb(17, 24, 39);
        tiles.Invalidate();
    }

    private void AddAlert(Alert alert)
    {
        var row = new Panel { Width = alerts.ClientSize.Width - 24, Height = 34, Margin = new Padding(0, 0, 0, 5) };
        row.Controls.Add(new Label { Text = "●", ForeColor = alert.Critical ? Color.Firebrick : Color.DarkOrange, AutoSize = true, Location = new Point(0, 7) });
        row.Controls.Add(new Label { Text = alert.Title, AutoSize = true, Font = new Font("Segoe UI", 9, FontStyle.Bold), Location = new Point(20, 6) });
        row.Controls.Add(new Label { Text = alert.Time.ToString("HH:mm:ss"), AutoSize = true, ForeColor = Color.Gray, Anchor = AnchorStyles.Top | AnchorStyles.Right, Location = new Point(Math.Max(100, row.Width - 75), 7) });
        alerts.Controls.Add(row);
        alerts.Controls.SetChildIndex(row, 0);
        while (alerts.Controls.Count > 50) alerts.Controls.RemoveAt(alerts.Controls.Count - 1);
    }

    private void OnUi(Action action)
    {
        if (IsDisposed || !IsHandleCreated) return;
        try { BeginInvoke(action); } catch (InvalidOperationException) { }
    }

    private static Label Value() => new() { Text = "—", Dock = DockStyle.Fill, Font = new Font("Segoe UI", 17, FontStyle.Bold), ForeColor = Color.FromArgb(17, 24, 39) };
    private static void Set(Label label, string text, Color color) { label.Text = text; label.ForeColor = color; }
    private static Panel Card() => new() { Dock = DockStyle.Fill, BackColor = Color.White, Margin = new Padding(5), Padding = new Padding(12) };
    private static Button MakeButton(string text, Action action, bool primary) => new Button
    {
        Text = text,
        Width = 250,
        Height = 36,
        Margin = new Padding(0, 6, 0, 0),
        FlatStyle = FlatStyle.Flat,
        BackColor = primary ? Color.FromArgb(17, 24, 39) : Color.White,
        ForeColor = primary ? Color.White : Color.FromArgb(17, 24, 39),
        UseVisualStyleBackColor = false,
        Cursor = Cursors.Hand
    }.Tap(action);
}

internal sealed class TemperatureChart : Control
{
    public const int SampleCount = 150;
    private readonly List<double> temperatures = [];
    private const double Min = 15, Max = 40;

    public TemperatureChart()
    {
        DoubleBuffered = true;
        ResizeRedraw = true;
    }

    public void Add(double value)
    {
        temperatures.Add(value);
        if (temperatures.Count > SampleCount) temperatures.RemoveAt(0);
        Invalidate();
    }

    protected override void OnPaint(PaintEventArgs e)
    {
        base.OnPaint(e);
        var area = RectangleF.Inflate(ClientRectangle, -38, -18);
        if (area.Width <= 0 || area.Height <= 0) return;
        float Y(double value) => area.Bottom - (float)((Math.Clamp(value, Min, Max) - Min) / (Max - Min)) * area.Height;

        using var muted = new SolidBrush(Color.Gray);
        using var labelFont = new Font("Segoe UI", 8);
        using var amberPen = new Pen(Color.DarkOrange, 1) { DashPattern = [4, 4] };
        using var redPen = new Pen(Color.Firebrick, 1) { DashPattern = [4, 4] };
        e.Graphics.DrawString("40 °C", labelFont, muted, 0, area.Top - 8);
        e.Graphics.DrawString("15 °C", labelFont, muted, 0, area.Bottom - 8);
        e.Graphics.DrawLine(amberPen, area.Left, Y(27), area.Right, Y(27));
        e.Graphics.DrawLine(redPen, area.Left, Y(30), area.Right, Y(30));
        e.Graphics.DrawString("27 °C", labelFont, muted, area.Right - 42, Y(27) - 16);
        e.Graphics.DrawString("30 °C", labelFont, muted, area.Right - 42, Y(30) - 16);

        if (temperatures.Count < 2) return;
        using var linePen = new Pen(Color.RoyalBlue, 2.5f) { LineJoin = System.Drawing.Drawing2D.LineJoin.Round };
        var points = temperatures.Select((value, index) => new PointF(
            area.Left + index * area.Width / (SampleCount - 1), Y(value))).ToArray();
        e.Graphics.DrawLines(linePen, points);
    }
}
