# Kaheet Wire Protocol — v1

> **Status:** DRAFT. To be agreed by all 5 members by Tue Dec 8 (task S0-05). After that, change it by PR to this file **before** changing code, so the client and server stay in sync.

## 1. Transport & framing

- TCP, default port **5137**.
- Text only, one message per line, ending in `\n` (receivers also accept `\r\n`).
- **Max line length: 1024 bytes** including the newline. Longer lines get `ERR|BAD_MSG` and are discarded.
- Fields are separated by `|`. The first field is the **command**, in UPPERCASE.
- There is no escaping: `|`, `\r` and `\n` are **forbidden inside fields**. List fields use `,` between items and `:` inside an item, so **player names may not contain `|`, `,` or `:`** either.
- Question indexes `q` are **0-based**; answer choices are **1–4**; `0` means "no answer".
- `-` is a placeholder for "none".

> **Why framing matters:** TCP is a byte stream, not a message stream. One `recv()` can return half a line, or three lines at once. Every receiver must append bytes to a buffer and pull out complete `\n`-terminated lines (`LineReader` in `common/protocol.c`). Your stop-and-wait and TCP labs avoided this by sending one small message at a time; a real-time game can't.

## 2. Client → Server

| Command | Fields | Sent by | When | Success reply |
|---|---|---|---|---|
| `HOST` | `bank` | host | not in a room | `ROOM` |
| `JOIN` | `pin`, `name` | player | not in a room | `WELCOME` + `LOBBY` to all |
| `START` | — | host | lobby, ≥ 1 player | `QUESTION` to all |
| `ANSWER` | `q`, `choice` | player | during a question | `LOCKED` (+ `ANSWERS` to host) |
| `NEXT` | — | host | after a reveal | next `QUESTION`, or `GAMEOVER` |
| `PING` | — | anyone | anytime | `PONG` |
| `BYE` | — | anyone | anytime | connection closed |

- `bank` is a file name inside the server's banks folder, e.g. `networking.csv`. It must not contain `/`, `\` or `..`.
- `pin` is 6 digits. `name` is 1–16 characters from `[A-Za-z0-9 _-]` after trimming spaces, and must be unique within the room (case-insensitive).

## 3. Server → Client

| Command | Fields | To | Meaning |
|---|---|---|---|
| `ROOM` | `pin`, `bank_title`, `q_total` | host | Room created |
| `WELCOME` | `player_id`, `name`, `pin` | joining player | Join accepted |
| `LOBBY` | `n`, `names` | everyone in room | Current player list, e.g. `LOBBY|3|Ana,Ben,Cy` (sent on every join or leave) |
| `QUESTION` | `q`, `q_total`, `time_ms`, `text`, `c1`, `c2`, `c3`, `c4` | everyone | New question; `time_ms` = the full time limit, counted from when the line arrives |
| `LOCKED` | `q`, `choice` | answering player | Your answer was accepted |
| `ANSWERS` | `q`, `answered`, `total` | host | Live "N of M answered" counter |
| `REVEAL` | `q`, `correct`, `counts` | everyone | Time's up; `counts` = `n1,n2,n3,n4` (answer distribution) |
| `RESULT` | `q`, `your_choice`, `is_correct`, `points`, `total`, `streak` | each player | Your outcome for this question (`your_choice` 0 = no answer) |
| `RANK` | `rank`, `n`, `ahead_name`, `ahead_gap`, `behind_name`, `behind_gap` | each player | Your place and the nearest players above and below (`-`/`0` when none) |
| `LEADERBOARD` | `k`, `entries` | everyone | Top 5, e.g. `LEADERBOARD|3|Ana:2850,Ben:1900,Cy:950` |
| `GAMEOVER` | `k`, `entries` | everyone | Final top 3 (podium); followed by a final `RANK` to each player |
| `ROOM_CLOSED` | `reason` | players | Host left or the server is shutting down |
| `PONG` | — | sender | Reply to `PING` |
| `ERR` | `code`, `message` | sender | Request rejected; the connection stays open |

**Reveal bundle:** at the end of every question the server sends, in this order, `REVEAL` → `RESULT` (per player) → `RANK` (per player) → `LEADERBOARD`. The client shows the result first and switches to the leaderboard after about 3 s. The host's `NEXT` starts the next question.

## 4. Error codes

| Code | Cause |
|---|---|
| `BAD_MSG` | Unknown command, wrong field count, line too long, non-numeric number |
| `BAD_BANK` | Bank file missing, invalid, or name contains a path |
| `BAD_PIN` | No room with that PIN |
| `BAD_NAME` | Name empty, too long, or has forbidden characters |
| `NAME_TAKEN` | Name already used in this room |
| `ROOM_FULL` | Room already has 30 players |
| `GAME_STARTED` | Joining after `START` (no late joins in v1) |
| `NOT_HOST` | A player sent a host-only command |
| `BAD_STATE` | Command not valid now (e.g. `START` twice, `NEXT` during a question) |
| `LATE` | Answer arrived after `time_ms` + 250 ms grace |
| `DUPLICATE` | Already answered this question |
| `WRONG_Q` | `q` isn't the current question |
| `SERVER_FULL` | Server connection limit reached (sent, then the connection closes) |

## 5. Example session

```
host  → HOST|networking.csv
host  ← ROOM|482913|CMSC 137 Networking Trivia|12
ana   → JOIN|482913|Ana
ana   ← WELCOME|1|Ana|482913
all   ← LOBBY|1|Ana
ben   → JOIN|482913|ana
ben   ← ERR|NAME_TAKEN|Name already taken in this room
ben   → JOIN|482913|Ben
all   ← LOBBY|2|Ana,Ben
host  → START
all   ← QUESTION|0|12|20000|Which layer of the OSI model does TCP operate at?|Network|Transport|Session|Data Link
ana   → ANSWER|0|2
ana   ← LOCKED|0|2
host  ← ANSWERS|0|1|2
ben   → ANSWER|0|1
ben   ← LOCKED|0|1
host  ← ANSWERS|0|2|2                         (everyone answered → reveal early)
all   ← REVEAL|0|2|1,1,0,0
ana   ← RESULT|0|2|1|950|950|1
ben   ← RESULT|0|1|0|0|0|0
ana   ← RANK|1|2|-|0|Ben|950
ben   ← RANK|2|2|Ana|950|-|0
all   ← LEADERBOARD|2|Ana:950,Ben:0
host  → NEXT
all   ← QUESTION|1|12|15000|...
 ...
host  → NEXT                                   (after the last question)
all   ← GAMEOVER|2|Ana:9400,Ben:7150
```

## 6. Testing by hand

```
# terminal 1
./build/kaheet-server --port 5137
# terminal 2 (Linux/WSL: nc · Windows: ncat from nmap)
nc 127.0.0.1 5137
PING
HOST|networking.csv
```
