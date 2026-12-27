# kv: a small key-value server over HTTP

Run: `python3 kv.py --port PORT --data FILE`. Python standard library only. Listens on 127.0.0.1.

| Request | Answer |
|---|---|
| `PUT /k/KEY` with a body | stores the body, 201 if the key is new, 200 if it replaced a value |
| `GET /k/KEY` | 200 and exactly the same bytes, or 404 |
| `DELETE /k/KEY` | 204, or 404 if it does not exist |
| `GET /keys` | 200, JSON array of the live keys, sorted. `?prefix=P` keeps only keys starting with P |
| anything else | 404 |

- KEY is percent-decoded: `/k/a%2Fb` is the key `a/b`. An empty key is 400.
- Values are bytes, they may not be valid UTF-8. The maximum is 1 MiB (1048576 bytes), bigger is 413.
- `PUT /k/KEY?ttl=SECONDS` makes the key expire after that many seconds (decimals allowed). An expired
  key behaves exactly like one that does not exist. A ttl that is not a number above 0 is 400.
  A PUT without ttl removes an older ttl.
- Data survives a restart, including after `kill -9`: once PUT or DELETE has been answered, it is on disk.
  The ttl also survives.
- Several clients can use it at the same time.
