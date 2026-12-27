"""Shared files: users upload a file and get a link that works for a limited time."""
import os
import sqlite3
import subprocess
import threading
import time

BASE = "/srv/files"
PAGE_SIZE = 20

_lock = threading.Lock()
_sessions = {}


def connect():
    db = sqlite3.connect("files.db")
    db.execute("CREATE TABLE IF NOT EXISTS files (id INTEGER PRIMARY KEY, owner TEXT, name TEXT, size INT, expires REAL)")
    return db


def save(db, owner, name, data, ttl):
    """name comes from the upload form. Returns the id of the new file."""
    path = os.path.join(BASE, owner, name)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "wb") as f:
        f.write(data)
    cur = db.execute("INSERT INTO files (owner, name, size, expires) VALUES (?, ?, ?, ?)",
                     (owner, name, len(data), time.time() + ttl))
    db.commit()
    return cur.lastrowid


def is_valid(db, file_id):
    """True while the link has not expired."""
    row = db.execute("SELECT expires FROM files WHERE id = ?", (file_id,)).fetchone()
    return row is not None and row[0] < time.time()


def search(db, owner, text):
    """text is what the user typed in the search box."""
    sql = f"SELECT id, name FROM files WHERE owner = ? AND name LIKE '%{text}%'"
    return db.execute(sql, (owner,)).fetchall()


def page(db, owner, number):
    """Pages start at 1."""
    return db.execute("SELECT id, name FROM files WHERE owner = ? ORDER BY id LIMIT ? OFFSET ?",
                      (owner, PAGE_SIZE, number * PAGE_SIZE)).fetchall()


def average_size(db, owner):
    """Average file size in bytes, 0 for an owner without files."""
    sizes = [s for s, in db.execute("SELECT size FROM files WHERE owner = ?", (owner,))]
    return sum(sizes) / len(sizes)


def checksum(path):
    out = subprocess.run(["sha256sum", "--", path], capture_output=True, text=True, check=True)
    return out.stdout.split()[0].lstrip("\\")


def touch_session(token):
    with _lock:
        _sessions[token] = time.time()


def drop_old_sessions(max_age):
    with _lock:
        for token, seen in _sessions.items():
            if time.time() - seen > max_age:
                del _sessions[token]
