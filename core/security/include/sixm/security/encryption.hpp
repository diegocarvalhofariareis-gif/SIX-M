#pragma once

#include <sixm/exports.h>
#include <sixm/types.hpp>
#include <sixm/shared.hpp>
#include <sixm/result.hpp>
#include <string>
#include <string_view>
#include <vector>
#include <array>
#include <memory>
#include <openssl/evp.h>
#include <openssl/rand.h>
#include <openssl/kdf.h>
#include <openssl/aead.h>

namespace sixm::security {

// -----------------------------------------------------------------------------
// Encryption Utilities (TLS 1.3, AEAD, Key Derivation)
// -----------------------------------------------------------------------------

// AEAD Algorithms
enum class AeadAlgorithm : uint8 {
    AES_256_GCM     = 1, // Hardware accelerated, standard
    CHACHA20_POLY1305 = 2, // Software friendly, constant-time
    AES_128_GCM     = 3, // Lower security, faster
};

// Key Sizes
constexpr size_t AES_256_KEY_SIZE = 32;
constexpr size_t AES_128_KEY_SIZE = 16;
constexpr size_t CHACHA20_KEY_SIZE = 32;
constexpr size_t NONCE_SIZE = 12; // 96-bit for GCM/ChaCha20
constexpr size_t TAG_SIZE = 16;

// -----------------------------------------------------------------------------
// Symmetric Encryption (AEAD)
// -----------------------------------------------------------------------------
class SIXM_SHARED_API AeadCipher {
    AeadAlgorithm algorithm_;
    std::vector<uint8> key_;

public:
    AeadCipher(AeadAlgorithm alg, std::string_view key) noexcept;
    ~AeadCipher() { std::fill(key_.begin(), key_.end(), 0); }

    // Encrypt with random nonce
    [[nodiscard]] Result<std::vector<uint8>> Encrypt(
        std::string_view plaintext,
        std::string_view aad = "") const noexcept;

    // Encrypt with explicit nonce
    [[nodiscard]] Result<std::vector<uint8>> Encrypt(
        std::string_view plaintext,
        std::string_view nonce,
        std::string_view aad = "") const noexcept;

    // Decrypt (nonce is prepended to ciphertext if not provided)
    [[nodiscard]] Result<std::vector<uint8>> Decrypt(
        std::string_view ciphertext,
        std::string_view aad = "") const noexcept;

    // Decrypt with explicit nonce
    [[nodiscard]] Result<std::vector<uint8>> Decrypt(
        std::string_view ciphertext,
        std::string_view nonce,
        std::string_view aad = "") const noexcept;

    [[nodiscard]] AeadAlgorithm Algorithm() const noexcept { return algorithm_; }
    [[nodiscard]] size_t KeySize() const noexcept { return key_.size(); }
    [[nodiscard]] size_t NonceSize() const noexcept { return NONCE_SIZE; }
    [[nodiscard]] size_t TagSize() const noexcept { return TAG_SIZE; }
};

// -----------------------------------------------------------------------------
// Key Derivation (HKDF, PBKDF2, Argon2)
// -----------------------------------------------------------------------------
namespace kdf {

// HKDF-SHA256 (RFC 5869)
[[nodiscard]] SIXM_SHARED_API Result<std::vector<uint8>> HkdfSha256(
    std::string_view ikm,        // Input key material
    std::string_view salt,       // Optional salt
    std::string_view info,       // Optional context info
    size_t length) noexcept;     // Output length

// PBKDF2-SHA256 (for password-based)
[[nodiscard]] SIXM_SHARED_API Result<std::vector<uint8>> Pbkdf2Sha256(
    std::string_view password,
    std::string_view salt,
    uint32 iterations,
    size_t length) noexcept;

// Argon2id (memory-hard, for password storage)
[[nodiscard]] SIXM_SHARED_API Result<std::vector<uint8>> Argon2id(
    std::string_view password,
    std::string_view salt,
    uint32 time_cost,      // Iterations
    uint32 memory_cost,    // KiB
    uint32 parallelism,
    size_t length) noexcept;

} // namespace kdf

// -----------------------------------------------------------------------------
// TLS 1.3 Session (Simplified wrapper)
// -----------------------------------------------------------------------------
class SIXM_SHARED_API TlsSession {
    // Wraps OpenSSL SSL_CTX / SSL
    void* ssl_ctx_ = nullptr;
    void* ssl_ = nullptr;
    bool is_server_ = false;

public:
    TlsSession() = default;
    ~TlsSession();

    // Initialize as server
    [[nodiscard]] Result<void> InitServer(std::string_view cert_pem,
                                           std::string_view key_pem,
                                           std::string_view ca_pem = "") noexcept;

    // Initialize as client
    [[nodiscard]] Result<void> InitClient(std::string_view ca_pem = "",
                                           std::string_view cert_pem = "",
                                           std::string_view key_pem = "") noexcept;

    // Perform handshake
    [[nodiscard]] Result<void> Handshake(int fd) noexcept;

    // Send/receive encrypted data
    [[nodiscard]] Result<size_t> Send(std::string_view data) noexcept;
    [[nodiscard]] Result<size_t> Recv(std::vector<uint8>& buffer) noexcept;

    // Get peer certificate info
    [[nodiscard]] Result<std::string> GetPeerCertSubject() const noexcept;
    [[nodiscard]] Result<std::string> GetPeerCertFingerprint() const noexcept;

