# VYOM-STREAM architecture

## Runtime layers
1. Telegram control plane: commands, group permissions, status.
2. Single assistant session: one authorized assistant identity for the target group call.
3. Call/stream engine: join/leave Voice Chats, publish audio/video, pause/resume, and recover from source failures.
4. Source adapters: YouTube resolver and direct HTTP/HLS stream input.
5. Channel catalogue: built-in Malayalam channels and user-added Malayalam channels.
6. Persistence: per-chat settings, channel definitions, and playback state stored outside the ephemeral container filesystem.
7. Railway runtime: Docker deployment, health endpoint, logs, and restart recovery.

## Telegram transport decision
NTgCalls is a native C++ media library using WebRTC and supports Telegram group calls. It does not remove the need for an MTProto control-plane bridge: the application must authenticate the assistant, obtain call connection data, and coordinate joining before media can flow. The project will remain C++20; no Python player/helper is being silently introduced.

The current Telegram module only detects whether the required credentials are configured. It does not authenticate or join a call. See [TELEGRAM_CONNECTION.md](TELEGRAM_CONNECTION.md).

## Quality and performance
- Prefer source-native quality and avoid unnecessary transcoding.
- If call transport requires transcoding, make codec and bitrate selection explicit.
- Use bounded queues and asynchronous I/O for source buffering.
- Reconnect on transient failures without duplicating playback.
- Expose process health separately from Telegram connectivity.

## Persistence
Railway containers are ephemeral. Production settings need an attached persistent volume or external database. DATA_DIR is currently a configuration placeholder; persistence is not implemented.

## Security
- Never log bot tokens, API hashes, assistant sessions, or private stream URLs.
- Restrict control commands to authorized group admins/owners.
- Validate custom URLs and reject unsupported schemes.
- Keep built-in and custom channel catalogues Malayalam-only.
- Only use streams the operator is authorized to access and redistribute.

## Milestones
- [x] C++20 build and Railway Docker foundation
- [x] Environment configuration and health endpoint
- [x] Malayalam channel catalogue seed
- [x] Telegram credential readiness and truthful status reporting
- [ ] MTProto authentication for the single assistant
- [ ] NTgCalls integration and Voice Chat join/publish/leave
- [ ] Telegram command/control layer
- [ ] YouTube and direct-stream adapters
- [ ] Persistent settings and custom channel management
- [ ] Playback controls, queue, recovery, integration tests
