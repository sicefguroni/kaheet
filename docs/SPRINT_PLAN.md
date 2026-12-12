# Kaheet — Sprint Plan (Dec 7 – Dec 16, 2026)

> **Team:** Group A-B (5 members) **Sprint window:** Mon Dec 7 – Wed Dec 16.
> Project exhibit/presentation is **Dec 17 or 18**. **Scope change from
> proposal:** The TUI is replaced by a **raylib GUI**, as the instructor's
> feedback asked ("explore using something like raylib instead of a TUI… benefit
> greatly from a colorful GUI"). Everything else in the proposal stays: C, TCP,
> a multithreaded server, a two-thread client, CSV question banks, PIN rooms,
> timed questions, speed and streak scoring, and a live leaderboard.

Related docs: [proposal.pdf](proposal.pdf) · [ARCHITECTURE.md](ARCHITECTURE.md)
· [PROTOCOL.md](PROTOCOL.md) · [../CONTRIBUTING.md](../CONTRIBUTING.md)

---

## 1. Timeline at a glance

| Sprint       | Dates                   | Theme                          | Checkpoint                                           |
| ------------ | ----------------------- | ------------------------------ | ---------------------------------------------------- |
| **Sprint 0** | Mon Dec 7 – Tue Dec 8   | Kickoff & foundations          | Everyone builds a raylib window; protocol agreed     |
| **Sprint 1** | Wed Dec 9 – Fri Dec 11  | Vertical slice                 | Host + players play one question end-to-end over LAN |
| **Sprint 2** | Sat Dec 12 – Mon Dec 14 | Full game & features           | Full game with scoring, leaderboard and podium       |
| **Sprint 3** | Tue Dec 15 – Wed Dec 16 | Testing, polish & exhibit prep | v1.0 tagged, rehearsals done                         |
| Exhibit      | Thu Dec 17 / Fri Dec 18 | Presentation                   | 🎉                                                   |

```
Dec  7  8 | 9 10 11 | 12 13 14 | 15 16 | 17 18
     Mo Tu| We Th Fr | Sa Su Mo | Tu We | Th Fr
     [ S0 ]|[  S1   ]|[   S2   ]|[ S3  ]| EXHIBIT
```

**Saturday Dec 12 and Sunday Dec 13 are optional work days.** Tasks are
scheduled on them for anyone who wants to work over the weekend. Anything not
done by Sunday rolls over to Monday.

---

## 2. Roles

All five roles are equal: none of them outranks another, and each carries
roughly the same workload. Decisions are made together in the group chat. Roles
were assigned at kickoff on Mon Dec 7. The **Owner** column in every task table
below uses these role names.

| Role                    | Assigned to | Owns (modules)                                                                                                           | Backup & reviewer            |
| ----------------------- | ----------- | ------------------------------------------------------------------------------------------------------------------------ | ---------------------------- |
| **Build & Integration** | Cef         | Repo setup, CMake build, protocol library, client state machine, connecting the client screens to networking             | GUI (Angelle)                |
| **Server**              | Francis     | Socket/platform layer, accept loop, per-client threads, room registry & PINs, disconnect handling, server CLI            | Game Engine (Aira)           |
| **Game Engine**         | Aira        | CSV question bank parser, game/timer thread, answer validation, scoring & streaks, leaderboard ranking, question content | Server (Francis)             |
| **GUI**                 | Angelle     | Theme, fonts, widgets, all player screens, host projector view, visual polish                                            | Client Core & QA (Dominique) |
| **Client Core & QA**    | Dominique   | Client network thread, event queue, input handling, headless bot client, test plan, podium screen, user guide            | Build & Integration (Cef)    |

**Your backup reviews your PRs.** This is a team convention, not a GitHub
setting, so nothing stops a merge if a reviewer is unavailable in a crunch.
Still, always get the review before merging. Reviewing keeps the backup current
on the module, so they can take over if its owner falls behind. Everyone reviews
exactly one role, and each role has exactly one reviewer:

- Francis ⇄ Aira review each other (the game thread runs inside the server and
  shares its locks).
- Angelle reviews Cef, Dominique reviews Angelle, and Cef reviews Dominique.

**Cross-role PRs:** if a PR also changes another role's modules (for example
S2-12, a podium screen built with GUI widgets), that role's owner reviews too. A
change to `common/` needs a review from each role that uses the changed code.

