# SixM Changelog

All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

---

## [0.1.0] - 2024-12-XX - Initial Release

### 🎉 Added - Core Infrastructure

#### Build System
- CMake 3.25+ build system with Ninja generator
- vcpkg dependency management with manifest (vcpkg.json)
- Multi-config support (Debug, Release, RelWithDebInfo, MinSizeRel)
- CPack packaging (ZIP, NSIS installer)
- Cross-platform support (Windows primary, Linux/macOS planned)

#### Core Library (`sixm_shared`)
- **Types**: Strongly-typed primitives, Vector3/4, Quaternion, Matrix4x4, Color, Bounds, Rect
- **GUID/UUID**: RFC 4122 compliant with v4 (random) and v5 (namespace) generation
- **Hashing**: Jenkins, RAGE (32/64-bit), FNV-1a, xxHash64, compile-time hashing
- **Time**: High-resolution clocks (RealTime, Steady, Game), Timer, FrameTimer, RateLimiter
- **Logging**: spdlog-based with categories, levels, async, file rotation
- **Config**: TOML-like structured config with dot-notation paths, hot-reload, convars
- **Filesystem**: Cross-platform paths, VFS (sixm:/, citizen:/), archive support
- **Memory**: Linear/Pool allocators, RefCounted/RefPtr/UniquePtr, aligned alloc, pattern scanning
- **Strings**: Case-insensitive ops, trimming, splitting, joining, parsing, formatting, glob/regex
- **JSON**: RapidJSON wrapper with type-safe API, schema validation
- **Protobuf**: Serialization, delta compression, reflection helpers, network message base

#### Lua Runtime (`sixm_lua`)
- **Lua 5.4** with custom allocator (memory limits, tracking)
- **six.lua** standard library (Promise, Events, Exports, Utils, Vector3/4, Citizen API)
- **Natives System**: Hash-based registration, type-safe args/returns, 50+ built-ins
- **Event System**: AddEventHandler/TriggerEvent/TriggerServerEvent, net events
- **Promise/Async**: ES6-style Promise, Citizen.Await, coroutines, timers
- **Resource System**: sixmanifest.lua, load/start/stop/restart, exports, NUI
- **Export System**: exports['resource'].function(), server/client RPC
- **Debug**: Breakpoints, watches, stack traces, profiling, REPL console

#### JavaScript/TypeScript Runtime (`sixm_js`)
- **QuickJS** (ES2024+, modules, BigInt, Proxy, TypedArrays)
- **six.ts** standard library (Promise, Events, Exports, Utils, Vector3/4, Citizen API)
- **Module System**: ES modules with custom loader
- **TypeScript**: Native execution, no build step required

#### Networking (`sixm_networking`)
- **ENet** reliable UDP with compression, encryption (DTLS 1.3)
- **OneSync v2**: 128+ players, entity ownership, proximity culling
- **State Bags**: Replicated key-value with scopes (Global/Proximity/Team/ServerOnly)
- **Entity Sync**: Transform, velocity, ownership transfer, delta compression
- **RPC/Events**: Protobuf-typed, rate limiting, batching
- **Voice**: Opus codec, proximity/radio/phone channels
- **Message IDs**: 500+ typed message definitions

#### Streaming (`sixm_streaming`)
- **RAGE 9 Formats**: .yft2, .ydr2, .ytd2, .ymt2, .ymap2, .ytyp2, .ynv2, .rpf2
- **Asset Cache**: LRU with streaming priority, pinning, stats
- **Streaming Manager**: Async requests, preloading, cancellation
- **Package Format**: .sixm signed packages with manifests

#### Security (`sixm_security`)
- **Anti-Cheat**: Memory scanner (YARA-like), heuristic (speed/teleport/aimbot/wallhack), integrity checker, network anomaly detection, sandbox violation detection
- **Sandbox**: Granular permissions (FS, Network, System, Debug, Resources, Game), instruction counting, memory/CPU limits
- **Signatures**: Ed25519 (keys, signing, verification), HMAC-SHA256 for packets
- **Encryption**: AES-256-GCM, ChaCha20-Poly1305, HKDF/PBKDF2/Argon2id KDF, TLS 1.3/DTLS, JWT
- **Anti-Tamper**: Integrity checking, secure memory, obfuscation

