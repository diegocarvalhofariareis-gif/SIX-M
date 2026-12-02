# SixM — Framework Multiplayer para GTA VI

> **O sucessor espiritual do FiveM, construído do zero para a engine RAGE 9 do GTA VI.**

[![Build Status](https://img.shields.io/badge/build-passing-brightgreen)]()
[![License](https://img.shields.io/badge/license-MIT-blue)]()
[![Platform](https://img.shields.io/badge/platform-Windows%20%7C%20Linux-lightgrey)]()
[![Language](https://img.shields.io/badge/language-C%2B%2B23%2FLua%2FTypeScript-orange)]()

---

## 🎮 Sobre o SixM

O **SixM** é um framework multiplayer de código aberto para **Grand Theft Auto VI**, inspirado na arquitetura do **FiveM** (GTA V), mas completamente reescrito para aproveitar a nova engine **RAGE 9**, formatos de asset modernos, e as capacidades de hardware da próxima geração.

### Por que "SixM"?
- **Six** = 6 (GTA VI) + sucessor do FiveM
- **M** = Multiplayer / Modification
- Pronúncia: "Six-M" / "Sicks-M"

---

## ✨ Principais Recursos

### 🏗️ Arquitetura Moderna
| Componente | Tecnologia | Descrição |
|------------|------------|-----------|
| **Core** | C++23 | Engine nativa de alto desempenho, sem GC |
| **Scripting Lua** | Lua 5.4 | API compatível com FiveM (`citizen.lua` → `six.lua`) |
| **Scripting JS/TS** | QuickJS | TypeScript nativo, ES2024+, módulos ES |
| **Networking** | ENet + TLS 1.3 | UDP confiável, OneSync v2, State Bags |
| **Streaming** | Custom | Assets RAGE 9 (.yft2, .ydr2, .ytd2, .ymt2) |
| **Assets** | RPF2 + SIXM | Pacotes assinados, streaming priorizado |

### 🎯 OneSync v2 — Sincronização de Entidades
- **128+ jogadores** simultâneos (escalável)
- **State Bags** — Key-value replicado com escopo (Global, Proximity, Team, ServerOnly)
- **Ownership transfer** — Controle de entidades entre clientes/servidor
- **Entity culling** — Streaming por proximidade e LOD automático
- **Delta compression** — Apenas mudanças na rede

### 📦 Sistema de Recursos (SixM Packages)
```lua
-- sixmanifest.lua (equivalente ao fxmanifest.lua)
fx_version 'sixm'
game 'gta6'
lua_version '5.4'

client_scripts {
    'client/main.lua',
    'client/ui/*.lua'
}

server_scripts {
    'server/main.lua',
    'server/database/*.lua'
}

shared_scripts {
    'shared/utils.lua',
    'shared/config.lua'
}

files {
    'stream/vehicles/*.yft2',
    'stream/textures/*.ytd2',
    'ui/index.html',
    'ui/**/*'
}

exports {
    'getPlayerData',
    'setPlayerJob'
}

server_exports {
    'banPlayer',
    'giveItem'
}

dependencies {
    'sixm-core',
    'sixm-ui >= 2.0.0'
}
```

### 🔐 Segurança & Anti-Cheat
- **Assinatura Ed25519** em todos os pacotes de recursos
- **Sandbox Lua/JS** — APIs perigosas (`io`, `os`, `debug`) bloqueadas por padrão
- **Integridade de memória** — Verificação de hooks e injeção
- **Criptografia TLS 1.3** — Todo tráfego de rede criptografado
- **Rate limiting** — Proteção contra flood de eventos/RPCs

### 🎨 Scripting API (Compatível com FiveM)

```lua
-- Lua (six.lua)
local promise = Promise.new(function(resolve, reject)
    Citizen.Wait(1000)
    resolve("Olá, GTA VI!")
end)

promise:then(function(msg)
    print(msg)
    TriggerServerEvent('chat:message', msg)
end)

-- State Bags (OneSync v2)
local state = Entity(GlobalState).state
state:set('serverName', 'Meu Servidor RP', true) -- true = replicado
state:set('playerCount', 0)

-- TypeScript (nativo)
import { Citizen, Vector3, Promise } from 'sixm';

const pos = new Vector3(100.0, -200.0, 30.0);
await Citizen.Wait(500);
Citizen.Trace(`Posição: ${pos.x}, ${pos.y}, ${pos.z}`);
```

---

## 📁 Estrutura do Projeto

```
SixM/
├── core/
│   ├── shared/          # Tipos base, logging, config, FS, memory, JSON, protobuf
│   ├── scripting/
│   │   ├── lua/         # Runtime Lua 5.4 + six.lua stdlib
│   │   ├── js/          # Runtime QuickJS (JS/TS)
│   │   └── wasm/        # Futuro: WebAssembly para scripts portáveis
│   ├── networking/      # OneSync v2, State Bags, RPC, Voice
│   ├── streaming/       # Asset loader, cache, formatos RAGE 9
│   ├── security/        # Anti-cheat, sandbox, assinaturas
│   ├── client/          # Cliente (renderer, input, audio)
│   ├── server/          # Servidor (game loop, DB, admin)
│   └── launcher/        # Entry points, auto-update
├── resources/
│   ├── [system]/        # Recursos core (spawnmanager, chat, mapmanager)
│   └── standalone/      # Recursos de exemplo
├── build/
│   ├── cmake/           # Módulos CMake
│   ├── scripts/         # Scripts de build (embed_lua.py, etc.)
│   └── toolchains/      # Toolchains cross-compile
├── tools/
│   ├── asset-compiler/  # Compilador de assets (YDR2, YTD2, etc.)
│   ├── resource-validator/  # Validador de sixmanifest.lua
│   └── dev-server/      # Servidor de desenvolvimento hot-reload
├── tests/
│   ├── unit/
│   ├── integration/
│   └── e2e/
├── third_party/         # Dependências (Lua, QuickJS, ENet, OpenSSL, etc.)
└── docs/
    ├── SPEC.md          # Especificação técnica completa
    ├── ARCHITECTURE.md  # Documentação de arquitetura
    ├── API_REFERENCE.md # Referência da API Lua/JS
    └── MIGRATION.md     # Guia de migração FiveM → SixM
```

---

## 🚀 Como Compilar

### Pré-requisitos
- **CMake 3.25+**
- **C++23 Compiler** (MSVC 19.35+, GCC 13+, Clang 16+)
- **Python 3.8+** (scripts de build)
- **Git** (submódulos)
- **vcpkg** (opcional, para dependências de sistema)

### Windows (MSVC)
```powershell
# Clone com submódulos
git clone --recurse-submodules https://github.com/seu-usuario/SixM.git
cd SixM

# Configure
cmake -B build -G "Visual Studio 17 2022" -A x64 ^
      -DSIXM_BUILD_CLIENT=ON ^
      -DSIXM_BUILD_SERVER=ON ^
      -DSIXM_BUILD_TOOLS=ON

# Compile
cmake --build build --config Release --parallel
```

### Linux (GCC/Clang)
```bash
git clone --recurse-submodules https://github.com/seu-usuario/SixM.git
cd SixM

cmake -B build -G Ninja \
      -DCMAKE_BUILD_TYPE=Release \
      -DSIXM_BUILD_CLIENT=ON \
      -DSIXM_BUILD_SERVER=ON \
      -DSIXM_BUILD_TOOLS=ON \
      -DSIXM_USE_SYSTEM_DEPS=ON

cmake --build build --parallel
```

### Opções de Build
| Opção | Padrão | Descrição |
|-------|--------|-----------|
| `SIXM_BUILD_CLIENT` | ON | Compilar cliente |
| `SIXM_BUILD_SERVER` | ON | Compilar servidor |
| `SIXM_BUILD_TOOLS` | ON | Compilar ferramentas (asset-compiler, etc.) |
| `SIXM_BUILD_TESTS` | OFF | Compilar testes |
| `SIXM_USE_SYSTEM_DEPS` | OFF | Usar deps do sistema (vcpkg/apt) |
| `SIXM_ENABLE_ASAN` | OFF | AddressSanitizer |
| `SIXM_STATIC_RUNTIME` | OFF | CRT estático (Windows) |

---

## 🏃 Como Executar

### Servidor Dedicado
```bash
# Gerar configuração inicial
./build/bin/sixm-server --generate-config

# Editar server.cfg
nano server.cfg

# Iniciar
./build/bin/sixm-server +exec server.cfg
```

### Cliente (Desenvolvimento)
```bash
# O cliente precisa do GTA VI instalado
# Detecta automaticamente Steam/Epic/Rockstar
./build/bin/sixm-client --server localhost:30120
```

### Recursos de Exemplo
```bash
# Copiar recursos de exemplo
cp -r resources/standalone/* server-data/resources/

# Iniciar servidor com recursos
./build/bin/sixm-server +exec server.cfg +set resources "spawnmanager,chat,mapmanager,myresource"
```

---

## 🔧 Configuração do Servidor (`server.cfg`)

```cfg
# server.cfg - SixM Server Configuration

# Básicos
sv_hostname "Meu Servidor SixM RP"
sv_maxclients 128
sv_endpoint "0.0.0.0:30120"

# OneSync v2
onesync on
onesync_population true
onesync_infinity false

# Recursos
ensure sixm-core
ensure spawnmanager
ensure chat
ensure mapmanager
ensure myresource

# Segurança
sv_script_hook_allowed 0
sv_native_hook_allowed 0
sv_enforce_game_build 0

# Database (SQLite padrão, MySQL/PostgreSQL opcional)
sv_database "sqlite://data/server.db"

# Logging
sv_log_level "info"
sv_log_file "logs/server.log"

# Voice (Opus)
sv_voice_enabled true
sv_voice_quality 3

# Anti-cheat
sv_anticheat_enabled true
sv_anticheat_strict false

# Performance
sv_thread_pool_size 8
sv_tick_rate 50
```

---

## 📚 Documentação

| Documento | Descrição |
|-----------|-----------|
| [SPEC.md](docs/SPEC.md) | Especificação técnica completa (formatos, protocolos, APIs) |
| [ARCHITECTURE.md](docs/ARCHITECTURE.md) | Arquitetura do sistema, diagramas, decisões de design |
| [API_REFERENCE.md](docs/API_REFERENCE.md) | Referência completa da API Lua/JS/TypeScript |
| [MIGRATION.md](docs/MIGRATION.md) | Guia passo a passo: FiveM → SixM |
| [ASSET_FORMATS.md](docs/ASSET_FORMATS.md) | Detalhes dos formatos .yft2, .ydr2, .ytd2, .ymt2 |
| [NETWORK_PROTOCOL.md](docs/NETWORK_PROTOCOL.md) | Protocolo de rede, message IDs, serialização |

---

## 🤝 Contribuindo

1. **Fork** o repositório
2. Crie uma **branch** (`git checkout -b feature/minha-feature`)
3. **Commit** suas mudanças (`git commit -am 'Adiciona minha feature'`)
4. **Push** para a branch (`git push origin feature/minha-feature`)
5. Abra um **Pull Request**

### Padrões de Código
- **C++**: C++23, clang-format (config no repo), Google C++ Style Guide adaptado
- **Lua**: Lua 5.4, stylua, 4 espaços
- **TypeScript**: ES2024, ESLint + Prettier, strict mode
- **Commits**: Conventional Commits (`feat:`, `fix:`, `docs:`, `refactor:`)

### Issues & Discussões
- **Bugs**: Use template de bug report
- **Features**: Abra discussion primeiro
- **Segurança**: Reporte privadamente via `security@sixm.dev`

---

## 🗺️ Roadmap

### v0.1.0 — Foundation (Atual)
- [x] Core library (types, logging, config, FS)
- [x] Lua 5.4 runtime + six.lua stdlib
- [x] QuickJS runtime (JS/TS)
- [x] Networking base (ENet, packets, channels)
- [x] OneSync v2 skeleton (State Bags, Entity Sync)
- [x] Asset formats spec (.yft2, .ydr2, .ytd2, .ymt2)
- [x] CMake build system
- [ ] Resource system (load/start/stop)
- [ ] Basic client/server entry points

### v0.2.0 — Core Gameplay
- [ ] Spawn system (peds, vehicles, objects)
- [ ] Chat system
- [ ] Basic map manager
- [ ] Voice chat (Opus)
- [ ] Admin commands
- [ ] Resource hot-reload

### v0.3.0 — Advanced Features
- [ ] TypeScript compiler integration
- [ ] Web UI (CEF/WebView2) - NUI
- [ ] Database abstraction (SQLite/MySQL/PostgreSQL)
- [ ] Asset streaming (LOD, virtual texturing)
- [ ] Anti-cheat básico
- [ ] Server browser / Master list

### v0.4.0 — Production Ready
- [ ] Full anti-cheat suite
- [ ] Performance profiling tools
- [ ] Crash reporter / minidumps
- [ ] Auto-update (client/server)
- [ ] Plugin system (ASI-style)
- [ ] Documentation completa

### v1.0.0 — Launch
- [ ] Stable API
- [ ] Example resources (RP framework base, racing, deathmatch)
- [ ] Hosting guides (Linux, Windows, Docker)
- [ ] Migration tools FiveM → SixM

---

## ⚖️ Licença

**MIT License** — Veja [LICENSE](LICENSE) para detalhes.

> **Aviso Legal**: SixM é um projeto independente, não afiliado à Rockstar Games, Take-Two Interactive, ou CitizenFX Collective (FiveM). GTA VI é marca registrada da Rockstar Games. Este projeto é para fins educacionais e de pesquisa.

---

## 🙏 Créditos & Inspiração

- **FiveM / CitizenFX Collective** — Arquitetura de referência, API Lua
- **RedM** — Referência para RAGE engine
- **RAGE Multiplayer** — Inspiração para sincronização
- **alt:V** — TypeScript runtime reference
- **Comunidade GTA Modding** — Análise de formatos RAGE

---

## 📞 Contato & Comunidade

- **GitHub**: [github.com/seu-usuario/SixM](https://github.com/seu-usuario/SixM)
- **Discord**: [discord.gg/sixm](https://discord.gg/sixm)
- **Email**: dev@sixm.dev
- **Security**: security@sixm.dev

---

<div align="center">

**Feito com ❤️ para a comunidade de modding do GTA VI**

*"O futuro do multiplayer no GTA começa aqui."*

</div>