---

## 3. Checkpoints

These are targets that tell the group whether it's on track, not hard gates.

| ID     | Target date | What "done" looks like                                                                                                                                                                                                                                     |
| ------ | ----------- | ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| **C0** | Tue Dec 8   | Repo exists, and `main` builds on every member's laptop. Everyone has posted a screenshot of a raylib window. PROTOCOL.md v1 is agreed.                                                                                                                    |
| **C1** | Fri Dec 11  | On 2+ machines over LAN, a host creates a room and players join by PIN and name. One question is shown with a countdown. Players answer with keys 1–4. The correct answer is revealed. Ten bot clients can join the same room without the server crashing. |
| **C2** | Mon Dec 14  | A full multi-question game works with speed and streak scoring, a top-5 leaderboard, each player's rank with who is ahead and behind, and a podium. Players and the host disconnecting are handled. Screens are styled. Tagged `v0.9`.                     |
| **C3** | Wed Dec 16  | Known crash/blocker bugs are fixed. Poster/slides are ready, there's a backup video, and the group has rehearsed. Tagged `v1.0`.                                                                                                                           |

---

## 4. Sprint backlog (end-to-end)

Estimates are in hours of focused work. A dependency (**Deps**) should be merged
before a task is _finished_, though you can often _start_ earlier against a mock
or stub.

**This is our checklist.** Once you have opened your PR for a task, add a commit
to it that edits this file: change `[ ]` to `[x]` in the **Done** column and put
the PR link in the **PR** column, for example
`[#12](https://github.com/sicefguroni/kaheet/pull/12)`. Tasks with no PR (calls,
laptop setup) are ticked without a link. A task with several PRs lists them all.

### Sprint 0: Kickoff & foundations (Mon Dec 7 – Tue Dec 8)

