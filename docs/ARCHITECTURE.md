# Kaheet — Architecture

> **Status:** v1, to be signed off at kickoff (S0-01/S0-04). Change it by PR.
> See also: [SPRINT_PLAN.md](SPRINT_PLAN.md) · [PROTOCOL.md](PROTOCOL.md)

## 1. System overview

Kaheet is a live multiplayer quiz game. **One server** hosts any number of **rooms**. Each room has **one host client** (shown on the projector) and up to **30 player clients**. Everything talks over **TCP** using a line-based text protocol.

```
                    ┌────────────────────────── kaheet-server ───────────────────────────┐
                    │                                                                     │
  Host laptop       │  accept thread ──spawns──► session thread (1 per TCP connection)     │
 ┌──────────────┐   │                                   │                                 │
 │kaheet-client │◄──┼──── TCP :5137 ────────────────────┤      ┌──────────────────────┐   │
 │ (host role,  │   │                                   ├─────►│ Room 482913          │   │
 │  projector)  │   │                                   │      │  state, players[],   │   │
 └──────────────┘   │                                   │      │  bank, mutex         │   │
                    │                                   │      │  game thread (timer) │   │
 Player laptops     │                                   │      └──────────────────────┘   │
 ┌──────────────┐   │                                   │      ┌──────────────────────┐   │
 │kaheet-client │◄──┼──── TCP :5137 ────────────────────┤      │ Room 105377 ...      │   │
 └──────────────┘   │                                   │      └──────────────────────┘   │
 ┌──────────────┐   │                                   │                                 │
 │kaheet-bot ×N │◄──┼──── TCP :5137 (load testing) ─────┘   data/questions/*.csv          │
 └──────────────┘   └─────────────────────────────────────────────────────────────────────┘
```

**Exhibit deployment:** one laptop runs `kaheet-server` and the host client, which is connected to the projector. Visitors play on the other team laptops. All machines join our own hotspot or router, never venue Wi-Fi.

## 2. Key decisions

| # | Decision | Why | Alternatives rejected |
|---|---|---|---|
| D1 | **raylib 5.5** for the client GUI (replaces the TUI) | Instructor feedback asked for a colorful GUI. raylib is plain C99, has one dependency, draws in immediate mode (easy to learn), works on Windows/Linux/macOS, and MSYS2 packages it | ncurses TUI (feedback); SDL2 (more boilerplate); GTK (heavy, retained-mode) |
| D2 | **Line-based text protocol**, `|`-separated fields | Easy to debug with netcat, easy to parse in C, readable in logs and on the poster | Binary length-prefixed (harder to debug); JSON (needs a parser library) |
| D3 | **Thread per connection + one game thread per room** on the server | Matches the proposal; simple blocking I/O; ≤ ~100 connections at the exhibit | `select()`/`poll()` event loop (less code to lock, but harder for 5 people to split up) |
| D4 | **The server owns all timing** and sends *remaining duration* (`time_ms`), not timestamps | Laptop clocks aren't synchronized; durations don't depend on clock skew. The server alone decides whether an answer was late | Clients send timestamps (cheatable, skewed) |
| D5 | **POSIX threads everywhere** (MSYS2 ships winpthreads) + a small `net`/`plat` layer for sockets and time | One threading API; only sockets and the clock differ per OS | Win32 threads (two code paths) |
| D6 | **Host is a client role**, not a server console | The host view is the projector screen everyone watches, so it needs the GUI | Server-side CLI host (no visuals) |
| D7 | **CSV** question banks | Editable in any spreadsheet; the proposal lists CSV/JSON. JSON is a stretch goal | — |
| D8 | **The client network thread only does framing**; all parsing and state changes happen on the main thread | Game state is touched by one thread only, so it needs no locks; only the queue is shared | Parse on the net thread (needs locking around state) |

## 3. Repository layout

```
kaheet/
├── CMakeLists.txt
├── common/                 # linked into server, client, bot, tests
│   ├── net.h               # opaque socket API (NO system headers here)
│   ├── net_posix.c         # Linux/macOS implementation
│   ├── net_win32.c         # Winsock implementation (ONLY file that includes winsock2.h)
│   ├── plat.h / plat.c     # plat_now_ms() monotonic clock, plat_sleep_ms()
│   ├── protocol.h / .c     # LineReader framer, field splitter, message builders
│   └── log.h / log.c       # timestamped logging
├── server/
│   ├── main.c              # args, listen, accept loop, signal handling
│   ├── session.c           # per-connection thread: read → dispatch
│   ├── room.c              # room registry, PIN generation, join/leave, broadcast
│   ├── game.c              # per-room game thread: question timer, reveal, flow
│   ├── scoring.c           # pure functions: points, streak bonus
│   ├── leaderboard.c       # ranking, top-k, ahead/behind
│   └── question_bank.c     # CSV loader + validation
├── client/
│   ├── main.c              # raylib window + main loop
│   ├── net_thread.c        # recv loop → framer → event queue
│   ├── event_queue.c       # mutex-protected ring buffer
│   ├── state.c             # ClientState + apply_message()
│   ├── mock.c              # --mock: scripted server lines for GUI development
│   └── ui/
│       ├── theme.c         # palette, fonts, text helpers
│       ├── widgets.c       # button, textbox, answer tile, timer bar
│       └── screen_*.c      # title, connect, join, lobby, host_lobby, question,
│                           # result, leaderboard, podium, error
├── bot/main.c              # headless fake players for load testing
├── tests/                  # test_protocol.c, test_csv.c, test_scoring.c, test_rank.c, test_queue.c
├── assets/fonts/, assets/sfx/
├── data/questions/*.csv
└── docs/
```

