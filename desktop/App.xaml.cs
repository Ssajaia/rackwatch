namespace RackWatch;

internal static class App
{
    [STAThread]
    private static void Main()
    {
        ApplicationConfiguration.Initialize();
        Application.Run(new LoginPage());
    }
}
