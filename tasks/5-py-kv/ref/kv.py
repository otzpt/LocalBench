import argparse
import json
import math
import sqlite3
import threading
import time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from urllib.parse import parse_qs, unquote, urlsplit

MAX = 1048576
lock = threading.Lock()
db = None


class Handler(BaseHTTPRequestHandler):
    protocol_version = "HTTP/1.1"

    def log_message(self, *a):
        pass

    def reply(self, code, body=b""):
        self.send_response(code)
        if code != 204:
            self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        if code != 204:
            self.wfile.write(body)

    def route(self):
        u = urlsplit(self.path)
        return u.path, parse_qs(u.query, keep_blank_values=True)

    def key(self, path):
        if not path.startswith("/k/"):
            self.reply(404)
        elif path == "/k/":
            self.reply(400)
        else:
            return unquote(path[3:])

    def live(self, key):
        return db.execute("SELECT v FROM kv WHERE k=? AND (e IS NULL OR e>?)", (key, time.time())).fetchone()

    def do_GET(self):
        path, q = self.route()
        if path == "/keys":
            with lock:
                rows = db.execute("SELECT k FROM kv WHERE e IS NULL OR e>?", (time.time(),)).fetchall()
            p = q.get("prefix", [""])[0]
            return self.reply(200, json.dumps(sorted(k for k, in rows if k.startswith(p))).encode())
        if (key := self.key(path)) is not None:
            with lock:
                row = self.live(key)
            self.reply(200, row[0]) if row else self.reply(404)

    def do_PUT(self):
        n = int(self.headers.get("Content-Length") or 0)
        if n > MAX:
            self.close_connection = True
            return self.reply(413)
        body = self.rfile.read(n)
        path, q = self.route()
        if (key := self.key(path)) is None:
            return
        expires = None
        if "ttl" in q:
            try:
                ttl = float(q["ttl"][0])
            except ValueError:
                ttl = 0
            if not (ttl > 0 and math.isfinite(ttl)):
                return self.reply(400)
            expires = time.time() + ttl
        with lock:
            old = self.live(key)
            db.execute("REPLACE INTO kv VALUES (?,?,?)", (key, body, expires))
            db.commit()
        self.reply(200 if old else 201)

    def do_DELETE(self):
        if (key := self.key(self.route()[0])) is not None:
            with lock:
                old = self.live(key)
                db.execute("DELETE FROM kv WHERE k=?", (key,))
                db.commit()
            self.reply(204 if old else 404)


if __name__ == "__main__":
    p = argparse.ArgumentParser()
    p.add_argument("--port", type=int, required=True)
    p.add_argument("--data", required=True)
    a = p.parse_args()
    db = sqlite3.connect(a.data, check_same_thread=False)
    db.execute("CREATE TABLE IF NOT EXISTS kv (k TEXT PRIMARY KEY, v BLOB, e REAL)")
    db.commit()
    ThreadingHTTPServer(("127.0.0.1", a.port), Handler).serve_forever()
