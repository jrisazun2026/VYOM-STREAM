#!/usr/bin/env python3
"""Small MTProto control bridge; media transport is provided by native NTgCalls."""
import asyncio
import logging
import os

from aiohttp import web
from pyrogram import Client
from pytgcalls import PyTgCalls
from pytgcalls.types import AudioQuality, MediaStream, VideoQuality

logging.basicConfig(
    level=os.getenv("LOG_LEVEL", "INFO").upper(),
    format="%(asctime)s %(levelname)s [vyom-bridge] %(message)s",
)
log = logging.getLogger("vyom.bridge")

API_ID = int(os.getenv("API_ID", "0"))
API_HASH = os.getenv("API_HASH", "")
SESSION = os.getenv("ASSISTANT_SESSION", "")
BRIDGE_PORT = int(os.getenv("BRIDGE_PORT", "8090"))
calls = None

if not API_ID or not API_HASH or not SESSION:
    raise SystemExit(
        "API_ID, API_HASH and ASSISTANT_SESSION are required for the playback bridge."
    )


async def health(_request: web.Request) -> web.Response:
    return web.json_response({"ok": True, "service": "vyom-playback-bridge"})


async def play(request: web.Request) -> web.Response:
    data = await request.json()
    chat_id = int(data.get("chat_id", 0))
    source = str(data.get("source", "")).strip()
    video = bool(data.get("video", False))
    if not chat_id or not source:
        return web.json_response(
            {"ok": False, "error": "chat_id and source are required"}, status=400
        )
    if not (source.startswith("https://") or source.startswith("http://")):
        return web.json_response(
            {"ok": False, "error": "Use a direct HTTP(S) stream URL or YouTube URL"},
            status=400,
        )
    try:
        stream = MediaStream(
            source,
            audio_parameters=AudioQuality.HIGH,
            video_parameters=VideoQuality.FHD_1080p,
            video_flags=(
                MediaStream.Flags.AUTO_DETECT
                if video else MediaStream.Flags.IGNORE
            ),
            ytdlp_parameters="--format bestvideo*+bestaudio/best",
        )
        await calls.play(chat_id, stream)
        return web.json_response(
            {"ok": True, "message": "Playback request accepted"}
        )
    except Exception as exc:
        log.exception("Playback start failed for chat %s", chat_id)
        return web.json_response({"ok": False, "error": str(exc)}, status=502)


async def call_action(request: web.Request) -> web.Response:
    data = await request.json()
    chat_id = int(data.get("chat_id", 0))
    if not chat_id:
        return web.json_response(
            {"ok": False, "error": "chat_id is required"}, status=400
        )
    action = request.match_info["action"]
    try:
        if action == "stop":
            await calls.leave_call(chat_id)
        elif action == "pause":
            await calls.pause(chat_id)
        elif action == "resume":
            await calls.resume(chat_id)
        else:
            return web.json_response(
                {"ok": False, "error": "Unknown action"}, status=404
            )
        return web.json_response(
            {"ok": True, "message": action.capitalize() + " request accepted"}
        )
    except Exception as exc:
        log.exception("%s failed for chat %s", action, chat_id)
        return web.json_response({"ok": False, "error": str(exc)}, status=502)


async def main() -> None:
    global calls
    assistant = Client(
        "vyom_assistant",
        api_id=API_ID,
        api_hash=API_HASH,
        session_string=SESSION,
        in_memory=True,
    )
    # Construct PyTgCalls inside the running asyncio loop so native callbacks
    # are scheduled on the correct loop.
    calls = PyTgCalls(assistant)
    await calls.start()  # Also starts the Pyrogram MTProto client.
    log.info("Assistant authenticated; NTgCalls playback transport started")

    app = web.Application(client_max_size=1024 * 16)
    app.router.add_get("/health", health)
    app.router.add_post("/play", play)
    app.router.add_post("/{action:stop|pause|resume}", call_action)
    runner = web.AppRunner(app)
    await runner.setup()
    site = web.TCPSite(runner, "127.0.0.1", BRIDGE_PORT)
    await site.start()
    log.info("Local playback bridge listening on 127.0.0.1:%s", BRIDGE_PORT)
    try:
        await asyncio.Event().wait()
    finally:
        await runner.cleanup()
        await assistant.stop()


if __name__ == "__main__":
    asyncio.run(main())
