# Kaheet 🎯

A live, multiplayer, multiple-choice quiz game in C, built for CMSC 137. A host opens a room with a PIN and players join by PIN and name. Everyone gets the same timed question at the same moment and answers with keys **1–4** on colored tiles. Faster correct answers and answer streaks earn more points, and a live leaderboard shows each player their rank and who is just ahead and behind.

- **Language:** C11
- **Networking:** TCP sockets, custom line-based protocol
- **Server:** multithreaded (one thread per connection + one game thread per room)
- **Client:** raylib GUI with two threads (render/input thread + network thread)
- **Content:** CSV question banks

> **Status:** 🚧 In development. Sprint 0 runs Dec 7–8, 2026, and the exhibit is Dec 17/18, 2026.

## Team: Group A-B

| Role | Member | Reviewed by |
|---|---|---|
| Build & Integration (repo, build, protocol, integration) | Cef | Angelle |
| Server (networking & concurrency) | Francis | Aira |
| Game Engine (game logic & question data) | Aira | Francis |
| GUI (raylib screens) | Angelle | Dominique |
| Client Core & QA (client networking, testing) | Dominique | Cef |

## Docs

| Doc | What's inside |
|---|---|
| [docs/proposal.pdf](docs/proposal.pdf) | Our original project proposal (scope baseline) |
| [docs/SPRINT_PLAN.md](docs/SPRINT_PLAN.md) | Timeline, milestones, every task with owner/estimate/acceptance criteria, risks |
| [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) | System design, threading & locking, scoring formula, CSV format, GUI spec |
| [docs/PROTOCOL.md](docs/PROTOCOL.md) | Wire protocol v1: every message, error code, example session |
| [CONTRIBUTING.md](CONTRIBUTING.md) | Git workflow, branch/commit/PR rules, C style |

## Build (planned, available once task S0-02 lands)

```bash
# Windows: MSYS2 UCRT64 shell   |   Linux/WSL/macOS: any shell
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
```

## Run

```bash
./build/kaheet-server --port 5137 --banks data/questions   # prints the LAN IP for players
./build/kaheet-client                                      # choose Host or Join
./build/kaheet-bot --server 127.0.0.1 --pin 123456 --count 10   # fake players for testing
```

## License

TBD by the team (MIT suggested). Third-party: raylib (zlib license); fonts keep their own OFL license in `assets/fonts/`.
