"""RackWatch virtual ESP32: the same web server, JSON and safety rules as the real board.
Like the board, it also sends its status to the RackWatch server for the phone app."""
import base64
import json
import socket
import threading
import time
import tkinter as tk
import urllib.error
import urllib.request
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from tkinter import ttk

PORT = 8080            # the real board uses port 80
PASSWORD = "rackpass"  # the same password as BOARD_PASSWORD on the ESP32
SERVER_URL = "http://localhost:8000"  # the RackWatch server, e.g. "https://your-app.onrender.com"; "" = off
BOARD_KEY = "board-key"               # the same as BOARD_KEY on the server
AUTH = "Basic " + base64.b64encode(f"rackwatch:{PASSWORD}".encode()).decode()
LEVELS = ("none", "warning", "critical")


class Board:
    """Safety rules from the project document (section 5), without any UI."""

    def __init__(self):
        self.cut = False          # power relay off; stays off until reset
        self.vent = False
        self.vent_test = 0.0      # time when the 3 s ventilation test ends
        self.reason = ""
        self.flame = self.leak = False
        self.levels = {}          # last alert level per type
        self.pending = []

    def hold(self):
        self.cut, self.reason = True, "EMERGENCY STOP"
        self.pending.append({"type": "emergency_stop", "level": "critical"})

    def reset(self):
        if not (self.flame or self.leak):
            self.cut = False

    def update(self, temp, hum, flame, leak, fault):
        """One 2 s cycle. Returns the status and the alerts that became active or more severe."""
        self.flame, self.leak = flame, leak
        if flame or leak:
            self.cut, self.reason = True, "FIRE!" if flame else "LEAK!"
        if fault:
            temp = hum = None
        elif temp > 27:
            self.vent = True
        elif temp < 26:
            self.vent = False

        hot = temp is not None and temp > 27
        overheat = temp is not None and temp > 30
        bad_hum = hum is not None and not 30 <= hum <= 60
        danger = self.cut or overheat
        warning = not danger and (hot or bad_hum or fault)

        levels = {"fire": 2 if flame else 0, "leak": 2 if leak else 0,
                  "heat": 2 if overheat else 1 if hot else 0,
                  "humidity": 1 if bad_hum else 0, "sensor_fault": 1 if fault else 0}
        alerts = self.pending + [{"type": k, "level": LEVELS[v]}
                                 for k, v in levels.items() if v > self.levels.get(k, 0)]
        self.levels, self.pending = levels, []

        status = {"temp": temp, "hum": hum, "flame": flame, "leak": leak,
                  "vent": self.vent or time.time() < self.vent_test, "power": not self.cut,
                  "state": "critical" if danger else "warning" if warning else "normal"}
        return status, alerts


class Api(BaseHTTPRequestHandler):
    """GET /status, POST /reset, POST /test_vent and POST /users, like the ESP32's web server."""
    sim = None

    def do_GET(self):
        if self.path == "/status":
            self.answer(lambda: json.dumps(self.sim.snapshot), "application/json")
        else:
            self.send_error(404)

    def do_POST(self):
        body = self.rfile.read(int(self.headers.get("Content-Length") or 0))
        if self.path in ("/reset", "/test_vent"):
            self.answer(lambda: self.sim.command(self.path[1:]))
        elif self.path == "/users":
            self.answer(lambda: self.sim.add_accounts(body))
        else:
            self.send_error(404)

    def answer(self, body, kind="text/plain"):
        if self.sim.offline:
            self.send_error(503)
            return
        if self.headers.get("Authorization") != AUTH:  # wrong or missing board password
            self.send_response(401)
            self.send_header("WWW-Authenticate", 'Basic realm="RackWatch"')
            self.send_header("Content-Length", "0")
            self.end_headers()
            return
        data = body().encode()
        self.send_response(200)
        self.send_header("Content-Type", kind)
        self.send_header("Content-Length", str(len(data)))
        self.end_headers()
        self.wfile.write(data)
        self.sim.last_request = time.strftime("%H:%M:%S")

    def log_message(self, *args):  # no console line for every request
        pass


def cloud(sim):
    """Like the board's cloud module: every 2 s sends the status to the server and runs the commands it returns."""
    while True:
        time.sleep(2)
        if sim.offline:
            sim.server_state = "paused"
            continue
        upload = {**sim.snapshot, "users": list(sim.accounts.values())}
        request = urllib.request.Request(SERVER_URL.rstrip("/") + "/board", json.dumps(upload).encode(),
                                         {"Authorization": "Bearer " + BOARD_KEY, "Content-Type": "application/json"})
        try:
            with urllib.request.urlopen(request, timeout=8) as answer:
                for name in json.load(answer).get("commands", []):
                    sim.command(name)
            sim.server_state = "connected"
        except urllib.error.HTTPError as e:
            sim.server_state = "wrong BOARD_KEY" if e.code == 401 else f"error {e.code}"
        except Exception:  # never let a network problem stop the uploads
            sim.server_state = "can't reach " + SERVER_URL


def local_ip():
    """The laptop's address on the Wi-Fi, for a desktop app on another laptop."""
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as s:
        try:
            s.connect(("10.255.255.255", 1))  # sends nothing, only picks the network card
            return s.getsockname()[0]
        except OSError:
            return "127.0.0.1"