The GitHub repo is already set up at
[github.com/sicefguroni/kaheet](https://github.com/sicefguroni/kaheet). `main`
only accepts changes through a PR, with 0 required approvals: getting your
backup's review (§2) is a team convention.

| Done | ID    | Task                                                                                                                                                                                  | Owner               | PR                                                   | Est | Deps  | Acceptance criteria                                                                                                  |
| :--: | ----- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ------------------- | ---------------------------------------------------- | --- | ----- | -------------------------------------------------------------------------------------------------------------------- |
| [ ]  | S0-01 | Kickoff call: walk through this plan, collect role preferences and assign roles, agree on the raylib pivot, pick a daily standup time                                                 | **All**             |                                                      | 1   | —     | Roles filled in §2; standup time set                                                                                 |
| [x]  | S0-02 | CMake skeleton with targets `kaheet-server`, `kaheet-client`, `kaheet-bot`, `kaheet-tests`; raylib 5.5 through FetchContent; `-Wall -Wextra`; `Threads::Threads`; `ws2_32` on Windows | Build & Integration | [#5](https://github.com/sicefguroni/kaheet/pull/5)   | 3   | —     | `cmake -B build && cmake --build build` works on MSYS2 UCRT64, Linux/WSL and macOS; the client opens an empty window |
| [ ]  | S0-03 | Toolchain setup on your own laptop (MSYS2 UCRT64, Linux or macOS; see ARCHITECTURE.md §9), build `main`, run the client                                                               | **All**             |                                                      | 1   | S0-02 | Screenshot of the Kaheet window posted in the group chat                                                             |
| [ ]  | S0-04 | Review and agree on protocol v1 ([PROTOCOL.md](PROTOCOL.md))                                                                                                                          | **All**             |                                                      | 1   | —     | Everyone has approved it; later changes go through a PR to PROTOCOL.md                                               |
| [x]  | S0-05 | `common/net` + `common/plat`: socket abstraction (Win32 and POSIX), `plat_now_ms()` monotonic clock, `plat_sleep_ms()`, `net_send_all()`; ignore `SIGPIPE` on Linux/macOS             | Server              | [#6](https://github.com/sicefguroni/kaheet/pull/6)   | 4   | S0-02 | An echo test passes on Windows and on Linux or macOS; no `#include <windows.h>` in any header                        |
| [x]  | S0-06 | `common/protocol`: line framer (handles partial and merged TCP reads), `\|` field splitter, message builders and parsers for every message type                                       | Build & Integration | [#18](https://github.com/sicefguroni/kaheet/pull/18) | 4   | S0-04 | Unit tests cover split reads, two messages in one read, an over-long line, and an empty field                        |
| [x]  | S0-07 | Finalize the CSV question bank format; write 2 sample banks of 10+ questions each                                                                                                     | Game Engine         | [#8](https://github.com/sicefguroni/kaheet/pull/8)   | 2   | —     | Files in `data/questions/` follow the format in ARCHITECTURE.md §7                                                   |
| [x]  | S0-08 | Wireframes for all screens (Title, Connect, Join, Host Lobby, Player Lobby, Question, Result, Leaderboard, Podium, Error); color palette; font choice (open license)                  | GUI                 | [#14](https://github.com/sicefguroni/kaheet/pull/14) | 3   | —     | Wireframes posted (paper photo or Figma); palette hex codes added to ARCHITECTURE.md §8                              |
| [x]  | S0-09 | Client event queue: thread-safe ring buffer of received lines (mutex), plus an `EV_DISCONNECTED` signal                                                                               | Client Core & QA    | [#7](https://github.com/sicefguroni/kaheet/pull/7)   | 3   | S0-02 | A unit test with one producer thread and one consumer thread passes 10,000 messages in order                         |

### Sprint 1: Vertical slice (Wed Dec 9 – Fri Dec 11)

| Done | ID    | Task                                                                                                                                                                        | Owner               | PR                                                   | Est | Deps                | Acceptance criteria                                                                         |
| :--: | ----- | --------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ------------------- | ---------------------------------------------------- | --- | ------------------- | ------------------------------------------------------------------------------------------- |
| [x]  | S1-01 | Server `main`: listen on a port, accept loop, one thread per connection, client cap, clean shutdown on Ctrl+C                                                               | Server              | [#12](https://github.com/sicefguroni/kaheet/pull/12) | 4   | S0-05               | 20 telnet/netcat connections are accepted; Ctrl+C exits without hanging                     |
| [ ]  | S1-02 | Client session: framed read loop, command dispatch table, per-client send mutex, cleanup on disconnect                                                                      | Server              |                                                      | 4   | S0-06, S1-01        | Typing `PING` over netcat returns `PONG`; killing the client frees its slot                 |
| [ ]  | S1-03 | Room registry: `HOST` creates a room with a unique 6-digit PIN; `JOIN` validates the PIN and the name (unique, case-insensitive); broadcast `LOBBY` on every change         | Server              |                                                      | 4   | S1-02               | Wrong PIN → `ERR\|BAD_PIN`; duplicate name → `ERR\|NAME_TAKEN`; the host sees the live list |
| [x]  | S1-04 | CSV parser (quoted fields, `""` escape, CRLF tolerance) with validation errors that show line numbers; unit tests                                                           | Game Engine         | [#11](https://github.com/sicefguroni/kaheet/pull/11) | 4   | S0-07               | A bad row prints `bank.csv:7: correct index must be 1-4`; sample banks load                 |
| [ ]  | S1-05 | Game thread per room: `START` → broadcast `QUESTION` → collect answers until the deadline or until everyone has answered → send `REVEAL`/`RESULT` → wait for `NEXT`         | Game Engine         |                                                      | 5   | S1-03, S1-04        | Driven by bots, a 3-question game runs through to the end on the server console             |
| [ ]  | S1-06 | Answer validation: reject late answers (server clock + 250 ms grace), duplicates, wrong question index, and answers from the host or non-players                            | Game Engine         |                                                      | 2   | S1-05               | Each case returns the matching `ERR` code (tested with netcat)                              |
| [ ]  | S1-07 | Client network thread: connect, run a blocking `recv` loop through the framer, push lines to the queue; signal on disconnect; shut down cleanly when the window closes      | Client Core & QA    |                                                      | 4   | S0-05, S0-06, S0-09 | Client prints received lines to the console; closing the window doesn't hang                |
| [ ]  | S1-08 | Headless bot client `kaheet-bot --server IP --pin 123456 --count N` that joins and answers randomly after a random delay                                                    | Client Core & QA    |                                                      | 4   | S0-05, S0-06        | 10 bots join one room and answer every question                                             |
| [x]  | S1-09 | Client state machine + screen router (`ClientState`, `apply_message()`), plus a **`--mock` mode** that feeds scripted server lines so the GUI can be built without a server | Build & Integration | [#20](https://github.com/sicefguroni/kaheet/pull/20) | 4   | S0-06               | `--mock` steps through Lobby → Question → Result screens                                    |
| [x]  | S1-10 | Theme module: palette constants, TTF font loading at 2–3 sizes, centered and word-wrapped text helpers                                                                      | GUI                 | [#15](https://github.com/sicefguroni/kaheet/pull/15) | 3   | S0-08               | Long question text wraps inside a box on the test screen                                    |
| [ ]  | S1-11 | Widgets: button (hover/press), text box (typing, backspace, max length), answer tile (color + number), countdown bar                                                        | GUI                 |                                                      | 4   | S1-10               | Widget demo screen works with mouse and keyboard                                            |
| [ ]  | S1-12 | Screens v0: Title (Host / Join), Connect (server IP), Join (PIN + name), Lobby, Question (4 tiles + timer), Result (basic)                                                  | GUI                 |                                                      | 5   | S1-09, S1-11        | All screens reachable in `--mock` mode                                                      |
| [ ]  | S1-13 | Integration: main loop drains the queue → `apply_message()` → render; UI actions send protocol messages                                                                     | Build & Integration |                                                      | 4   | S1-07, S1-09, S1-12 | The C1 scenario works on one laptop (server + host + 2 clients on localhost)                |
| [ ]  | S1-14 | LAN test + Sprint 1 review & Sprint 2 planning (Fri evening): 1 server, 1 host, 2+ laptops, 10 bots; log every bug as an issue                                              | **All**             |                                                      | 1   | S1-13               | C1 met, or the remaining gaps are written down and re-planned                               |

### Sprint 2: Full game & features (Sat Dec 12 – Mon Dec 14)

Sat and Sun are optional work days; see the day-by-day plan in §5.

| Done | ID    | Task                                                                                                                                                                    | Owner                       | PR                                                   | Est | Deps         | Acceptance criteria                                                                                                          |
| :--: | ----- | ----------------------------------------------------------------------------------------------------------------------------------------------------------------------- | --------------------------- | ---------------------------------------------------- | --- | ------------ | ---------------------------------------------------------------------------------------------------------------------------- |
| [x]  | S2-01 | Scoring module: speed formula + streak bonus as pure functions (ARCHITECTURE.md §6); unit tests                                                                         | Game Engine                 | [#13](https://github.com/sicefguroni/kaheet/pull/13) | 3   | —            | Tests cover instant, half-time, last-millisecond, wrong, and streaks 1–7                                                     |
| [ ]  | S2-02 | Leaderboard: sort, competition ranking (1,2,2,4), top-5 `LEADERBOARD` broadcast, per-player `RANK` with nearest ahead/behind and point gaps                             | Game Engine                 |                                                      | 4   | S2-01        | Tests cover ties, first place (no one ahead), last place (no one behind), and a single player                                |
| [ ]  | S2-03 | Full game flow: loop over all questions, host `NEXT`, `GAMEOVER` with the top 3, room teardown                                                                          | Game Engine                 |                                                      | 3   | S2-02        | A 15-question game with 10 bots finishes; the room is freed                                                                  |
| [ ]  | S2-04 | Exhibit question banks: **CMSC 137 networking trivia**, general knowledge, and a fun/pop-culture bank (15+ each, facts double-checked)                                  | Game Engine                 |                                                      | 2   | S1-04        | All three load with no warnings; another member has proofread them                                                           |
| [ ]  | S2-05 | Disconnects: a player who leaves mid-game keeps their score and is marked offline; if the host leaves, players get `ROOM_CLOSED` and the room is freed                  | Server                      |                                                      | 4   | S1-05        | Killing a bot or the host mid-question doesn't crash or hang the server                                                      |
| [ ]  | S2-06 | Input hardening: line length cap, malformed message → `ERR\|BAD_MSG`, name sanitization, bank filename sanitization (no `/`, `\`, `..`)                                 | Server                      |                                                      | 2   | S1-02        | Over netcat, an over-long line, garbage text, a bad name and a bad bank name each get an `ERR`, and the server keeps running |
| [ ]  | S2-07 | Server CLI and console: `--port`, `--banks DIR`; print all LAN IPv4 addresses at startup; timestamped logs                                                              | Server                      |                                                      | 2   | S1-01        | Startup banner shows `Players connect to: 192.168.x.x:5137`                                                                  |
| [ ]  | S2-08 | Load test: 10 bots in one room play a full game; fix any crash or hang found                                                                                            | Server (+ Client Core & QA) |                                                      | 1   | S2-03, S1-08 | 3 full games in a row finish with no crash or hang                                                                           |
| [ ]  | S2-09 | Host projector view: big PIN + server IP, player names appearing as they join, Start button, question view with the timer, correct answer after the reveal, Next button | GUI                         |                                                      | 5   | S1-12        | Readable from 5 m away on a 1080p projector (big fonts, high contrast)                                                       |
| [ ]  | S2-10 | Result screen: correct/wrong banner, "+points", streak indicator, current rank                                                                                          | GUI                         |                                                      | 3   | S1-12        | Matches the wireframe; works in `--mock`                                                                                     |
| [ ]  | S2-11 | Leaderboard screen: top-5 bars + "You are #k: X pts behind <name>, Y pts ahead of <name>" panel                                                                         | GUI                         |                                                      | 4   | S1-12        | Handles 1st place, last place, and ties                                                                                      |
| [ ]  | S2-12 | Podium / game-over screen (top 3 + your final rank)                                                                                                                     | Client Core & QA            |                                                      | 3   | S1-12        | Works in `--mock` and in a live game                                                                                         |
| [ ]  | S2-13 | Input polish: keys 1–4 and mouse clicks; lock after answering; disable at time-up; Enter/Tab in forms; inline validation messages (bad PIN, name taken)                 | Client Core & QA            |                                                      | 3   | S1-12        | Pressing keys twice can't send two answers; error text shows under the field                                                 |
| [ ]  | S2-14 | Test plan + manual test checklist (`docs/TEST_PLAN.md`)                                                                                                                 | Client Core & QA            |                                                      | 2   | —            | Covers every feature in the proposal and every `ERR` code                                                                    |
| [ ]  | S2-15 | Client handling for `RANK`, `LEADERBOARD`, `GAMEOVER`, `ROOM_CLOSED`, `ERR`; "connection lost" screen with Back to Title                                                | Build & Integration         |                                                      | 4   | S1-13        | Killing the server mid-game shows the error screen, not a crash                                                              |
| [ ]  | S2-16 | Integration testing: run full games from the latest `main` each day, log bugs as issues, tag `v0.9` on Monday                                                           | Build & Integration         |                                                      | 3   | S2 tasks     | C2 met, or the remaining gaps are posted in the group chat                                                                   |

### Sprint 3: Testing, polish & exhibit prep (Tue Dec 15 – Wed Dec 16)

| Done | ID    | Task                                                                                                                                                                                             | Owner                     | PR  | Est    | Deps          | Acceptance criteria                                    |
| :--: | ----- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------ | ------------------------- | --- | ------ | ------------- | ------------------------------------------------------ |
| [ ]  | S3-01 | Bug bash (Tue morning): full games on all 5 laptops + bots; triage into P0 (crash/blocks demo), P1 (visible bug), P2 (cosmetic)                                                                  | **All**                   |     | 2      | S2 tasks      | Every bug is an issue with a priority and an owner     |
| [ ]  | S3-02 | Fix bugs in your own area, P0 first; then help others                                                                                                                                            | **All**                   |     | 4      | S3-01         | No open P0 bugs by Wed afternoon                       |
| [ ]  | S3-03 | Visual polish: screen transitions, F11 fullscreen toggle, resolution scaling for the projector; optional sound effects                                                                           | GUI                       |     | 4      | S2-09 – S2-12 | Host view looks right at 1280×720 and 1920×1080        |
| [ ]  | S3-04 | README user guide: how to run the server, host and players at the exhibit, with screenshots                                                                                                      | Client Core & QA          |     | 2      | S3-03         | A non-member can follow it and start a game            |
| [ ]  | S3-05 | Exhibit poster/slides: problem, architecture diagram, threading model, protocol example, scoring formula, screenshots, team                                                                      | Game Engine + Server      |     | 2 each | S2 tasks      | Reviewed by the whole group Wed morning                |
| [ ]  | S3-06 | Demo script (3–5 min walkthrough), booth roles, backup screen recording of a full game                                                                                                           | Build & Integration + GUI |     | 1 each | S3-02         | Video saved offline on 2 laptops and a USB drive       |
| [ ]  | S3-07 | Exhibit network kit: phone hotspot or pocket router, IP plan, steps to allow the app through Windows Firewall and the macOS firewall, fallback of running everything on one laptop via localhost | Server                    |     | 1      | S2-07         | Checklist in `docs/EXHIBIT_CHECKLIST.md`               |
| [ ]  | S3-08 | Full dress rehearsals (Wed afternoon and evening) on the team laptops, using the hotspot and the demo script                                                                                     | **All**                   |     | 2      | S3-06         | At least one run goes start to finish without stopping |
| [ ]  | S3-09 | Tag `v1.0` on `main` (Wed Dec 16)                                                                                                                                                                | Build & Integration       |     | 0.5    | S3-02         | Tag pushed to GitHub                                   |

### Stretch goals (if time allows)

1. Sound effects (countdown tick, correct, wrong, podium fanfare). Owner: GUI
2. Server discovery on the LAN through a UDP broadcast, so players don't type an
   IP. Owner: Server
3. Reconnect with the same name mid-game, keeping the score. Owner: Server
4. True/False question type (2 tiles). Owner: Game Engine
5. JSON question banks (the proposal mentions CSV/JSON). Owner: Game Engine
6. Host can kick a player from the lobby. Owner: Client Core & QA
7. Host view extras: a live "N of M answered" counter and an answer-distribution
   chart after the reveal (needs a new `ANSWERS` message and a `counts` field on
   `REVEAL`). Owner: GUI + Server
8. Windows release zip (`.exe` files, DLLs, `assets/`, `data/`, `.bat`
   launchers) that runs on a laptop without MSYS2. Owner: Build & Integration

---

## 5. Day-by-day plan

| Day     | Date       | Tasks                                                                                                                                    | Notes                                                       |
| ------- | ---------- | ---------------------------------------------------------------------------------------------------------------------------------------- | ----------------------------------------------------------- |
| Mon     | Dec 7      | S0-01 kickoff & role assignment, S0-02 CMake                                                                                             | Push a buildable skeleton tonight if possible               |
| Tue     | Dec 8      | S0-03 toolchains, S0-04 protocol, S0-05 net/plat, S0-06 protocol lib, S0-07 banks, S0-08 wireframes, S0-09 queue                         | Checkpoint C0                                               |
| Wed     | Dec 9      | S1-01 accept loop, S1-02 sessions, S1-04 CSV parser, S1-07 client net thread, S1-09 state machine + mock, S1-10 theme                    | —                                                           |
| Thu     | Dec 10     | S1-03 rooms, S1-05 game thread, S1-08 bot client, S1-11 widgets, S1-12 screens                                                           | The bot unblocks server testing; `--mock` unblocks GUI work |
| Fri     | Dec 11     | S1-06 answer validation, S1-12 screens (finish), S1-13 integration, S1-14 LAN test + review                                              | Checkpoint C1                                               |
| **Sat** | **Dec 12** | _(optional)_ S2-01 scoring, S2-02 leaderboard, S2-05 disconnects, S2-07 server CLI, S2-09 host view, S2-13 input polish, S2-14 test plan | Weekend: work if you're available                           |
| **Sun** | **Dec 13** | _(optional)_ S2-03 full flow, S2-06 hardening, S2-08 load test, S2-10 result screen, S2-11 leaderboard screen, S2-12 podium              | Weekend: work if you're available                           |
| Mon     | Dec 14     | S2-04 exhibit banks, S2-15 client messages, S2-16 integration + review; finish anything left from the weekend                            | Checkpoint C2, tag `v0.9`                                   |
| Tue     | Dec 15     | S3-01 bug bash (AM), S3-02 fixes, S3-03 polish, S3-05 poster draft, S3-07 network kit                                                    | —                                                           |
| Wed     | Dec 16     | S3-02 fixes, S3-04 user guide, S3-05 poster final, S3-06 demo script + video, S3-08 rehearsals, S3-09 v1.0                               | Checkpoint C3, last sprint day                              |
| Thu/Fri | Dec 17–18  | **Exhibit**                                                                                                                              | Bring hotspot, chargers, HDMI adapter, USB drive            |

---

## 6. Dependencies

```
S0-04 Protocol agreed
   └─► S0-06 protocol lib ─┬─► S1-02 session ─► S1-03 rooms ─► S1-05 game thread ─► S2-03 full flow ─┐
                           │                                                                      ├─► S3 bug bash ─► v1.0
S0-05 net/plat ────────────┴─► S1-07 client net thread ─► S1-13 integration ─► S2-15 client msgs ───┤
S0-08 wireframes ─► S1-10 theme ─► S1-11 widgets ─► S1-12 screens ─► S2-09/10/11 styled screens ────┘
```

**How the roles avoid blocking each other:**

- **Server and Game Engine don't wait for the GUI:** they test with netcat
  (`ncat 127.0.0.1 5137`, then type `PING`) and with the bot client (S1-08).
- **GUI doesn't wait for the server:** `--mock` mode (S1-09) feeds scripted
  protocol lines into the same queue the network thread fills.
- **Nobody waits on the protocol:** it is agreed on Day 2. Later changes go
  through a PR to PROTOCOL.md.

---

## 7. Working agreements

**Daily standup:** asynchronous, posted in the group chat **by 10 AM** in this
format:

```
Yesterday: S1-03 rooms — PIN generation done, JOIN validation 80%
Today:     finish S1-03, start S2-05
Blockers:  need S0-06 framer merged
```

**Bug priorities:** **P0**: crash, hang, or blocks the demo; fix first. **P1**:
visible wrong behavior. **P2**: cosmetic.

---

## 8. Risks & mitigations

| Risk                                                                                                            | Likelihood | Impact                   | Mitigation                                                                                                                                                                    | Owner               |
| --------------------------------------------------------------------------------------------------------------- | ---------- | ------------------------ | ----------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ------------------- |
| `windows.h` name clashes with raylib (`Rectangle`, `CloseWindow`, `DrawText`, `PlaySound`)                      | High       | Build breaks             | Winsock is included **only** in `common/net_win32.c`; `net.h` exposes opaque types; never put raylib and networking headers in the same file                                  | Server              |
| Race conditions / deadlocks on the server                                                                       | Medium     | Crash or hang mid-demo   | Fixed lock order (ARCHITECTURE.md §5); bot load test (S2-08)                                                                                                                  | Server, Game Engine |
| Members' laptops can't build raylib                                                                             | Medium     | Lost days                | Day-1 toolchain check (S0-03); PRs that change CMake or `common/` get built on both Windows and Linux/macOS before merging; fallback `pacman -S mingw-w64-ucrt-x86_64-raylib` | Build & Integration |
| Exhibit Wi-Fi blocks peer connections (client isolation) or the laptop firewall (Windows/macOS) blocks the port | High       | Demo fails               | Bring our own hotspot/router; firewall steps in the checklist; localhost fallback; backup video                                                                               | Server              |
| Schedule slip (10 days, finals season)                                                                          | High       | Missing features         | Integrate daily; stretch goals last; backup roles; bots replace manual testing                                                                                                | All                 |
| Integration surprises late                                                                                      | Medium     | Last-minute bugs         | Vertical slice by Day 5 (C1); integrate daily, not at the end                                                                                                                 | Build & Integration |
| raylib web builds can't open raw TCP sockets                                                                    | —          | No browser/phone clients | Out of scope: desktop clients only; noted in the poster as future work                                                                                                        | —                   |

---

## 9. Traceability: proposal → tasks

| Proposal item                                                                                    | Delivered by                              |
| ------------------------------------------------------------------------------------------------ | ----------------------------------------- |
| Language: C                                                                                      | Whole codebase (C11)                      |
| Networking: TCP                                                                                  | S0-05, S0-06, S1-01, S1-02, S1-07         |
| Multithreaded server                                                                             | S1-01, S1-02, S1-05, S2-08                |
| Two-thread client                                                                                | S0-09, S1-07, S1-13                       |
| ~~TUI~~ → **raylib GUI**: color-coded tiles (Red/Blue/Yellow/Green), countdown bars, hotkeys 1–4 | S1-10, S1-11, S1-12, S2-09 – S2-13, S3-03 |
| CSV question banks                                                                               | S0-07, S1-04, S2-04                       |
| Lobby & rooms with PIN + unique names                                                            | S1-03, S2-09                              |
| Game screen: question, timer, 4 choices, press 1–4                                               | S1-12, S2-13                              |
| Timed questions, synchronized, late answers rejected                                             | S1-05, S1-06                              |
| Scoring: correct + speed + streak bonus                                                          | S2-01                                     |
| Live leaderboard; own place and who is ahead/behind                                              | S2-02, S2-11                              |
