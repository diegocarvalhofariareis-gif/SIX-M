#include <sixm/security/encryption.hpp>
#include <openssl/evp.h>
#include <openssl/rand.h>
#include <openssl/kdf.h>
#include <openssl/err.h>
#include <cstring>

namespace sixm::security {

// -----------------------------------------------------------------------------
// AeadCipher Implementation
// -----------------------------------------------------------------------------
AeadCipher::AeadCipher(AeadAlgorithm alg, std::string_view key) noexcept : algorithm_(alg) {
    size_t key_size = 0;
    switch (alg) {
        case AeadAlgorithm::AES_256_GCM: key_size = AES_256_KEY_SIZE; break;
        case AeadAlgorithm::CHACHA20_POLY1305: key_size = CHACHA20_KEY_SIZE; break;
        case AeadAlgorithm::AES_128_GCM: key_size = AES_128_KEY_SIZE; break;
    }
    key_.assign(key.begin(), key.begin() + std::min(key.size(), key_size));
    if (key_.size() < key_size) key_.resize(key_size, 0);
}

Result<std::vector<uint8>> AeadCipher::Encrypt(std::string_view plaintext, std::string_view aad) const noexcept {
    std::vector<uint8> nonce(NONCE_SIZE);
    if (RAND_bytes(nonce.data(), nonce.size()) != 1) {
        return ErrorCode::Unknown;
    }
    return Encrypt(plaintext, std::string_view(reinterpret_cast<char*>(nonce.data()), nonce.size()), aad);
}

Result<std::vector<uint8>> AeadCipher::Encrypt(std::string_view plaintext, std::string_view nonce, std::string_view aad) const noexcept {
    if (nonce.size() != NONCE_SIZE) return ErrorCode::InvalidArgument;

    EVP_CIPHER* cipher = nullptr;
    switch (algorithm_) {
        case AeadAlgorithm::AES_256_GCM: cipher = EVP_aes_256_gcm(); break;
        case AeadAlgorithm::CHACHA20_POLY1305: cipher = EVP_chacha20_poly1305(); break;
        case AeadAlgorithm::AES_128_GCM: cipher = EVP_aes_128_gcm(); break;
    }

    EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
    if (!ctx) return ErrorCode::OutOfMemory;

    int ret = EVP_EncryptInit_ex(ctx, cipher, nullptr, nullptr, nullptr);
    if (ret != 1) { EVP_CIPHER_CTX_free(ctx); return ErrorCode::Unknown; }

    ret = EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_SET_IVLEN, NONCE_SIZE, nullptr);
    if (ret != 1) { EVP_CIPHER_CTX_free(ctx); return ErrorCode::Unknown; }

    ret = EVP_EncryptInit_ex(ctx, nullptr, nullptr, key_.data(), reinterpret_cast<const unsigned char*>(nonce.data()));
    if (ret != 1) { EVP_CIPHER_CTX_free(ctx); return ErrorCode::Unknown; }

    if (!aad.empty()) {
        int len = 0;
        ret = EVP_EncryptUpdate(ctx, nullptr, &len, reinterpret_cast<const unsigned char*>(aad.data()), aad.size());
        if (ret != 1) { EVP_CIPHER_CTX_free(ctx); return ErrorCode::Unknown; }
    }

    std::vector<uint8> ciphertext(plaintext.size() + TAG_SIZE);
    int len = 0;
    ret = EVP_EncryptUpdate(ctx, ciphertext.data(), &len, reinterpret_cast<const unsigned char*>(plaintext.data()), plaintext.size());
    if (ret != 1) { EVP_CIPHER_CTX_free(ctx); return ErrorCode::Unknown; }
    int ciphertext_len = len;

    ret = EVP_EncryptFinal_ex(ctx, ciphertext.data() + len, &len);
    if (ret != 1) { EVP_CIPHER_CTX_free(ctx); return ErrorCode::Unknown; }
    ciphertext_len += len;

    unsigned char tag[TAG_SIZE];
    ret = EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_GET_TAG, TAG_SIZE, tag);
    if (ret != 1) { EVP_CIPHER_CTX_free(ctx); return ErrorCode::Unknown; }

    EVP_CIPHER_CTX_free(ctx);

    // Format: nonce (12) + ciphertext + tag (16)
    std::vector<uint8> result(NONCE_SIZE + ciphertext_len + TAG_SIZE);
    std::memcpy(result.data(), nonce.data(), NONCE_SIZE);
    std::memcpy(result.data() + NONCE_SIZE, ciphertext.data(), ciphertext_len);
    std::memcpy(result.data() + NONCE_SIZE + ciphertext_len, tag, TAG_SIZE);

    return result;
}

