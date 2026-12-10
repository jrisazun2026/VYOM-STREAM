# VYOM-STREAM

**Malayalam-first Telegram Voice Chat streaming bot** — C++20 control service with a Pyrogram MTProto bridge and NTgCalls native media engine.

## Agreed project direction
- Playback: Telegram group Voice Chats
- Sources: YouTube + direct HTTP(S) stream URLs
- Quality: request the best available source quality (up to 1080p video in this initial bridge)
- One assistant account
- Deployment: Railway
- Built-in and custom catalogue: Malayalam-language channels only
- Work directly on the `main` branch

## Current implementation
- [x] C++20 Railway service and HTTP health endpoint
- [x] Telegram Bot API long-polling command listener
- [x] Pyrogram assistant bridge using `ASSISTANT_SESSION`
- [x] PyTgCalls / native NTgCalls media transport dependency
- [x] Bridge endpoints for play, pause, resume and stop
- [x] `/start`, `/help`, `/ping`, `/channels`, `/play URL`, `/vplay URL`, `/pause`, `/resume`, `/stop`
- [ ] Verify assistant authentication and Voice Chat playback on Railway in a private test group
- [ ] Persistent custom channel/settings store and Malayalam channel stream catalogue
- [ ] Runtime tests for reconnect, stream errors and long-running playback

**Important:** The playback bridge is now integrated in code, but actual Telegram Voice Chat playback is not yet confirmed. A group Voice Chat must already be active, the assistant must be allowed to join/speak, and a valid accessible stream URL is required. Do not treat an accepted command as proof that media is audible.

## Commands
- `/play https://...` — audio playback
- `/vplay https://...` — audio/video playback
- `/pause`, `/resume`, `/stop` — control the current call
- `/channels` — Malayalam-language catalogue

## Railway variables
Set these in Railway Variables, never in Git:
- `BOT_TOKEN` — required for Telegram bot commands
- `API_ID` and `API_HASH` — Telegram application credentials
- `ASSISTANT_SESSION` — authorized assistant account session string
- `PORT` (default 8080)
- `BRIDGE_PORT` (default 8090; local bridge only)
- `DATA_DIR` (default `/data`)

The assistant session string is a secret. Never share it in chat or commit it to GitHub. Run exactly one Railway replica for a given bot token and assistant session.

## Build
Docker builds the C++ service and installs the Python bridge dependencies, FFmpeg and the NTgCalls-backed PyTgCalls package.

For local C++ development:
```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

The service listens on `0.0.0.0:$PORT` and serves `GET /health`.

## Safety and stream rights
Only add Malayalam-language channels and streams you are authorized to access and redistribute. A channel name does not imply that a working or licensed stream URL is available.
