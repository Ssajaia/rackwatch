using Microsoft.Data.Sqlite;

namespace RackWatch;

// Everything the app saves on the laptop, in Documents\RackWatch:
//   users.json  the accounts (made only here; Board.cs copies them to the board for the phone app)
//   board.txt   the board's address from the last sign-in
//   history.db  every reading and alert
public static class Db
{
    static readonly string Documents = Environment.GetFolderPath(Environment.SpecialFolder.MyDocuments);
    static readonly string Folder = Path.Combine(Documents, "RackWatch");
    static readonly string UsersFile = Path.Combine(Folder, "users.json");
    static readonly string BoardFile = Path.Combine(Folder, "board.txt");
    static readonly string Connection = "Data Source=" + Path.Combine(Folder, "history.db");

    static Db()
    {
        Directory.CreateDirectory(Folder);
        Execute("CREATE TABLE IF NOT EXISTS readings " +
                "(time TEXT, temp REAL, hum REAL, flame INTEGER, leak INTEGER, vent INTEGER, power INTEGER, state TEXT)");
        Execute("CREATE TABLE IF NOT EXISTS alerts (time TEXT, type TEXT, level TEXT)");

        Execute("CREATE INDEX IF NOT EXISTS readings_time ON readings (time)");
    }

    public static string BoardAddress
    {
        get
        {
            if (!File.Exists(BoardFile)) return "";
            return File.ReadAllText(BoardFile).Trim();
        }
        set
        {
            File.WriteAllText(BoardFile, value);
        }
    }

    public static List<User> Users
    {
        get
        {
            var users = new List<User>();
            if (!File.Exists(UsersFile)) return users;

            string json = File.ReadAllText(UsersFile);
            foreach (User user in Json.Parse<List<User>>(json))
            {
                if (user.Password != null) users.Add(user);
            }
            return users;
        }
    }

    public static bool Login(string name, string password)
    {
        return Users.Any(user => user.Name == name && user.Password == password);
    }

    public static bool Register(string name, string password)
    {
        List<User> users = Users;
        if (users.Any(user => user.Name == name)) return false;

        users.Add(new User(name, password));
        File.WriteAllText(UsersFile, Json.Write(users));
        return true;
    }

    public static void Save(Status s)
    {
        Execute("INSERT INTO readings VALUES ($time, $temp, $hum, $flame, $leak, $vent, $power, $state)",
            ("$time", TimeText(DateTime.Now)),
            ("$temp", s.Temp),
            ("$hum", s.Hum),
            ("$flame", s.Flame),
            ("$leak", s.Leak),
            ("$vent", s.Vent),
            ("$power", s.Power),
            ("$state", s.State));
    }

    public static void Save(Alert alert)
    {
        Execute("INSERT INTO alerts VALUES ($time, $type, $level)",
            ("$time", TimeText(alert.Time)),
            ("$type", alert.Type),
            ("$level", alert.Level));
    }

    public static List<double> RecentTemps(TimeSpan period)
    {
        string since = TimeText(DateTime.Now - period);
        return Query<double>("SELECT temp FROM readings WHERE temp IS NOT NULL AND time >= $since ORDER BY rowid",
            row => row.GetDouble(0), ("$since", since));
    }

    public static List<Alert> RecentAlerts(int count)
    {
        List<Alert> alerts = Query<Alert>("SELECT time, type, level FROM alerts ORDER BY rowid DESC LIMIT $count",
            ReadAlert, ("$count", count));
        alerts.Reverse();
        return alerts;
    }

    static Alert ReadAlert(SqliteDataReader row)
    {
        string time = row.GetString(0);
        string type = row.GetString(1);
        string level = row.GetString(2);
        return new Alert(type, level) { Time = DateTime.Parse(time) };
    }

    static string TimeText(DateTime time)
    {
        return time.ToString("s");
    }

    static void Execute(string sql, params (string Name, object? Value)[] parameters)
    {
        using SqliteConnection db = Open();
        using SqliteCommand command = Prepare(db, sql, parameters);
        command.ExecuteNonQuery();
    }

    static List<T> Query<T>(string sql, Func<SqliteDataReader, T> read, params (string Name, object? Value)[] parameters)
    {
        using SqliteConnection db = Open();
        using SqliteCommand command = Prepare(db, sql, parameters);
        using SqliteDataReader reader = command.ExecuteReader();

        var rows = new List<T>();
        while (reader.Read())
        {
            rows.Add(read(reader));
        }
        return rows;
    }

    static SqliteConnection Open()
    {
        var db = new SqliteConnection(Connection);
        db.Open();
        return db;
    }


    static SqliteCommand Prepare(SqliteConnection db, string sql, (string Name, object? Value)[] parameters)
    {
        SqliteCommand command = db.CreateCommand();
        command.CommandText = sql;
        foreach (var (name, value) in parameters)
        {
            command.Parameters.AddWithValue(name, value ?? DBNull.Value);
        }
        return command;
    }
}