## 4. Client: two-thread model

```
 ┌────────────── main thread (raylib) ──────────────┐        ┌──── net thread ────┐
 │ while (!WindowShouldClose()) {                   │        │ loop:              │
 │   while (queue_pop(&q, line))  ◄─────────────────┼────────┤   recv() blocking  │
 │       apply_message(&state, line);               │ queue  │   framer → lines   │
 │   handle_input(&state);  // keys 1-4, clicks     │(mutex) │   queue_push(line) │
 │      └─► net_send_all(sock, "ANSWER|3|2\n")      │        │ on error/EOF:      │
 │   BeginDrawing(); draw_screen(&state); End...    │        │   push DISCONNECTED│
 │ }                                                │        │   exit             │
 └──────────────────────────────────────────────────┘        └────────────────────┘
```

Rules:
- **Only the main thread calls raylib.** raylib's OpenGL context belongs to the thread that created the window.
- **Only the main thread sends.** So the client needs no send lock.
- **Only the main thread touches `ClientState`.** The queue is the only shared object.
- The countdown is drawn from `GetTime()` against the local time when `QUESTION` arrived, plus the `time_ms` it carried. It's for display only, because the server decides lateness.
- **Shutdown:** the main thread calls `net_shutdown(sock)`, which makes the blocked `recv` return, then it joins the net thread.
- `--mock FILE` replaces the net thread with one that pushes scripted lines on a timer, so screens are built and tested without a server.

## 5. Server: threads, data, and locking

```c
typedef enum { ROOM_LOBBY, ROOM_QUESTION, ROOM_REVEAL, ROOM_OVER } RoomState;

typedef struct Conn {           // one per TCP connection
    net_sock        sock;
    pthread_mutex_t send_lock;  // whole-line sends never interleave
    struct Room    *room;       // NULL until HOST/JOIN succeeds
    int             player_idx; // -1 for host / not joined
    bool            is_host;
} Conn;

typedef struct Player {
    int   id;
    char  name[17];
    Conn *conn;                 // NULL when disconnected (score kept)
    int   score, streak;
    int   answered_q;           // question index last answered, -1 if none
    int   choice;               // 1-4
    long long answer_ms;        // elapsed ms when the answer arrived
} Player;

typedef struct Room {
    char            pin[7];
    RoomState       state;
    Conn           *host;
    Player          players[MAX_PLAYERS];   // MAX_PLAYERS = 30
    int             n_players;
    QuestionBank   *bank;
    int             q;                      // current question index
    long long       q_start_ms, q_limit_ms;
    bool            next_requested;
    pthread_mutex_t lock;
    pthread_t       game_thread;
} Room;
```

**Threads:**
- **Accept thread** (`main`): `accept()` → allocate a `Conn` → spawn a session thread.
- **Session thread** (one per connection): blocking `recv` → framer → dispatch. Handles `HOST`, `JOIN`, `ANSWER`, `START`, `NEXT`, `PING`, `BYE`. It records answers under `room->lock`.
- **Game thread** (one per room, started by `START`): loops roughly every 20 ms. It checks the deadline or "everyone has answered", then reveals, scores, and broadcasts. Polling with `plat_sleep_ms(20)` avoids timed-condvar clock problems on Windows, and 20 ms is invisible to players.

**Lock order (always acquire in this order, never the reverse):**
`registry_lock` → `room->lock` → `conn->send_lock`

- Never call `recv()` while holding a lock.
- On Linux/macOS, `send()` to a peer that has already disconnected raises `SIGPIPE`, which kills the process by default. The server, client and bot call `signal(SIGPIPE, SIG_IGN)` at startup, so `send()` returns an error instead (Windows has no `SIGPIPE`).
- Broadcasting under `room->lock` is allowed because messages are small. `net_send_all()` loops until every byte is sent, since `send()` may write only part of the buffer.
- When a player disconnects: set `player->conn = NULL` under the room lock. The score stays and broadcasts skip `NULL` connections.

**Answer timing (decision D4):**
```
elapsed = plat_now_ms() - room->q_start_ms         // measured when the server receives the answer
accept if elapsed <= q_limit_ms + GRACE_MS          // GRACE_MS = 250 (network latency)
points use min(elapsed, q_limit_ms)
```

