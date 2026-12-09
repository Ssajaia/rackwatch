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
