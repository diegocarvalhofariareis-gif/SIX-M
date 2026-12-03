# Contributing to SixM

> **Obrigado por considerar contribuir para o SixM!** 🎮
> Este documento guia você pelo processo de contribuição.

---

## 📋 Índice

- [Código de Conduta](#código-de-conduta)
- [Como Contribuir](#como-contribuir)
- [Configuração do Ambiente](#configuração-do-ambiente)
- [Padrões de Código](#padrões-de-código)
- [Processo de Pull Request](#processo-de-pull-request)
- [Relatando Bugs](#relatando-bugs)
- [Sugerindo Features](#sugerindo-features)
- [Testes](#testes)
- [Documentação](#documentação)

---

## 🤝 Código de Conduta

Este projeto segue o [Contributor Covenant](https://www.contributor-covenant.org/version/2/1/code_of_conduct/).
Ao participar, você concorda em manter um ambiente respeitoso e inclusivo.

**Resumo:**
- Seja respeitoso e inclusivo
- Aceite críticas construtivas
- Foque no que é melhor para a comunidade
- Mostre empatia com outros contribuidores

---

## 🛠️ Como Contribuir

### 1. Fork & Clone

```bash
# Fork no GitHub, depois clone seu fork
git clone https://github.com/SEU-USUARIO/SixM.git
cd SixM

# Adicione upstream
git remote add upstream https://github.com/sixm-project/SixM.git
```

### 2. Crie uma Branch

```bash
# Use nomes descritivos
git checkout -b feature/sistema-de-inventario
git checkout -b fix/crash-no-spawn
git checkout -b docs/atualizar-readme
```

### 3. Faça as Mudanças

- Escreva código limpo e testado
- Adicione testes para novas funcionalidades
- Atualize documentação se necessário
- Siga os padrões de código (veja abaixo)

### 4. Commit & Push

```bash
# Commits atômicos com mensagens claras
git add .
git commit -m "feat: adiciona sistema de inventário básico

- Adiciona Item, Inventory e Slot classes
- Implementa add/remove/stack logic
- Adiciona testes unitários para Inventory
- Atualiza docs/API_REFERENCE.md"

git push origin feature/sistema-de-inventario
```

### 5. Abra Pull Request

- Preencha o template de PR
- Link para issues relacionadas
- Aguarde review

---

## ⚙️ Configuração do Ambiente

### Pré-requisitos

| Ferramenta | Versão Mínima | Instalação |
|------------|---------------|------------|
| Visual Studio 2022 | 17.8+ | [Download](https://visualstudio.microsoft.com/) |
| CMake | 3.25+ | `winget install Kitware.CMake` |
| Ninja | 1.11+ | `winget install Ninja` |
| vcpkg | Latest | `git clone https://github.com/microsoft/vcpkg` |
| Python | 3.11+ | `winget install Python.Python.3.11` |
| Node.js | 20 LTS | `winget install OpenJS.NodeJS.LTS` |

### Setup Rápido

```powershell
# 1. Instale vcpkg
git clone https://github.com/microsoft/vcpkg.git C:\vcpkg
cd C:\vcpkg
.\bootstrap-vcpkg.bat
.\vcpkg integrate install

# 2. Instale dependências
.\vcpkg install lua openssl enet protobuf rapidjson spdlog fmt zlib gtest:x64-windows

# 3. Configure e compile
cmake -B build -G "Ninja" -DCMAKE_BUILD_TYPE=Release -DSIXM_BUILD_CLIENT=ON -DSIXM_BUILD_SERVER=ON -DSIXM_BUILD_TOOLS=ON -DSIXM_BUILD_TESTS=ON -DCMAKE_TOOLCHAIN_FILE=C:/vcpkg/scripts/buildsystems/vcpkg.cmake
cmake --build build --config Release --parallel
```

### VS Code (Recomendado)

Extensões recomendadas (instalam automaticamente via `.vscode/extensions.json`):
- C/C++ (ms-vscode.cpptools)
- CMake Tools (ms-vscode.cmake-tools)
- Lua (sumneko.lua)
- Prettier (esbenp.prettier-vscode)
- ESLint (dbaeumer.vscode-eslint)
- Python (ms-python.python)

---

## 📝 Padrões de Código

### C++ (C++23)

```cpp
// Nomes: PascalCase para classes, camelCase para funções/variáveis
class InventoryManager {
    std::vector<Item> items_;
public:
    void addItem(const Item& item);  // snake_case para métodos
    bool hasItem(ItemId id) const;
    size_t getItemCount() const noexcept;
}

// Includes: std primeiro, depois projeto, depois third-party
#include <vector>
#include <string>
#include <sixm/types.hpp>
#include <sixm/guid.hpp>
#include <rapidjson/document.h>

// Use constexpr sempre que possível
constexpr size_t MAX_INVENTORY_SLOTS = 64;

// Prefira Result<T> para erros
Result<void> addItem(const Item& item) noexcept;

// RAII sempre
class ScopedLock {
    std::mutex& mtx_;
public:
    explicit ScopedLock(std::mutex& m) : mtx_(m) { mtx_.lock(); }
    ~ScopedLock() { mtx_.unlock(); }
};
```

### Lua (5.4)

```lua
-- Nomes: snake_case para variáveis/funções
local function get_player_inventory(player_id)
    -- Validação early return
    if not player_id then return nil end

    -- Use variáveis locais
    local inventory = InventoryManager.get(player_id)
    return inventory
end

-- Prefira funções locais
local function calculate_weight(items)
    local total = 0
    for _, item in ipairs(items) do
        total = total + item.weight
    end
    return total
end

-- Documente funções públicas
---@param player_id number
---@return Inventory|nil
function GetPlayerInventory(player_id)
    -- implementação
end
```

### TypeScript (ES2024)

```typescript
// Strict mode sempre
"use strict";

// Interfaces para tipos públicos
interface InventoryItem {
    id: string;
    name: string;
    weight: number;
    stackable: boolean;
    maxStack: number;
}

// Tipos explícitos em funções públicas
function addItem(inventory: Inventory, item: InventoryItem): Result<void> {
    // Early return para validação
    if (!inventory || !item) {
        return Err(ErrorCode.InvalidArgument);
    }

    // Imutabilidade quando possível
    const newItems = [...inventory.items, item];
    return Ok({ ...inventory, items: newItems });
}

// Async/await para operações assíncronas
async function saveInventory(playerId: string, inventory: Inventory): Promise<Result<void>> {
    try {
        await db.inventories.update(playerId, inventory);
        return Ok();
    } catch (error) {
        return Err(ErrorCode.DatabaseError);
    }
}
```

### Commits (Conventional Commits)

```
<type>[optional scope]: <description>

[optional body]

[optional footer(s)]
```

**Tipos:**
- `feat`: Nova funcionalidade
- `fix`: Correção de bug
- `docs`: Documentação
- `style`: Formatação (sem mudança de lógica)
- `refactor`: Refatoração (sem mudança de comportamento)
- `perf`: Performance
- `test`: Testes
- `chore`: Build, deps, tooling
- `ci`: CI/CD

**Exemplos:**
```
feat(inventory): adiciona sistema de stack de itens

fix(spawn): corrige crash quando player spawn sem model

docs(api): atualiza referência da API de State Bags

refactor(network): simplifica serialização de pacotes

test(inventory): adiciona testes para merge de stacks

chore(deps): atualiza vcpkg packages para latest
```

---

## 🔄 Processo de Pull Request

### Checklist do PR

- [ ] Branch atualizada com `upstream/main`
- [ ] Commits seguem Conventional Commits
- [ ] Testes passam (`ctest --output-on-failure`)
- [ ] Lint passa (`clang-tidy`, `stylua`, `eslint`)
- [ ] Formatação aplicada (`clang-format`, `stylua`, `prettier`)
- [ ] Testes novos/adicionados para mudanças
- [ ] Documentação atualizada
- [ ] CHANGELOG.md atualizado (se aplicável)
- [ ] Sem conflitos de merge

### Template de PR

```markdown
## Descrição
Breve descrição das mudanças.

## Tipo de Mudança
- [ ] Bug fix
- [ ] Nova feature
- [ ] Breaking change
- [ ] Docs
- [ ] Refactor

## Testes
- [ ] Testes existentes passam
- [ ] Novos testes adicionados
- [ ] Testado manualmente

## Checklist
- [ ] Código segue padrões do projeto
- [ ] Lint passa
- [ ] Testes passam
- [ ] Documentação atualizada
```

### Review Process

1. **Automated Checks**: CI roda testes, lint, build
2. **Code Review**: Mínimo 1 aprovação de maintainer
3. **Merge**: Squash and merge após aprovação

---

## 🐛 Relatando Bugs

### Antes de Reportar

1. Verifique se já existe issue aberta
2. Tente reproduzir na versão mais recente
3. Colete logs e steps to reproduce

### Template de Bug

```markdown
**Descrição**
Descrição clara e concisa do bug.

**Passos para Reproduzir**
1. Vá para '...'
2. Clique em '...'
3. Veja o erro

**Comportamento Esperado**
O que deveria acontecer.

**Comportamento Atual**
O que acontece (com screenshots se possível).

**Ambiente**
- OS: Windows 10/11, Linux distro
- SixM Version: 0.1.0
- Build: Debug/Release
- Game: GTA VI (Steam/Epic/Rockstar)

**Logs**
```
Cole logs relevantes aqui
```

**Informações Adicionais**
Qualquer contexto extra.
```

---

## 💡 Sugerindo Features

### Template de Feature Request

```markdown
**Problema**
Descrição do problema que a feature resolve.

**Solução Proposta**
Descrição da feature desejada.

**Alternativas Consideradas**
Outras soluções que você considerou.

**Contexto Adicional**
Mockups, diagramas, referências.
```

---

## 🧪 Testes

### Rodando Testes

```bash
# Todos os testes
ctest --test-dir build --output-on-failure -C Release -j 8

# Testes específicos
ctest --test-dir build -R "inventory" --output-on-failure

# Com cobertura
cmake -B build -DCMAKE_BUILD_TYPE=Debug -DSIXM_ENABLE_COVERAGE=ON
cmake --build build --config Debug
ctest --test-dir build --output-on-failure
```

### Escrevendo Testes

```cpp
// tests/unit/test_inventory.cpp
#include <gtest/gtest.h>
#include <sixm/inventory.hpp>

TEST(InventoryTest, AddItemIncreasesCount) {
    Inventory inv;
    Item item("test_item", 1.0f);

    auto result = inv.addItem(item);

    ASSERT_TRUE(result.IsSuccess());
    EXPECT_EQ(inv.getItemCount(), 1);
}

TEST(InventoryTest, AddStackableItemMerges) {
    Inventory inv;
    Item item("coin", 0.1f, true, 100);

    inv.addItem(item);
    inv.addItem(item);

    EXPECT_EQ(inv.getItemCount(), 1);
    EXPECT_EQ(inv.getItem("coin").count, 2);
}
```

### Testes de Integração

```cpp
// tests/integration/test_network_sync.cpp
TEST(NetworkSyncTest, EntityPositionReplicates) {
    // Setup server/client mock
    // Spawn entity on server
    // Verify client receives position update
}
```

---

## 📚 Documentação

### Atualizando Docs

- `README.md` - Visão geral, quickstart
- `docs/API_REFERENCE.md` - Referência completa da API
- `docs/ARCHITECTURE.md` - Decisões arquiteturais
- `docs/MIGRATION.md` - Guia FiveM → SixM
- `docs/SPEC.md` - Especificação técnica

### Estilo de Docs

```markdown
# Título Principal

## Seção

### Subseção

**Negrito** para ênfase
*Itálico* para termos técnicos
`code` para código inline

```cpp
// Bloco de código com linguagem
void example() {}
```

> **Nota:** Use blockquotes para notas importantes.

| Tabela | Com | Alinhamento |
|--------|-----|-------------|
| Col 1  | Col 2 | Col 3 |
```

---

## 🏷️ Labels de Issues/PRs

| Label | Descrição |
|-------|-----------|
| `bug` | Bug confirmado |
| `feature` | Nova funcionalidade |
| `docs` | Documentação |
| `refactor` | Refatoração |
| `performance` | Otimização |
| `security` | Segurança |
| `good first issue` | Bom para iniciantes |
| `help wanted` | Precisa de ajuda |
| `blocked` | Bloqueado por outra issue |
| `wontfix` | Não será corrigido |
| `duplicate` | Duplicata |
| `invalid` | Inválido |

---

## 📞 Contato

- **Discord**: [discord.gg/sixm](https://discord.gg/sixm)
- **Email**: dev@sixm.dev
- **Security**: security@sixm.dev

---

> **Lembre-se:** Toda contribuição, por menor que seja, ajuda o projeto a crescer. Obrigado! 🙏