namespace RackWatch;

// The first page: sign in or create an account, and type the board's address
public class LoginPage : ContentPage
{
    readonly Entry nameEntry = new() { Placeholder = "Username" };
    readonly Entry passwordEntry = new() { Placeholder = "Password", IsPassword = true };
    readonly Entry boardEntry = new() { Placeholder = "Board address", Text = Db.BoardAddress };
    readonly Label error = Ui.Label(size: 13, color: Ui.Red);

    public LoginPage()
    {
        BackgroundColor = Ui.Background;
        error.IsVisible = false;
        passwordEntry.Completed += (sender, e) => SignIn();

        var title = new VerticalStackLayout
        {
            Spacing = 2,
            Margin = new Thickness(0, 0, 0, 12),
            Children =
            {
                Ui.Label("RackWatch", 28, bold: true),
            },
        };

        var form = new VerticalStackLayout
        {
            Spacing = 12,
            Children =
            {
                title,
                nameEntry,
                passwordEntry,
                boardEntry,
                error,
                Ui.Button("Sign in", SignIn),
                Ui.Button("Create account", Register, primary: false),
            },
        };

        var card = Ui.Card(form, padding: 32);
        card.WidthRequest = 380;
        card.HorizontalOptions = LayoutOptions.Center;
        card.VerticalOptions = LayoutOptions.Center;
        Content = card;
    }

    string UserName => (nameEntry.Text ?? "").Trim();
    string Password => passwordEntry.Text ?? "";

    string BoardAddress
    {
        get
        {
            string address = (boardEntry.Text ?? "").Trim();
            address = address.Replace("http://", "");
            return address.TrimEnd('/');
        }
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
            Board.CopyAccountsSoon();  // the phone app can use the new account within a few seconds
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
        Db.BoardAddress = BoardAddress;
        Board.Address = BoardAddress;

        var window = Application.Current!.Windows[0];
        window.Page = new MainPage();
    }
}