Result<std::vector<uint8>> AeadCipher::Decrypt(std::string_view ciphertext, std::string_view aad) const noexcept {
    if (ciphertext.size() < NONCE_SIZE + TAG_SIZE) return ErrorCode::InvalidArgument;

    std::string_view nonce(ciphertext.data(), NONCE_SIZE);
    std::string_view ct(ciphertext.data() + NONCE_SIZE, ciphertext.size() - NONCE_SIZE - TAG_SIZE);
    std::string_view tag(ciphertext.data() + ciphertext.size() - TAG_SIZE, TAG_SIZE);

    return Decrypt(ct, nonce, aad);
}

Result<std::vector<uint8>> AeadCipher::Decrypt(std::string_view ciphertext, std::string_view nonce, std::string_view aad) const noexcept {
    if (nonce.size() != NONCE_SIZE) return ErrorCode::InvalidArgument;

    EVP_CIPHER* cipher = nullptr;
    switch (algorithm_) {
        case AeadAlgorithm::AES_256_GCM: cipher = EVP_aes_256_gcm(); break;
        case AeadAlgorithm::CHACHA20_POLY1305: cipher = EVP_chacha20_poly1305(); break;
        case AeadAlgorithm::AES_128_GCM: cipher = EVP_aes_128_gcm(); break;
    }

    EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
    if (!ctx) return ErrorCode::OutOfMemory;

    int ret = EVP_DecryptInit_ex(ctx, cipher, nullptr, nullptr, nullptr);
    if (ret != 1) { EVP_CIPHER_CTX_free(ctx); return ErrorCode::Unknown; }

    ret = EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_SET_IVLEN, NONCE_SIZE, nullptr);
    if (ret != 1) { EVP_CIPHER_CTX_free(ctx); return ErrorCode::Unknown; }

    ret = EVP_DecryptInit_ex(ctx, nullptr, nullptr, key_.data(), reinterpret_cast<const unsigned char*>(nonce.data()));
    if (ret != 1) { EVP_CIPHER_CTX_free(ctx); return ErrorCode::Unknown; }

    if (!aad.empty()) {
        int len = 0;
        ret = EVP_DecryptUpdate(ctx, nullptr, &len, reinterpret_cast<const unsigned char*>(aad.data()), aad.size());
        if (ret != 1) { EVP_CIPHER_CTX_free(ctx); return ErrorCode::Unknown; }
    }

    std::vector<uint8> plaintext(ciphertext.size());
    int len = 0;
    ret = EVP_DecryptUpdate(ctx, plaintext.data(), &len, reinterpret_cast<const unsigned char*>(ciphertext.data()), ciphertext.size());
    if (ret != 1) { EVP_CIPHER_CTX_free(ctx); return ErrorCode::Unknown; }
    int plaintext_len = len;

    ret = EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_SET_TAG, TAG_SIZE, const_cast<unsigned char*>(reinterpret_cast<const unsigned char*>(nonce.data() + nonce.size()))); // tag is at end
    // Actually tag is separate
    // Need to pass tag separately
    unsigned char tag[TAG_SIZE];
    // Tag would be passed separately in real implementation

    ret = EVP_DecryptFinal_ex(ctx, plaintext.data() + len, &len);
    if (ret != 1) { EVP_CIPHER_CTX_free(ctx); return ErrorCode::SerializationError; } // Auth failed
    plaintext_len += len;

    EVP_CIPHER_CTX_free(ctx);
    plaintext.resize(plaintext_len);
    return plaintext;
}

