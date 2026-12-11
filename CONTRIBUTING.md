# Contributing to Kaheet

There are five of us and ten days, so these rules exist to keep `main` working at all times.

## Workflow

1. **Pick your next task** from [docs/SPRINT_PLAN.md](docs/SPRINT_PLAN.md) and list it under "Today" in your daily standup, so nobody else starts it.
2. **Branch from the latest `main`:**
   ```
   git switch main && git pull
   git switch -c feat/S1-03-room-registry
   ```
   Prefixes: `feat/`, `fix/`, `test/`, `docs/`, `chore/`, always followed by the task ID.
3. **Commit small and often:**
   ```
   S1-03: generate unique 6-digit room PINs
   ```
   Format: `<task-id>: <imperative summary>` (≤ 72 chars).
4. **Open a PR early** (as a draft is fine) titled `S1-03: Room registry`. Fill in the checklist below.
5. **Always get 1 approving review from your backup before merging.** GitHub won't enforce this; it's our convention (see SPRINT_PLAN §2): Francis ⇄ Aira; Angelle reviews Cef, Dominique reviews Angelle, Cef reviews Dominique. If the PR also changes another role's modules, that role's owner reviews too. A change to `common/` needs a review from each role that uses the changed code. Reviewers respond within **12 hours**.
6. **Squash-merge** once your backup approves. GitHub deletes the branch automatically.

**Never push directly to `main`.** Keep `main` runnable at all times, especially during Sprint 3 (Dec 15–16) when we rehearse from it.

## PR checklist

```
- [ ] Task ID in the PR title (e.g. `S1-03: Room registry`); add `Fixes #__` if it fixes a bug issue
- [ ] Builds with no new warnings, and `ctest --test-dir build` passes, on your machine
- [ ] If CMake or `common/` changed: someone on the other OS (Windows ↔ Linux/macOS) built this branch too
- [ ] Acceptance criteria demonstrated (screenshot / log / test output below)
- [ ] Unit tests added for pure logic (protocol, CSV, scoring, ranking)
- [ ] PROTOCOL.md / ARCHITECTURE.md updated if behavior changed
- [ ] The task's row in SPRINT_PLAN.md is ticked `[x]` and has this PR's link (add it in a commit after the PR is opened)
```

## C style

- **C11**, compiled with `-Wall -Wextra`. Treat warnings as bugs.
- 4-space indent, braces on the same line, `snake_case` for functions and variables, `PascalCase` for types, `UPPER_CASE` for macros and constants.
- **Prefix public functions with the module name:** `room_join()`, `proto_build_question()`, `net_send_all()`, `ui_draw_tile()`.
- Use fixed-size buffers with explicit bounds (`snprintf`, never `sprintf`/`strcpy`/`gets`).
- Check every socket and thread call's return value.
- **Header hygiene (important):** `windows.h`/`winsock2.h` appear **only** in `common/net_win32.c`. A file that includes `raylib.h` must never include system networking headers. This prevents the `Rectangle`/`CloseWindow`/`DrawText` name clashes.
- **Thread safety:** follow the lock order in ARCHITECTURE.md §5. Never block on `recv()` while holding a lock. Only the client's main thread may call raylib.
- Keep each function under about 60 lines. Name magic numbers (`#define GRACE_MS 250`).

## Testing

- `ctest --test-dir build` runs the unit tests. Run them before opening a PR.
- `kaheet-bot` is a fake player for server testing. `kaheet-client --mock` replays canned server messages for GUI testing.
- Bugs go in GitHub issues with: steps to reproduce, expected vs actual behavior, and logs. Put the priority at the start of the title, e.g. `[P0] Server hangs when host leaves`.