class Simulator:
    def __init__(self, root):
        self.root, self.board = root, Board()
        self.pressed, self.job = 0.0, ""
        self.temp, self.hum = tk.DoubleVar(value=24.0), tk.IntVar(value=45)
        self.flame, self.leak, self.fault, self.paused = (tk.BooleanVar() for _ in range(4))

        root.title("RackWatch board simulator")
        root.resizable(False, False)
        inputs = ttk.Frame(root, padding=16)
        inputs.grid(row=0, column=0, sticky="n")
        for row, (text, var, low, high, step) in enumerate(
                (("Temperature, °C", self.temp, 15, 40, 0.5), ("Humidity, %", self.hum, 10, 90, 1))):
            ttk.Label(inputs, text=text).grid(row=row, column=0, sticky="sw", pady=(0, 6))
            tk.Scale(inputs, variable=var, from_=low, to=high, resolution=step,
                     orient="horizontal", length=220).grid(row=row, column=1)
        for i, (text, var) in enumerate((("Flame", self.flame), ("Water leak", self.leak),
                                         ("DHT error", self.fault), ("Pause (board offline)", self.paused))):
            ttk.Checkbutton(inputs, text=text, variable=var).grid(row=2 + i // 2, column=i % 2, sticky="w", pady=4)
        button = ttk.Button(inputs, text="Emergency button  (hold 2 s = stop, click = restore)")
        button.grid(row=4, column=0, columnspan=2, sticky="ew", pady=(12, 0))
        button.bind("<ButtonPress-1>", self.press)
        button.bind("<ButtonRelease-1>", self.release)

        board = ttk.Frame(root, padding=16)
        board.grid(row=0, column=1, sticky="n")
        self.screen = tk.Label(board, width=18, height=4, bg="black", fg="white", font=("Consolas", 12),
                               justify="left", anchor="w", padx=8)
        self.screen.pack()
        self.leds = tk.Canvas(board, width=96, height=30, highlightthickness=0)
        self.leds.pack(pady=8)
        self.led_ids = [self.leds.create_oval(9 + i * 30, 6, 27 + i * 30, 24, outline="") for i in range(3)]
        self.relays = ttk.Label(board)
        self.relays.pack()
        self.info = ttk.Label(root, padding=(16, 0, 16, 12), foreground="gray")
        self.info.grid(row=1, column=0, columnspan=2, sticky="w")

        # Read by the web server thread: replaced as a whole every 2 s
        self.snapshot, self.alerts, self.last_id = {}, [], 0
        self.offline, self.last_request, self.address = False, "none yet", local_ip()
        self.server_state = "off" if not SERVER_URL else "connecting..."
        self.accounts = {}  # from the desktop app; sent to the server for the phone app
        self.tick()

    def command(self, name):
        """Called when an app presses a button (from the web server or the RackWatch server)."""
        if name == "reset":
            self.board.reset()
        else:
            self.board.vent_test = time.time() + 3
        return "ok"

    def add_accounts(self, body):
        """POST /users from the desktop app: like the board, adds or updates the accounts."""
        new = {u["name"]: {"name": u["name"], "password": u.get("password") or ""} for u in json.loads(body)}
        self.accounts = {**self.accounts, **new}  # replaced as a whole: the server thread reads it
        return "ok"

    def press(self, _):
        self.pressed = time.time()
        self.job = self.root.after(2000, self.board.hold)

    def release(self, _):
        if self.job:
            self.root.after_cancel(self.job)
        if time.time() - self.pressed < 2:
            self.board.reset()

    def tick(self):
        self.root.after(2000, self.tick)
        status, alerts = self.board.update(round(self.temp.get(), 1), self.hum.get(),
                                           self.flame.get(), self.leak.get(), self.fault.get())
        for alert in alerts:  # the last 10 alerts, numbered like on the board
            self.last_id += 1
            self.alerts = (self.alerts + [{"id": self.last_id, **alert}])[-10:]
        self.snapshot = {**status, "alerts": self.alerts}
        self.offline = self.paused.get()
        self.show(status)

    def show(self, s):
        """Mirror of the board's OLED, LEDs and relays."""
        temp = "--.-" if s["temp"] is None else f"{s['temp']:.1f}"
        hum = "--" if s["hum"] is None else s["hum"]
        message = self.board.reason if self.board.cut else "SENSOR ERROR" if s["temp"] is None else s["state"].upper()
        self.screen.config(text=f"RackWatch\n{temp} C   {hum} %\n{message}")
        lit = ("normal", "warning", "critical").index(s["state"])
        for i, (led, color) in enumerate(zip(self.led_ids, ("#22c55e", "#facc15", "#ef4444"))):
            self.leds.itemconfig(led, fill=color if i == lit else "#d1d5db")
        self.relays.config(text=f"Vent relay: {'ON' if s['vent'] else 'OFF'}      "
                                f"Power relay: {'ON' if s['power'] else 'OFF'}")
        self.info.config(text=f"Desktop app: localhost:{PORT} or {self.address}:{PORT}.   Last request: {self.last_request}"
                              f"\nPhone app (RackWatch server): {self.server_state}, {len(self.accounts)} accounts from the desktop app"
                              + ("   (paused)" if self.offline else ""))


if __name__ == "__main__":
    window = tk.Tk()
    Api.sim = Simulator(window)
    threading.Thread(target=ThreadingHTTPServer(("", PORT), Api).serve_forever, daemon=True).start()
    if SERVER_URL:
        threading.Thread(target=cloud, args=(Api.sim,), daemon=True).start()
    window.mainloop()
