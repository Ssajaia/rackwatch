namespace RackWatch;

public sealed class LoginPage : Form
{
    private readonly TextBox nameEntry = new() { PlaceholderText = "Username", Dock = DockStyle.Top };
    private readonly TextBox passwordEntry = new() { PlaceholderText = "Password", UseSystemPasswordChar = true, Dock = DockStyle.Top };
    private readonly Label error = new() { ForeColor = Color.Firebrick, AutoSize = true, Visible = false };

    private string UserName => nameEntry.Text.Trim();
    private string Password => passwordEntry.Text;

    public LoginPage()
    {
        Text = "RackWatch";
        StartPosition = FormStartPosition.CenterScreen;
        ClientSize = new Size(460, 400);
        MinimumSize = new Size(420, 360);
        BackColor = Color.FromArgb(244, 246, 250);
        Font = new Font("Segoe UI", 10);

        var card = new TableLayoutPanel
        {
            ColumnCount = 1,
            RowCount = 6,
            Dock = DockStyle.Fill,
            Padding = new Padding(42, 34, 42, 34),
            BackColor = Color.White
        };
        card.RowStyles.Add(new RowStyle(SizeType.Absolute, 76));
        card.RowStyles.Add(new RowStyle(SizeType.Absolute, 46));
        card.RowStyles.Add(new RowStyle(SizeType.Absolute, 46));
        card.RowStyles.Add(new RowStyle(SizeType.Absolute, 34));
        card.RowStyles.Add(new RowStyle(SizeType.Absolute, 48));
        card.RowStyles.Add(new RowStyle(SizeType.Absolute, 48));

        card.Controls.Add(new Label
        {
            Text = "RackWatch\nServer room monitoring",
            Dock = DockStyle.Fill,
            Font = new Font("Segoe UI", 15, FontStyle.Bold),
            ForeColor = Color.FromArgb(17, 24, 39),
            TextAlign = ContentAlignment.MiddleLeft
        }, 0, 0);
        card.Controls.Add(nameEntry, 0, 1);
        card.Controls.Add(passwordEntry, 0, 2);
        card.Controls.Add(error, 0, 3);
        card.Controls.Add(CreateButton("Sign in", SignIn, true), 0, 4);
        card.Controls.Add(CreateButton("Create account", Register, false), 0, 5);

        var host = new Panel { Dock = DockStyle.Fill, Padding = new Padding(18), BackColor = BackColor };
        host.Controls.Add(card);
        Controls.Add(host);
        AcceptButton = (Button)card.GetControlFromPosition(0, 4)!;
        passwordEntry.KeyDown += (_, e) => { if (e.KeyCode == Keys.Enter) SignIn(); };
    }

    private void SignIn()
    {
        if (Db.Login(UserName, Password)) OpenDashboard();
        else Fail("Wrong username or password");
    }

    private void Register()
    {
        if (UserName.Length < 3 || Password.Length < 4) Fail("Use at least 3 letters for the name and 4 for the password");
        else if (!Db.Register(UserName, Password)) Fail("This username already exists");
        else OpenDashboard();
    }

    private void Fail(string message)
    {
        error.Text = message;
        error.Visible = true;
    }

    private void OpenDashboard()
    {
        Mqtt.Start();
        Hide();
        using var dashboard = new MainPage();
        dashboard.ShowDialog(this);
        Show();
        passwordEntry.Clear();
    }

    private static Button CreateButton(string text, Action action, bool primary) => new Button
    {
        Text = text,
        Dock = DockStyle.Fill,
        Margin = new Padding(0, 4, 0, 4),
        FlatStyle = FlatStyle.Flat,
        BackColor = primary ? Color.FromArgb(17, 24, 39) : Color.White,
        ForeColor = primary ? Color.White : Color.FromArgb(17, 24, 39),
        UseVisualStyleBackColor = false,
        Cursor = Cursors.Hand
    }.Tap(action);
}

internal static class ControlExtensions
{
    public static T Tap<T>(this T control, Action action) where T : Control
    {
        control.Click += (_, _) => action();
        return control;
    }
}
