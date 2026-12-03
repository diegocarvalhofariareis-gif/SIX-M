# SixM Security Policy

## 🔒 Supported Versions

| Version | Supported          |
| ------- | ------------------ |
| 0.1.x   | ✅ Security updates |
| < 0.1.0 | ❌ Not supported   |

**Note**: SixM is in early development (pre-1.0). Security updates are provided for the latest minor version only.

---

## 🛡️ Reporting a Vulnerability

**Please do NOT report security vulnerabilities via public GitHub issues.**

Instead, report them privately via:

### 📧 Email (Preferred)
**security@sixm.dev**

Include:
- Description of the vulnerability
- Steps to reproduce
- Potential impact
- Suggested fix (if any)
- Your contact info for follow-up

### 🔐 PGP Encryption (Optional)
For sensitive reports, encrypt with our PGP key:

```
-----BEGIN PGP PUBLIC KEY BLOCK-----
[Key available at https://sixm.dev/security/pgp-key.asc]
-----END PGP PUBLIC KEY BLOCK-----
```

---

## ⏱️ Response Timeline

| Phase | Timeline |
|-------|----------|
| Acknowledgment | 48 hours |
| Initial Assessment | 7 days |
| Fix Development | 30 days (critical), 90 days (high) |
| Release | Within 7 days of fix |
| Disclosure | 30 days after fix release |

We aim to be transparent and will credit reporters (unless anonymity requested).

---

## 🔐 Security Architecture

SixM implements defense-in-depth:

### Network Security
- **TLS 1.3** for all client-server communication
- **DTLS 1.3** for game traffic (UDP)
- **Ed25519** signatures for resource packages
- **HMAC-SHA256** for packet integrity
- **Rate limiting** on all endpoints

### Script Sandboxing
- **Lua/JS**: Instruction counting, memory limits, CPU time limits
- **Permissions**: Granular (FS, Network, System, Debug, Resources, Game)
- **Blocked APIs**: `io`, `os`, `debug`, `package`, `load`, `ffi`, `socket`
- **Native Calls**: Whitelist/blacklist per resource

### Anti-Cheat (Multi-Layered)
1. **Memory Scanner**: YARA-like signature scanning
2. **Heuristic Detection**: Speed hack, teleport, aimbot, wallhack
3. **Integrity Checks**: Code/data section verification
4. **Network Anomalies**: Packet rate, invalid packets, timing
5. **Sandbox Violations**: Escaped API calls, privilege escalation

### Resource Security
- **Ed25519 Signatures**: All `.sixm` packages signed by publisher
- **Trusted Publishers**: Curated list, community voting
- **Package Verification**: Mandatory on load, cache with validation
- **Dependency Pinning**: Version constraints in manifest

### Data Protection
- **Argon2id**: Password hashing (memory-hard)
- **AES-256-GCM / ChaCha20-Poly1305**: Data encryption
- **HKDF-SHA256**: Key derivation
- **Secure Memory**: mlock/VirtualLock for secrets
- **Minidumps**: No sensitive data in crash reports

---

## 🛠️ Secure Development Practices

### Code Review Requirements
- All PRs require security review for:
  - Network-facing code
  - Sandbox boundaries
  - Cryptographic operations
  - Memory management
  - Deserialization/parsing

### Dependency Management
- **vcpkg** with pinned baselines
- **SBOM** (Software Bill of Materials) generated per release
- **Dependabot** alerts for vulnerabilities
- **License compliance** checking

### Static Analysis
- `clang-tidy` (C++): All checks enabled
- `stylua` + `luacheck` (Lua)
- `eslint` + `typescript-eslint` (TS/JS)
- `cppcheck` (additional C++ checks)

### Fuzzing (Planned)
- `libFuzzer` for parsers (JSON, Protobuf, Lua bytecode)
- `AFL++` for network protocol handlers

---

## 🚨 Incident Response

### Severity Levels

| Level | Criteria | Example |
|-------|----------|---------|
| **Critical** | RCE, unauthenticated auth bypass, mass data exposure | Remote code execution via packet |
| **High** | Auth bypass, privilege escalation, significant data leak | Admin command injection |
| **Medium** | Info disclosure, DoS, logic bypass | Player coordinate leak |
| **Low** | Minor info leak, non-exploitable | Version disclosure |

### Response Process

1. **Triage** (Security team): Confirm, classify, assign
2. **Containment**: Mitigation, disable affected feature if needed
3. **Investigation**: Root cause, impact assessment
4. **Fix**: Develop, test, review
5. **Release**: Patch version, update changelog
6. **Disclosure**: Security advisory, credit reporter
7. **Post-mortem**: Process improvement

---

## 🏆 Bug Bounty (Planned)

| Severity | Reward (USD) |
|----------|--------------|
| Critical | $1,000 - $5,000 |
| High | $500 - $1,000 |
| Medium | $100 - $500 |
| Low | $50 - $100 |

**Rules:**
- First reporter gets reward
- No DoS, social engineering, physical attacks
- Test on local/staging only
- Follow responsible disclosure

---

## 📋 Security Checklist for Contributors

Before submitting PR:
- [ ] No hardcoded secrets/keys
- [ ] Input validation on all external data
- [ ] Proper error handling (no info leaks)
- [ ] Memory safety (bounds checks, RAII)
- [ ] Cryptographic operations use vetted libs
- [ ] Sandbox permissions documented
- [ ] Tests for security-relevant code
- [ ] Documentation updated

---

## 📞 Contact

| Channel | Purpose |
|---------|---------|
| security@sixm.dev | Vulnerability reports |
| dev@sixm.dev | General security questions |
| Discord #security | Community discussion |

---

## 📜 Legal

This policy does not create legal obligations. SixM is provided "AS IS" under the MIT License. Security is a best-effort community endeavor.

**Last Updated**: 2024-12-XX
**Version**: 1.0