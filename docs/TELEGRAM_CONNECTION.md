# Telegram connection and command listener

## Bot API commands
The C++ service uses Telegram Bot API long polling when `BOT_TOKEN` is configured. It currently responds to:
- `/start`
- `/help`
- `/ping`
- `/channels` and `/stations`
- `/play` and `/vplay` with an honest media-transport-pending status

The listener uses long polling, so no public webhook URL is required. If the bot is already configured with a webhook by another service, remove that webhook before using polling. Only one polling process should use a bot token at a time.

## Railway variables
- `BOT_TOKEN`: BotFather token for bot-side commands.
- `API_ID` and `API_HASH`: Telegram application credentials.
- `ASSISTANT_SESSION`: authorized assistant account session string. Treat it as a password.

Never put real credentials in GitHub, logs, screenshots, or support messages. Add them only to Railway Variables.

## Status endpoint
`GET /health` returns process health and a Telegram status object. A healthy HTTP process does not mean the assistant has joined a Voice Chat.

## Native call transport
The project remains C++20. NTgCalls is a native C++ WebRTC media library for Telegram calls, but it still needs an MTProto control-plane integration to authenticate the assistant and obtain/join group-call connection data. This is not implemented yet. Do not report playback success until Telegram confirms the call connection and media publishing.

Reference: https://github.com/pytgcalls/ntgcalls
