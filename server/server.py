"""RackWatch server: the board sends its status here every 2 s, and the phone app reads it from anywhere.

Board:  POST /board               body = the board's status JSON + "users", header "Authorization: Bearer BOARD_KEY"
                                  answer {"commands": [...]}: the app buttons pressed since the last status
App:    GET  /status              the board's last status + "online" and "age"   (user name and password)
        POST /reset, /test_vent   a command for the board                         (user name and password)

Accounts are made only in the desktop app. It copies them to the board, and the board sends them here with
every status, so the server never has to store anything: after a restart it has them again within 2 s.
For now the passwords are plain text.
"""
import base64
import hmac
import json
import os
import threading
import time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

PORT = int(os.environ.get("PORT", 8000))             # Render sets PORT itself
BOARD_KEY = os.environ.get("BOARD_KEY", "board-key")  # the same as BOARD_KEY on the ESP32
OFFLINE_AFTER = 10                                    # seconds without a status from the board
COMMANDS = ("reset", "test_vent")

lock = threading.Lock()
status, last_seen, queue = None, 0.0, []  # last board status, when it came, commands waiting for the board
accounts = {}                             # user name -> password, from the board


def log(*text):
    print(time.strftime("%H:%M:%S"), *text, flush=True)


def board_online():
    return time.time() - last_seen < OFFLINE_AFTER


def same(a, b):
    """Compares secrets in constant time."""
    return hmac.compare_digest(a.encode(), b.encode())


class Api(BaseHTTPRequestHandler):
    protocol_version = "HTTP/1.1"  # keeps the connection open between requests

    def do_GET(self):
        if self.path == "/":
            self.send(200, "RackWatch server is running")
        elif self.path == "/status":
            if self.user_ok():
                with lock:
                    age = round(time.time() - last_seen, 1) if status else None
                    data = dict(status or {"alerts": []}, online=board_online(), age=age)
                self.send(200, data)
        else:
            self.send(404, "not found")

    def do_POST(self):
        length = int(self.headers.get("Content-Length") or 0)
        if length > 8192:
            self.close_connection = True
            self.send(413, "too big")
            return
        body = self.rfile.read(length)
        if self.path == "/board":
            self.from_board(body)
        elif self.path.lstrip("/") in COMMANDS:
            if self.user_ok():
                self.queue_command(self.path[1:])
        else:
            self.send(404, "not found")

    def from_board(self, body):
        global status, last_seen, accounts
        if not same(self.headers.get("Authorization", ""), "Bearer " + BOARD_KEY):
            self.send(401, "wrong board key")
            return
        try:
            data = json.loads(body)
        except ValueError:
            data = None
        if not isinstance(data, dict):
            self.send(400, "the status must be a JSON object")
            return
        users = data.pop("users", None)  # kept here only, never sent on to the phones
        users = {str(u["name"]): str(u.get("password") or "")
                 for u in (users if isinstance(users, list) else []) if isinstance(u, dict) and "name" in u}
        with lock:
            if not board_online():
                log("Board connected,", len(users), "accounts")
            status, last_seen, accounts = data, time.time(), users
            commands = [name for name, at in queue if time.time() - at < OFFLINE_AFTER]  # old ones are dropped
            queue.clear()
        for name in commands:
            log("Sent to the board:", name)
        self.send(200, {"commands": commands})

    def queue_command(self, name):
        with lock:
            online = board_online()
            if online:
                queue.append((name, time.time()))
        if online:
            log("Command from the app:", name)
            self.send(200, "ok")
        else:
            self.send(503, "board offline")  # not kept: an old command must not run later

    def user_ok(self):
        """Checks the app's user name and password (HTTP Basic) against the accounts from the desktop app."""
        with lock:
            known = dict(accounts)
        try:
            kind, value = self.headers.get("Authorization", "").split(" ", 1)
            name, password = base64.b64decode(value).decode().split(":", 1)
            if kind == "Basic" and password and name in known and same(password, known[name]):
                return True
        except ValueError:
            pass
        if known:
            self.send(401, "wrong user name or password", {"WWW-Authenticate": 'Basic realm="RackWatch"'})
        else:
            self.send(503, "no accounts yet: the board must be online, and accounts are made in the desktop app")
        return False

    def send(self, code, body, headers=None):
        is_json = isinstance(body, dict)
        data = (json.dumps(body) if is_json else body).encode()
        self.send_response(code)
        self.send_header("Content-Type", "application/json" if is_json else "text/plain")
        self.send_header("Content-Length", str(len(data)))
        for key, value in (headers or {}).items():
            self.send_header(key, value)
        self.end_headers()
        self.wfile.write(data)

    def log_message(self, *args):  # no log line for every request: the board sends one every 2 s
        pass


if __name__ == "__main__":
    if "BOARD_KEY" not in os.environ:
        log("Test setting: board key 'board-key'. Set your own BOARD_KEY on Render.")
    log(f"RackWatch server on port {PORT}")
    ThreadingHTTPServer(("0.0.0.0", PORT), Api).serve_forever()
