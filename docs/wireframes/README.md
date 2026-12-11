# Kaheet GUI Wireframes (S0-08)

Theme: **"Network lab"** (dark, high-contrast palette for projector legibility).

## Fonts
- **Pixelify Sans** (`assets/fonts/PixelifySans-*.ttf`, OFL): headings, labels, tile numbers, and the 128 px host PIN (`TEXTURE_FILTER_POINT`).
- **JetBrains Mono** (`assets/fonts/JetBrainsMono-*.ttf`, OFL): question text, answer choices, form inputs, and data readouts (`TEXTURE_FILTER_BILINEAR`), avoiding the Pixelify Sans uppercase `C` vs `O` ambiguity (`TCP` / `SYN-ACK`).

## Trims & Changes from Initial Mockup (v1 Protocol Alignment)

1. **Title / Welcome (`01_title.png`)**: Single form for Server IP, Room PIN, Nickname, and Question Bank (host); renamed "Start a server (host)" to "Host a game"; inline `ERR` messages under fields.
2. **Host Lobby (`02_lobby_host.png`)**: Removed per-client latency (`12 ms`) and timestamped log (`LOBBY` sends names only). Enlarged PIN to 128 px and replaced the 4-node radial layout with a grid supporting up to 30 players.
3. **Player Lobby (`03_lobby_player.png`)**: Added a dedicated "Waiting for host" screen showing PIN, player list, and Back button.
4. **Get Ready**: Removed for v0 since no protocol message exists and `time_ms` starts counting when `QUESTION` arrives.
5. **Player Question (`04_question_player.png`)**: Removed the "sent" client list and "2/4 packets received" counter; segmented TTL bar turns red (`#F88687`) under 5 s.
6. **Host Question (`05_question_host.png`)**: Projector-readable view with non-clickable tiles, big timer, reveal highlight, and `Next` button.
7. **Answer Reveal / Result (`06_result.png`)**: Removed "Traffic by answer" chart and explanation line (not in CSV/protocol v1). Added wrong/timeout states and client-derived payload breakdown (`streak_bonus = min(100 * (streak - 1), 500)`, `speed_points = points - streak_bonus`).
8. **Leaderboard (`07_leaderboard.png`)**: Removed the `LAST` column and rank-change arrows for other players (`LEADERBOARD` sends `name:score` only). Footer maps directly to `RANK`.
9. **Podium (`08_podium.png`)**: Added `"You finished #k"` for players outside top 3; changed `"Play again"` to `"Back to title"`.
10. **Connection Lost / Error (`09_error.png`)**: Removed `"Reconnecting... attempt 2 of 3"`; shows `"Your score is saved"` on mid-game disconnect and `"Back to title"`.
