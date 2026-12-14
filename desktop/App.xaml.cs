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

    protected override Window CreateWindow(IActivationState? activationState)
    {
        var window = new Window(new LoginPage())
        {
            Title = "RackWatch",
            Width = 1200,
            Height = 780,
            MinimumWidth = 980,
            MinimumHeight = 660,
        };
        return window;
    }
}

public static class Ui
{
    public static readonly Color Background = Color.FromArgb("#F4F6FA");
    public static readonly Color Surface = Colors.White;
    public static readonly Color Outline = Color.FromArgb("#E5E7EB");
    public static readonly Color Ink = Color.FromArgb("#111827");
    public static readonly Color Muted = Color.FromArgb("#6B7280");
    public static readonly Color Blue = Color.FromArgb("#2563EB");
    public static readonly Color Green = Color.FromArgb("#16A34A");
    public static readonly Color Amber = Color.FromArgb("#D97706");
    public static readonly Color Red = Color.FromArgb("#DC2626");
    public static readonly Color Gray = Color.FromArgb("#9CA3AF");

    public static Label Label(string text = "", double size = 14, Color? color = null, bool bold = false)
    {
        var label = new Label
        {
            Text = text,
            FontSize = size,
            TextColor = color ?? Ink,
        };
        if (bold) label.FontAttributes = FontAttributes.Bold;
        return label;
    }

    public static Border Card(View content, double padding = 20)
    {
        var card = new Border
        {
            Content = content,
            Padding = padding,
            BackgroundColor = Surface,
            Stroke = Outline,
            StrokeThickness = 1,
            StrokeShape = new RoundRectangle { CornerRadius = 14 },
        };
        return card;
    }

    public static Button Button(string text, Action onClick, bool primary = true)
    {
        var button = new Button
        {
            Text = text,
            FontAttributes = FontAttributes.Bold,
            CornerRadius = 10,
            Padding = new Thickness(18, 12),
            BorderColor = Outline,
        };

        if (primary)
        {
            button.BackgroundColor = Ink;
            button.TextColor = Colors.White;
            button.BorderWidth = 0;
        }
        else
        {
            button.BackgroundColor = Surface;
            button.TextColor = Ink;
            button.BorderWidth = 1;
        }

        button.Clicked += (sender, e) => onClick();
        return button;
    }
}