    // Check if handshake complete
    [[nodiscard]] bool IsHandshakeComplete() const noexcept;

    // Shutdown
    void Shutdown() noexcept;
};

// -----------------------------------------------------------------------------
// DTLS (UDP) - For Game Traffic
// -----------------------------------------------------------------------------
class SIXM_SHARED_API DtlsSession {
    // Similar to TlsSession but for UDP
    void* ssl_ctx_ = nullptr;
    void* ssl_ = nullptr;
    bool is_server_ = false;

public:
    DtlsSession() = default;
    ~DtlsSession();

    [[nodiscard]] Result<void> InitServer(std::string_view cert_pem,
                                           std::string_view key_pem,
                                           std::string_view ca_pem = "") noexcept;

    [[nodiscard]] Result<void> InitClient(std::string_view ca_pem = "",
                                           std::string_view cert_pem = "",
                                           std::string_view key_pem = "") noexcept;

    // DTLS handshake (cookie exchange)
    [[nodiscard]] Result<void> Handshake(int fd, const sockaddr* addr, socklen_t addrlen) noexcept;

    // Send/receive
    [[nodiscard]] Result<size_t> SendTo(int fd, const sockaddr* addr, socklen_t addrlen,
                                         std::string_view data) noexcept;
    [[nodiscard]] Result<size_t> RecvFrom(int fd, sockaddr* addr, socklen_t* addrlen,
                                           std::vector<uint8>& buffer) noexcept;

    void Shutdown() noexcept;
};

// -----------------------------------------------------------------------------
// Secure Random
// -----------------------------------------------------------------------------
namespace random {

// Cryptographically secure random bytes
[[nodiscard]] SIXM_SHARED_API Result<std::vector<uint8>> Bytes(size_t count) noexcept;

// Fill buffer
[[nodiscard]] SIXM_SHARED_API Result<void> Fill(void* buffer, size_t size) noexcept;

// Random uint64
[[nodiscard]] uint64 Uint64() noexcept;

// Random uint32
[[nodiscard]] uint32 Uint32() noexcept;

// Random in range [min, max]
[[nodiscard]] uint64 Range(uint64 min, uint64 max) noexcept;

// Random string (alphanumeric)
[[nodiscard]] std::string Alphanumeric(size_t length) noexcept;

// Random hex string
[[nodiscard]] std::string Hex(size_t bytes) noexcept;

} // namespace random

// -----------------------------------------------------------------------------
// Secure Memory (Zero on free)
// -----------------------------------------------------------------------------
class SIXM_SHARED_API SecureBuffer {
    std::vector<uint8> data_;
    bool locked_ = false;

public:
    SecureBuffer() = default;
    explicit SecureBuffer(size_t size) : data_(size) {}
    SecureBuffer(std::string_view str) : data_(str.begin(), str.end()) {}

    ~SecureBuffer() { Clear(); }

    SecureBuffer(const SecureBuffer&) = delete;
    SecureBuffer& operator=(const SecureBuffer&) = delete;
    SecureBuffer(SecureBuffer&& other) noexcept = default;
    SecureBuffer& operator=(SecureBuffer&& other) noexcept = default;

    [[nodiscard]] uint8* Data() noexcept { return data_.data(); }
    [[nodiscard]] const uint8* Data() const noexcept { return data_.data(); }
    [[nodiscard]] size_t Size() const noexcept { return data_.size(); }
    [[nodiscard]] std::string_view AsStringView() const noexcept {
        return std::string_view(reinterpret_cast<const char*>(data_.data()), data_.size());
    }

    void Resize(size_t size) { data_.resize(size); }
    void Clear() noexcept {
        if (!data_.empty()) {
            std::fill(data_.begin(), data_.end(), 0);
            data_.clear();
        }
    }

    // Prevent swapping to disk
    void Lock() noexcept;
    void Unlock() noexcept;
};

// -----------------------------------------------------------------------------
// Password Hashing (Storage)
// -----------------------------------------------------------------------------
namespace password {

// Hash password (uses Argon2id)
[[nodiscard]] SIXM_SHARED_API Result<std::string> Hash(std::string_view password) noexcept;

// Verify password against hash
[[nodiscard]] SIXM_SHARED_API bool Verify(std::string_view password, std::string_view hash) noexcept;

// Check if hash needs rehash (algorithm/params updated)
[[nodiscard]] bool NeedsRehash(std::string_view hash) noexcept;

} // namespace password

// -----------------------------------------------------------------------------
// Token/JWT (for Auth)
// -----------------------------------------------------------------------------
namespace token {

struct Claims {
    std::string issuer;
    std::string subject;
    std::string audience;
    int64 issued_at = 0;
    int64 expires_at = 0;
    int64 not_before = 0;
    std::string jwt_id;
    std::unordered_map<std::string, std::string> custom;
};

// Create JWT (HS256)
[[nodiscard]] SIXM_SHARED_API Result<std::string> CreateJwt(
    const Claims& claims, std::string_view secret) noexcept;

// Verify JWT
[[nodiscard]] SIXM_SHARED_API Result<Claims> VerifyJwt(
    std::string_view token, std::string_view secret) noexcept;

// Parse JWT without verification (for inspection)
[[nodiscard]] Result<Claims> ParseJwt(std::string_view token) noexcept;

} // namespace token

} // namespace sixm::security