# logq

Filters log lines from stdin.

    logq [--level LEVEL] < app.log

Each line is `TIMESTAMP LEVEL MESSAGE`, for example:

    2026-12-01T10:00:00 ERROR disk full

- Lines that do not have the three parts are skipped.
- `--level` keeps only that level. The comparison ignores case.
- A bad option, or an option without its value, prints a message to stderr and exits with code 2.

## Planned

- `--since TIMESTAMP` keeps lines at that time or later. The value may be shorter than a full
  timestamp: `--since 2026-12-01` means from the start of that day, `--since 2026-12-01T10:30`
  from the start of that minute. A value that is not `YYYY-MM-DD`, `YYYY-MM-DDTHH:MM` or
  `YYYY-MM-DDTHH:MM:SS` made of digits is a bad option value (exit code 2).
- `--json` prints one JSON object per line instead of the text line, with the keys `time`,
  `level`, `message` in this order and no spaces: `{"time":"...","level":"...","message":"..."}`.
  The output must be valid JSON for any message.
- Options can be combined, in any order.