#### Client (`sixm_client`)
- Game hook (DirectX 12, RAGE 9)
- Renderer integration
- Input system (keyboard, mouse, gamepad)
- Audio (OpenAL, 3D positional)
- NUI (CEF/WebView2) with callbacks
- Overlay (FPS, net stats, debug)
- Crash handler (minidumps, reports)

#### Server (`sixm_server`)
- 50Hz game loop
- SQLite/MySQL/PostgreSQL abstraction
- Admin system (commands, bans, spectate, teleport, noclip)
- Resource manager (load/start/stop/restart, deps)
- Player manager (connect/disconnect, sync)
- Console (colored, history, completion)
- RCON (password, commands, auth)
- Metrics (Prometheus exposition)

#### Launcher (`sixm_launcher`)
- Game detection (Steam, Epic, Rockstar)
- Auto-updater (stable/beta/dev channels)
- Server browser (master server, filters, favorites, ping)
- Profile manager (client/server configs)
- Settings persistence
- Crash reporter (minidumps, auto-submit)

#### Build Tools
- **Asset Compiler**: Compile .yft2/.ydr2/.ytd2/.ymt2 from source
- **Resource Validator**: Validates sixmanifest.lua/.json
- **Dev Server**: Hot-reload for resources

---

### 🛡️ Security
- Ed25519 signatures for all resource packages
- HMAC-SHA256 for network packets
- TLS 1.3 for all client-server communication
- Argon2id for password hashing
- Sandbox with instruction counting for all scripts

---

### 📦 Resources (Examples)
- **spawnmanager**: Player spawn/respawn with configurable points
- **chat**: Chat system with channels, commands, emotes, whispers
- **mapmanager**: Map loading/streaming (planned)
- **sessionmanager**: Player session handling (planned)

---

### 🧪 Testing
- GoogleTest unit tests for core types, strings, JSON, GUID, hash
- Integration tests for networking, scripting, resources
- CI/CD with GitHub Actions (Windows, Linux planned)

---

### 📚 Documentation
- Comprehensive README.md (PT-BR)
- API Reference (planned)
- Architecture docs (planned)
- Migration guide FiveM → SixM (planned)
- Contributing guide
- Security policy

---

### 🔧 Tooling
- VS Code settings, tasks, launch configs
- EditorConfig for consistent style
- clang-format, stylua, prettier configs
- clang-tidy, luacheck, ESLint configs
- GitHub Actions CI/CD (build, test, package, nightly)
- Docker multi-stage build (runtime, dev)
- Docker Compose dev stack (server, client, DB, Redis, Prometheus, Grafana)

---

## [Unreleased] - Planned

### Planned for 0.2.0
- [ ] Full NUI/CEF integration with React/Vue support
- [ ] MySQL/PostgreSQL database drivers
- [ ] Voice chat (Opus, proximity/radio/phone)
- [ ] Anti-cheat kernel driver (Windows)
- [ ] Asset compiler (Blender → .yft2/.ydr2)
- [ ] Resource hot-reload without restart
- [ ] Map manager (IPL/MLO streaming)
- [ ] Session manager (persistence, reconnect)

### Planned for 0.3.0
- [ ] TypeScript language server protocol (LSP)
- [ ] Visual scripting (node-based)
- [ ] AI/Navigation mesh streaming
- [ ] Cross-platform (Linux server, macOS client)
- [ ] Plugin system (ASI-style)
- [ ] Mod.io integration

### Planned for 1.0.0
- [ ] Stable API (semver guarantee)
- [ ] Example gamemodes (RP, Racing, Deathmatch, Battle Royale)
- [ ] Hosting guides (Linux, Windows, Docker, Kubernetes)
- [ ] Migration tools (FiveM → SixM automated)
- [ ] Marketplace for resources
- [ ] Official hosting partners

---

## License

MIT License - see [LICENSE](LICENSE) for details.