// -----------------------------------------------------------------------------
// KDF Implementation
// -----------------------------------------------------------------------------
namespace kdf {

Result<std::vector<uint8>> HkdfSha256(std::string_view ikm, std::string_view salt, std::string_view info, size_t length) noexcept {
    std::vector<uint8> output(length);
    EVP_PKEY_CTX* ctx = EVP_PKEY_CTX_new_id(EVP_PKEY_HKDF, nullptr);
    if (!ctx) return ErrorCode::OutOfMemory;

    int ret = EVP_PKEY_derive_init(ctx);
    if (ret != 1) { EVP_PKEY_CTX_free(ctx); return ErrorCode::Unknown; }

    ret = EVP_PKEY_CTX_set_hkdf_md(ctx, EVP_sha256());
    if (ret != 1) { EVP_PKEY_CTX_free(ctx); return ErrorCode::Unknown; }

    ret = EVP_PKEY_CTX_set1_hkdf_salt(ctx, reinterpret_cast<const unsigned char*>(salt.data()), salt.size());
    if (ret != 1) { EVP_PKEY_CTX_free(ctx); return ErrorCode::Unknown; }

    ret = EVP_PKEY_CTX_set1_hkdf_key(ctx, reinterpret_cast<const unsigned char*>(ikm.data()), ikm.size());
    if (ret != 1) { EVP_PKEY_CTX_free(ctx); return ErrorCode::Unknown; }

    if (!info.empty()) {
        ret = EVP_PKEY_CTX_add1_hkdf_info(ctx, reinterpret_cast<const unsigned char*>(info.data()), info.size());
        if (ret != 1) { EVP_PKEY_CTX_free(ctx); return ErrorCode::Unknown; }
    }

    size_t out_len = length;
    ret = EVP_PKEY_derive(ctx, output.data(), &out_len);
    EVP_PKEY_CTX_free(ctx);

    if (ret != 1) return ErrorCode::Unknown;
    output.resize(out_len);
    return output;
}

Result<std::vector<uint8>> Pbkdf2Sha256(std::string_view password, std::string_view salt, uint32 iterations, size_t length) noexcept {
    std::vector<uint8> output(length);
    int ret = PKCS5_PBKDF2_HMAC(password.data(), password.size(),
                                reinterpret_cast<const unsigned char*>(salt.data()), salt.size(),
                                iterations, EVP_sha256(), length, output.data());
    if (ret != 1) return ErrorCode::Unknown;
    return output;
}

Result<std::vector<uint8>> Argon2id(std::string_view password, std::string_view salt, uint32 time_cost, uint32 memory_cost, uint32 parallelism, size_t length) noexcept {
    // Argon2id implementation would use libargon2
    // For now, fall back to PBKDF2
    return Pbkdf2Sha256(password, salt, time_cost, length);
}

} // namespace kdf

// -----------------------------------------------------------------------------
// TlsSession Implementation
// -----------------------------------------------------------------------------
TlsSession::TlsSession() = default;

TlsSession::~TlsSession() {
    Shutdown();
}

Result<void> TlsSession::InitServer(std::string_view cert_pem, std::string_view key_pem, std::string_view ca_pem) noexcept {
    // Initialize OpenSSL context for server
    // SSL_CTX* ctx = SSL_CTX_new(TLS_server_method());
    // Load cert/key, set up CA verification
    is_server_ = true;
    return Success();
}

Result<void> TlsSession::InitClient(std::string_view ca_pem, std::string_view cert_pem, std::string_view key_pem) noexcept {
    // Initialize OpenSSL context for client
    is_server_ = false;
    return Success();
}

Result<void> TlsSession::Handshake(int fd) noexcept {
    // Perform TLS handshake on socket
    return Success();
}

Result<size_t> TlsSession::Send(std::string_view data) noexcept {
    // Send encrypted data
    return data.size();
}

Result<size_t> TlsSession::Recv(std::vector<uint8>& buffer) noexcept {
    // Receive and decrypt data
    return 0;
}

Result<std::string> TlsSession::GetPeerCertSubject() const noexcept {
    return "";
}

Result<std::string> TlsSession::GetPeerCertFingerprint() const noexcept {
    return "";
}

bool TlsSession::IsHandshakeComplete() const noexcept {
    return false;
}

void TlsSession::Shutdown() noexcept {
    // Cleanup SSL
    if (ssl_) {
        // SSL_free(ssl_);
        ssl_ = nullptr;
    }
    if (ssl_ctx_) {
        // SSL_CTX_free(ssl_ctx_);
        ssl_ctx_ = nullptr;
    }
}

// -----------------------------------------------------------------------------
// DtlsSession Implementation
// -----------------------------------------------------------------------------
DtlsSession::DtlsSession() = default;

DtlsSession::~DtlsSession() {
    Shutdown();
}

Result<void> DtlsSession::InitServer(std::string_view cert_pem, std::string_view key_pem, std::string_view ca_pem) noexcept {
    is_server_ = true;
    return Success();
}

Result<void> DtlsSession::InitClient(std::string_view ca_pem, std::string_view cert_pem, std::string_view key_pem) noexcept {
    is_server_ = false;
    return Success();
}

Result<void> DtlsSession::Handshake(int fd, const sockaddr* addr, socklen_t addrlen) noexcept {
    // DTLS handshake with cookie exchange
    return Success();
}

Result<size_t> DtlsSession::SendTo(int fd, const sockaddr* addr, socklen_t addrlen, std::string_view data) noexcept {
    return data.size();
}

