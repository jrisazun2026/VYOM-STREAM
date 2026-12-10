# Telegram connection core

This milestone adds safe credential detection and a truthful connection status.
It does **not** yet authenticate a Telegram account or join a Voice Chat.

## Railway variables

- `BOT_TOKEN`: BotFather token for bot-side commands.
- `API_ID` and `API_HASH`: Telegram application credentials.
- `ASSISTANT_SESSION`: authorized assistant account session string. Treat it as a password.

Never put real credentials in GitHub, logs, screenshots, or support messages. Add them only to Railway Variables.

## Status endpoint

`GET /health` returns the process health and a Telegram status object:
- `credentials_missing`: one or more required variables are absent.
- `transport_pending`: all required variables exist, but the actual Telegram transport has not been linked.
- `connected` is always false in this milestone; credentials alone do not prove a live session.

## Native call transport decision

The project will keep its runtime C++20. NTgCalls is a native C++ WebRTC media library for Telegram calls, but it still needs an MTProto control-plane integration to obtain/join a group-call connection. The next implementation must pin a tested NTgCalls release, implement the MTProto bridge for the single assistant identity, then test join/publish/leave against a real test group. Do not report success until Telegram confirms the call connection.

Reference: https://github.com/pytgcalls/ntgcalls
