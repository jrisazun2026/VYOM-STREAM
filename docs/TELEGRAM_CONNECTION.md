# Telegram connection and playback bridge

## Architecture
- The C++20 service receives bot commands through Telegram Bot API long polling.
- A local-only Python bridge authenticates the single assistant account with Pyrogram and `ASSISTANT_SESSION`.
- PyTgCalls drives the native NTgCalls media engine for Telegram group Voice Chats.
- The bridge listens only on `127.0.0.1:8090`; it is not exposed publicly.
- C++ forwards playback actions to the local bridge over HTTP.

## Commands
- `/play https://...` — audio playback
- `/vplay https://...` — audio/video playback
- `/pause`, `/resume`, `/stop`
- `/channels`, `/stations` — Malayalam channel catalogue

A group Voice Chat must already be active. The assistant account needs permission to join and speak. The bot account and assistant account are separate: add both to the test group, and promote the assistant if the group's permissions require it. Test first in a private group with a stream URL you are authorized to use.

## Railway variables
- `BOT_TOKEN`: BotFather token for bot-side commands.
- `API_ID` and `API_HASH`: Telegram application credentials for the assistant.
- `ASSISTANT_SESSION`: authorized assistant account session string. Treat it as a password.
- `PORT`: HTTP health service port (default 8080).
- `BRIDGE_PORT`: local bridge port (default 8090).

Never put real credentials in GitHub, logs, screenshots, or support messages. Add them only to Railway Variables. Keep one Railway replica per bot token/session; duplicate polling or assistant sessions can conflict. If the bot token has a webhook configured, remove it before Bot API long polling.

## Status and troubleshooting
`GET /health` reports the C++ process health; it does not prove the assistant joined a call or media is audible. Check Railway logs for:
- `Assistant authenticated; NTgCalls playback transport started`
- `Local playback bridge listening`
- `Starting VYOM-STREAM Telegram Bot API listener`

If assistant authentication fails, verify API_ID/API_HASH/session and regenerate the session securely if it has expired. If playback fails, confirm the Voice Chat is active, the assistant can speak, the source URL is reachable, and the stream is not geo/DRM restricted.

## Verification status
The bridge and command forwarding are implemented, but a successful live Voice Chat test is still required before claiming playback works.