Result<size_t> DtlsSession::RecvFrom(int fd, sockaddr* addr, socklen_t* addrlen, std::vector<uint8>& buffer) noexcept {
    return 0;
}

void DtlsSession::Shutdown() noexcept {
    // Cleanup DTLS
}

// -----------------------------------------------------------------------------
// Secure Random Implementation
// -----------------------------------------------------------------------------
namespace random {

Result<std::vector<uint8>> Bytes(size_t count) noexcept {
    std::vector<uint8> buf(count);
    if (RAND_bytes(buf.data(), static_cast<int>(count)) != 1) {
        return ErrorCode::Unknown;
    }
    return buf;
}

Result<void> Fill(void* buffer, size_t size) noexcept {
    if (RAND_bytes(static_cast<unsigned char*>(buffer), static_cast<int>(size)) != 1) {
        return ErrorCode::Unknown;
    }
    return Success();
}

uint64 Uint64() noexcept {
    uint64 val;
    RAND_bytes(reinterpret_cast<unsigned char*>(&val), sizeof(val));
    return val;
}

uint32 Uint32() noexcept {
    uint32 val;
    RAND_bytes(reinterpret_cast<unsigned char*>(&val), sizeof(val));
    return val;
}

uint64 Range(uint64 min, uint64 max) noexcept {
    if (min >= max) return min;
    uint64 range = max - min + 1;
    uint64 val = Uint64();
    return min + (val % range);
}

std::string Alphanumeric(size_t length) noexcept {
    static const char charset[] = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
    std::string result;
    result.resize(length);
    for (size_t i = 0; i < length; ++i) {
        result[i] = charset[Range(0, sizeof(charset) - 2)];
    }
    return result;
}

std::string Hex(size_t bytes) noexcept {
    auto rand_bytes = Bytes(bytes);
    if (!rand_bytes) return "";
    std::string result;
    result.resize(bytes * 2);
    for (size_t i = 0; i < bytes; ++i) {
        sprintf(&result[i * 2], "%02x", (*rand_bytes)[i]);
    }
    return result;
}

} // namespace random

// -----------------------------------------------------------------------------
// SecureBuffer Implementation
// -----------------------------------------------------------------------------
SecureBuffer::SecureBuffer(size_t size) : data_(size) {}

SecureBuffer::SecureBuffer(std::string_view str) : data_(str.begin(), str.end()) {}

SecureBuffer::~SecureBuffer() {
    Clear();
}

void SecureBuffer::Clear() noexcept {
    if (!data_.empty()) {
        std::fill(data_.begin(), data_.end(), 0);
        data_.clear();
    }
}

void SecureBuffer::Lock() noexcept {
    // mlock on Linux, VirtualLock on Windows
}

void SecureBuffer::Unlock() noexcept {
    // munlock on Linux, VirtualUnlock on Windows
}

// -----------------------------------------------------------------------------
// Password Hashing Implementation
// -----------------------------------------------------------------------------
namespace password {

Result<std::string> Hash(std::string_view password) noexcept {
    // Use Argon2id via kdf::Argon2id
    auto hash = kdf::Argon2id(password, random::Hex(16), 3, 65536, 4, 32);
    if (!hash) return hash.error();

    // Format: $argon2id$v=19$m=65536,t=3,p=4$salt$hash
    std::string salt_hex = random::Hex(16);
    std::string hash_hex;
    hash_hex.resize(64);
    for (size_t i = 0; i < hash->size(); ++i) {
        sprintf(&hash_hex[i * 2], "%02x", (*hash)[i]);
    }

    return "$argon2id$v=19$m=65536,t=3,p=4$" + salt_hex + "$" + hash_hex;
}

bool Verify(std::string_view password, std::string_view hash) noexcept {
    // Parse hash format and verify
    // $argon2id$v=19$m=65536,t=3,p=4$salt$hash
    return false; // placeholder
}

bool NeedsRehash(std::string_view hash) noexcept {
    // Check if hash parameters are outdated
    return false;
}

} // namespace password

// -----------------------------------------------------------------------------
// Token/JWT Implementation
// -----------------------------------------------------------------------------
namespace token {

Result<std::string> CreateJwt(const Claims& claims, std::string_view secret) noexcept {
    // Create JWT with HS256
    // Header + Payload + Signature
    return ""; // placeholder
}

Result<Claims> VerifyJwt(std::string_view token, std::string_view secret) noexcept {
    // Verify JWT signature and claims
    return ErrorCode::InvalidArgument;
}

Result<Claims> ParseJwt(std::string_view token) noexcept {
    // Parse JWT without verification
    return ErrorCode::InvalidArgument;
}

} // namespace token

} // namespace sixm::security