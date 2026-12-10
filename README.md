# VYOM-STREAM

**Malayalam-first Telegram Voice Chat streaming bot** — C++20.

## Agreed project direction
- Playback: Telegram group Voice Chats
- Sources: YouTube + direct stream URLs
- Quality: preserve the best quality supplied by the source
- One assistant account
- Deployment: Railway
- Built-in and custom catalogue: Malayalam-language channels only
- Settings must survive restarts and redeploys
- Work directly on the `main` branch

## Current status
The C++ service, environment configuration, Railway health endpoint, Malayalam-only channel catalogue, and Telegram credential-readiness check are in place.

**Important:** Telegram authentication and actual Voice Chat joining/media publishing are not implemented yet. The health endpoint will report `transport_pending` even when credentials are present. This is intentional: credentials do not prove that Telegram has accepted a session or joined a call.

## Build
Requirements: CMake 3.20+ and a C++20 compiler.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
./build/vyom-stream
```

The process listens on 0.0.0.0:$PORT (default 8080) and serves GET /health.

## Railway variables
Set these in Railway Variables, never in Git:
- `BOT_TOKEN`
- `API_ID`
- `API_HASH`
- `ASSISTANT_SESSION`
- `DATA_DIR` (default `/data`)

The assistant session string is a secret. Do not share it in chat or commit it to GitHub.

## Next technical milestone
Integrate a tested NTgCalls native C++ release with an MTProto control-plane bridge for the single assistant account. Then verify real join, media publish, leave, and reconnect behavior in a private test group before marking Telegram connected.

See [Telegram connection notes](docs/TELEGRAM_CONNECTION.md) and [architecture](docs/ARCHITECTURE.md).

Only add Malayalam-language channels and streams you are authorized to access and redistribute. A channel name does not imply that a working or licensed stream URL is available.