## 6. Scoring & ranking

**Points per question** (correct answers only, else 0):
```
speed_points = round(1000 × (1 − 0.5 × elapsed / limit))     // 1000 if instant, 500 at the buzzer
streak       = previous_streak + 1                            // reset to 0 on wrong/no answer
streak_bonus = min(100 × (streak − 1), 500)                   // 2nd in a row +100 … capped +500
points       = speed_points + streak_bonus
```

| Example | elapsed/limit | streak after | Points |
|---|---|---|---|
| Fast, first correct | 0.10 | 1 | 950 + 0 = **950** |
| Half time, 3rd in a row | 0.50 | 3 | 750 + 200 = **950** |
| Buzzer, 7th in a row | 1.00 | 7 | 500 + 500 = **1000** |
| Wrong | — | 0 | **0** |

**Ranking:** sort by score, highest first, using competition ranking for ties (1, 2, 2, 4). Tied players are listed alphabetically.
- *Ahead of you* = the nearest player with a **strictly higher** score; gap = their score − yours.
- *Behind you* = the nearest player with a **strictly lower** score; gap = yours − theirs.
- `-` when there is no such player (you're first or last).

## 7. Question bank format (CSV)

```
question,choice1,choice2,choice3,choice4,correct,time_limit
"Which layer of the OSI model does TCP operate at?",Network,Transport,Session,Data Link,2,20
```
- UTF-8, header row required, one question per row.
- Fields may be quoted with `"`; a literal `"` inside quotes is written `""`. Quote any field containing a comma.
- `correct` is **1–4**; `time_limit` is in seconds, **5–60**.
- **Forbidden characters in any field:** `|` and newlines, because they break the protocol. The loader rejects the row and prints `file:line: reason`.
- Limits: question ≤ 200 characters, each choice ≤ 60 characters, ≤ 100 questions per bank.
- An optional first comment line `# title: CMSC 137 Networking Trivia` sets the bank title shown to the host.

## 8. GUI design notes

| Element | Spec |
|---|---|
| Theme & Palette | "Network lab" dark high-contrast theme: `UI_BG` `#0A1624` (window), `UI_BAR` `#050D16` (top/bottom bars), `UI_SURFACE` `#13283F` (panels/cards), `UI_ACCENT` `#4CC9F0` (borders/headings/leaderboard bars), `UI_OK` `#5EF38C` (correct/primary/TTL bar), `UI_GOLD` `#FFD166` (1st place/score highlights), `UI_DANGER` `#F88687` (errors/timeout/TTL < 5 s), `UI_MUTED` `#24405F` (empty TTL segments/disabled) |
| Answer tiles | 1 = **Red** `#B4232F` (white text) · 2 = **Blue** `#1D58B8` (white text) · 3 = **Yellow** `#F2C230` (dark text `#050D16`) · 4 = **Green** `#1F7A45` (white text), with a big number on each tile so it doesn't rely on color alone |
| Base window | 1280×720, resizable; F11 toggles fullscreen; layout uses fractions of `GetScreenWidth()`/`GetScreenHeight()` so it scales to the projector |
| Fonts | **Pixelify Sans** (`TEXTURE_FILTER_POINT`) for headings, labels, and the 128 px host PIN; **JetBrains Mono** (`TEXTURE_FILTER_BILINEAR`) for question, answer, and body text (avoiding Pixelify Sans `C` vs `O` ambiguity). Loaded via `LoadFontEx` at 24/40/72/128 px; OFL licenses kept in `assets/fonts/` |
| Countdown | Segmented horizontal bar + seconds number; turns red (`UI_DANGER`) under 5 s |
| Host view | Readable from 5 m away: PIN in 128 px, high contrast, no small text |
| Input | Text boxes are built on `GetCharPressed()`/`IsKeyPressed(KEY_BACKSPACE)`; answers use keys `1`–`4` (and the numpad) or mouse clicks |

## 9. Build

- **Windows:** MSYS2 **UCRT64** shell: `pacman -S mingw-w64-ucrt-x86_64-{gcc,cmake,ninja}`
- **Linux/WSL:** `gcc`, `cmake`, plus the raylib build dependencies (`libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev libgl1-mesa-dev`)
- **macOS:** `xcode-select --install` (Apple clang), then `brew install cmake ninja`. raylib's CMake links the Cocoa, IOKit and OpenGL frameworks itself.
- raylib is fetched by CMake (`FetchContent`, pinned to tag `5.5`). Fallback if FetchContent fails: `pacman -S mingw-w64-ucrt-x86_64-raylib` (Windows) or `brew install raylib` (macOS).
- Windows link libraries: `ws2_32` (sockets), plus raylib's own (`winmm`, `gdi32`, `opengl32`).

```
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
./build/kaheet-server --port 5137 --banks data/questions
./build/kaheet-client
```
