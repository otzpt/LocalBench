import json

NAMES = ["starts", "put new 201, replace 200", "get bytes back", "get missing 404", "delete 204 then 404",
         "key percent-decoded", "empty key 400", "keys sorted", "keys prefix", "1 MiB ok", "over 1 MiB 413",
         "ttl expires", "bad ttl 400", "put without ttl clears it", "unknown path 404", "parallel clients",
         "survives kill -9", "delete survives", "ttl survives"]
HIDDEN = r'''
import http.client, json, subprocess, sys, threading, time
P = 8123
def start():
    p = subprocess.Popen([sys.executable, "kv.py", "--port", str(P), "--data", "/tmp/h.db"], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    for _ in range(50):
        try:
            rq("GET", "/keys"); return p
        except OSError: time.sleep(0.1)
    return p
def rq(m, path, body=None):
    c = http.client.HTTPConnection("127.0.0.1", P, timeout=8)
    try:
        c.request(m, path, body); r = c.getresponse(); return r.status, r.read()
    finally: c.close()
res = {}
def t(name, f):
    try: res[name] = bool(f())
    except Exception: res[name] = False
p = start()
t("starts", lambda: rq("GET", "/keys")[0] == 200 and json.loads(rq("GET", "/keys")[1]) == [])
t("put new 201, replace 200", lambda: (rq("PUT", "/k/a", b"1")[0], rq("PUT", "/k/a", b"2")[0]) == (201, 200))
raw = bytes(range(256))
t("get bytes back", lambda: rq("PUT", "/k/raw", raw)[0] == 201 and rq("GET", "/k/raw") == (200, raw))
t("get missing 404", lambda: rq("GET", "/k/nope")[0] == 404)
t("delete 204 then 404", lambda: rq("PUT", "/k/d", b"x")[0] == 201 and rq("DELETE", "/k/d")[0] == 204 and rq("DELETE", "/k/d")[0] == 404 and rq("GET", "/k/d")[0] == 404)
t("key percent-decoded", lambda: rq("PUT", "/k/a%2Fb%20%C3%A7", b"s")[0] == 201 and "a/b ç" in json.loads(rq("GET", "/keys")[1]))
t("empty key 400", lambda: rq("PUT", "/k/", b"x")[0] == 400 and rq("GET", "/k/")[0] == 400)
t("keys sorted", lambda: json.loads(rq("GET", "/keys")[1]) == ["a", "a/b ç", "raw"])
t("keys prefix", lambda: json.loads(rq("GET", "/keys?prefix=a%2F")[1]) == ["a/b ç"])
big = b"z" * 1048576
t("1 MiB ok", lambda: rq("PUT", "/k/big", big)[0] == 201 and rq("GET", "/k/big") == (200, big))
def over():
    c = http.client.HTTPConnection("127.0.0.1", P, timeout=8)
    c.putrequest("PUT", "/k/big2"); c.putheader("Content-Length", str(1048577)); c.endheaders()
    try: c.send(big + b"z")
    except OSError: pass
    return c.getresponse().status == 413 and rq("GET", "/k/big2")[0] == 404
t("over 1 MiB 413", over)
def ttl():
    a = rq("PUT", "/k/t?ttl=0.6", b"x")[0] == 201 and rq("GET", "/k/t")[0] == 200
    time.sleep(0.9)
    return a and rq("GET", "/k/t")[0] == 404 and "t" not in json.loads(rq("GET", "/keys")[1]) and rq("DELETE", "/k/t")[0] == 404 and rq("PUT", "/k/t", b"y")[0] == 201
t("ttl expires", ttl)
t("bad ttl 400", lambda: all(rq("PUT", "/k/bt?ttl=" + v, b"x")[0] == 400 for v in ("0", "-1", "abc", "nan")))
def clear():
    rq("PUT", "/k/c?ttl=0.5", b"x"); rq("PUT", "/k/c", b"x"); time.sleep(0.8)
    return rq("GET", "/k/c")[0] == 200
t("put without ttl clears it", clear)
t("unknown path 404", lambda: rq("GET", "/xpto")[0] == 404 and rq("GET", "/")[0] == 404)
def par():
    ok = []
    def w(i): ok.append(all(rq("PUT", f"/k/p{i}-{j}", str(j).encode())[0] == 201 for j in range(15)))
    ts = [threading.Thread(target=w, args=(i,)) for i in range(8)]
    [x.start() for x in ts]; [x.join() for x in ts]
    return len(ok) == 8 and all(ok) and len(json.loads(rq("GET", "/keys?prefix=p")[1])) == 120
t("parallel clients", par)
def restart():
    global p
    rq("PUT", "/k/keep", raw); rq("PUT", "/k/gone", b"x"); rq("DELETE", "/k/gone"); rq("PUT", "/k/short?ttl=1", b"x"); rq("PUT", "/k/long?ttl=500", b"x")
    p.kill(); p.wait(); p = start()
    return rq("GET", "/k/keep") == (200, raw) and rq("GET", "/k/a") == (200, b"2")
t("survives kill -9", restart)
t("delete survives", lambda: res["survives kill -9"] and rq("GET", "/k/gone")[0] == 404)
def ttl2():
    time.sleep(1.2)
    return res["survives kill -9"] and rq("GET", "/k/short")[0] == 404 and rq("GET", "/k/long")[0] == 200
t("ttl survives", ttl2)
p.kill()
print("RES" + json.dumps(res))
'''


def check(work, sh, orig, final):
    (work / "_h.py").write_text(HIDDEN)
    out = sh("python3 _h.py", 180)[1]
    res = json.JSONDecoder().raw_decode(out.split("RES", 1)[1])[0] if "RES" in out else {}
    return [(n, res.get(n, False)) for n in NAMES]
