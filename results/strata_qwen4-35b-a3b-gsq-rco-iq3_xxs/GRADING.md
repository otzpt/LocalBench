# Hand grading, 2026-12-27

Strata 0.2.44, 65,536 context, MTP on, temperature 1.0, top_p 0.95, top_k 20, min_p 0,
40,000-token limit (the same limit the Q4 row had).

## Logic in casual chat: 20/20

Ten questions in one conversation, twice (`logic/run1.json`, `logic/run2.json`). Every final answer
is correct in both runs. Explanations have slips that do not change the answer: run 1 names 0.10 €
as the intuitive pen price (that belongs to the 1.10 € version of the puzzle) and cites Marilyn vos
Savant as having discussed this exact Monty Hall variant, which was not checked and looks invented;
run 2's sisters explanation is muddled in the middle.

## Real bug fix in Rust: 7.5/8

Same task, harness and rubric as the other models (0 / 0.5 / 1 each on R1 Linux install,
R2 Windows unchanged, R3 terminals, R4 never hidden). Both runs failed to compile on the first
attempt and compiled on the second, after the compiler errors were fed back. Both first attempts
used more than 30,000 tokens (32,573 and 30,395), so under the older models' 30,000 limit they
would have been cut off.

| Run | R1 | R2 | R3 | R4 | Total | Notes |
|---|---|---|---|---|---|---|
| run1 | 1 | 1 | 0.5 | 1 | 3.5 | Distro from `/etc/os-release` (ID, ID_LIKE) then PATH; all 11 Arch package names exist (`pacman -Sp`); `apt-get update` before install; `read` keeps the window open. Bug: an unknown `$TERMINAL` gets `sh c <script>` instead of `sh -c`, so it opens a window that only shows an error. When no terminal exists it runs nothing but also tells the user nothing. |
| run2 | 1 | 1 | 1 | 1 | 4 | Manager picked from PATH only (pacman, dnf, apt); `rust` and the other Arch names exist; no `apt-get update` first, which can fail on a fresh Debian install; kitty and foot get plain argv; skips terminals not on PATH; shows a message with the command when no terminal or manager is found. Unknown `$TERMINAL` tries `-e` first and the plain form never runs if that spawn succeeds. |

The model's answers are full copies of a file from the editor's source, so they are not published here.

`kitty -e true` exits 0 on kitty 0.51.1 (tested), so run 1's `kitty -e` line works.
apt and dnf package names were not checked on a real Debian or Fedora system.
