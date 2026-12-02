#pragma once

#include <sixm/exports.h>
#include <sixm/types.hpp>
#include <sixm/shared.hpp>
#include <sixm/result.hpp>
#include <string>
#include <string_view>
#include <vector>
#include <array>
#include <openssl/evp.h>
#include <openssl/ed25519.h>
#include <openssl/x509.h>
#include <openssl/pem.h>

namespace sixm::security {

// -----------------------------------------------------------------------------
// Digital Signatures (Ed25519)
// Used for: Resource packages, Network packets, Updates
// -----------------------------------------------------------------------------

constexpr size_t ED25519_PUBLIC_KEY_SIZE = 32;
constexpr size_t ED25519_PRIVATE_KEY_SIZE = 32;
constexpr size_t ED25519_SIGNATURE_SIZE = 64;
constexpr size_t ED25519_SEED_SIZE = 32;

using PublicKey = std::array<uint8, ED25519_PUBLIC_KEY_SIZE>;
using PrivateKey = std::array<uint8, ED25519_PRIVATE_KEY_SIZE>;
using Signature = std::array<uint8, ED25519_SIGNATURE_SIZE>;
using Seed = std::array<uint8, ED25519_SEED_SIZE>;

class SIXM_SHARED_API Ed25519KeyPair {
    PublicKey public_key_;
    PrivateKey private_key_;
    bool has_private_ = false;

public:
    Ed25519KeyPair() = default;

    // Generate new keypair
    static Ed25519KeyPair Generate() noexcept;

    // Load from seed
    static Ed25519KeyPair FromSeed(const Seed& seed) noexcept;

    // Load from PEM
    static Result<Ed25519KeyPair> FromPem(std::string_view pem, std::string_view password = "") noexcept;

    // Load public key only
    static Result<Ed25519KeyPair> FromPublicKey(const PublicKey& pub) noexcept;

    // Load public key from PEM
    static Result<Ed25519KeyPair> FromPublicPem(std::string_view pem) noexcept;

    // Getters
    [[nodiscard]] const PublicKey& Public() const noexcept { return public_key_; }
    [[nodiscard]] const PrivateKey& Private() const noexcept { return private_key_; }
    [[nodiscard]] bool HasPrivate() const noexcept { return has_private_; }

    // Export
    [[nodiscard]] std::string PublicKeyToPem() const noexcept;
    [[nodiscard]] std::string PrivateKeyToPem(std::string_view password = "") const noexcept;
    [[nodiscard]] std::string PublicKeyToBase64() const noexcept;
    [[nodiscard]] std::string PrivateKeyToBase64() const noexcept;

    // Sign
    [[nodiscard]] Signature Sign(std::string_view data) const noexcept;
    [[nodiscard]] Signature Sign(const void* data, size_t size) const noexcept;

    // Verify
    [[nodiscard]] bool Verify(std::string_view data, const Signature& sig) const noexcept;
    [[nodiscard]] bool Verify(const void* data, size_t size, const Signature& sig) const noexcept;

    // Equality
    [[nodiscard]] bool operator==(const Ed25519KeyPair& other) const noexcept {
        return public_key_ == other.public_key_;
    }
};

// -----------------------------------------------------------------------------
// Signature Verification (Public key only)
// -----------------------------------------------------------------------------
class SIXM_SHARED_API SignatureVerifier {
    PublicKey public_key_;

public:
    explicit SignatureVerifier(const PublicKey& key) noexcept : public_key_(key) {}
    explicit SignatureVerifier(std::string_view base64_key) noexcept;
    explicit SignatureVerifier(std::string_view pem_key) noexcept;

    [[nodiscard]] bool Verify(std::string_view data, const Signature& sig) const noexcept;
    [[nodiscard]] bool Verify(const void* data, size_t size, const Signature& sig) const noexcept;

    [[nodiscard]] const PublicKey& GetPublicKey() const noexcept { return public_key_; }
};

// -----------------------------------------------------------------------------
// Signed Data Container
// -----------------------------------------------------------------------------
template<typename T>
struct SignedData {
    T data;
    Signature signature;
    PublicKey signer;
    int64 timestamp = 0;
    std::string metadata; // JSON

    [[nodiscard]] bool Verify() const noexcept {
        SignatureVerifier verifier(signer);
        // Serialize data (would use protobuf in practice)
        std::string serialized; // Placeholder
        return verifier.Verify(serialized, signature);
    }
};

// -----------------------------------------------------------------------------
// Resource Package Signing
// -----------------------------------------------------------------------------
class SIXM_SHARED_API PackageSigner {
    Ed25519KeyPair key_pair_;

public:
    explicit PackageSigner(const Ed25519KeyPair& kp) noexcept : key_pair_(kp) {}

    // Sign a SixM package file
    [[nodiscard]] Result<void> SignPackage(std::string_view package_path) noexcept;

    // Verify a package
    [[nodiscard]] Result<bool> VerifyPackage(std::string_view package_path) noexcept;

    // Extract signature from package
    [[nodiscard]] Result<Signature> ExtractSignature(std::string_view package_path) noexcept;
};

// -----------------------------------------------------------------------------
// Network Packet Signing (Lightweight)
// -----------------------------------------------------------------------------
class SIXM_SHARED_API PacketSigner {
    // Uses HMAC-SHA256 with session key for performance
    std::array<uint8, 32> session_key_;
    uint64 sequence_ = 0;

public:
    explicit PacketSigner(std::string_view shared_secret) noexcept;

    // Sign packet (adds HMAC + sequence)
    [[nodiscard]] Result<std::vector<uint8>> Sign(std::string_view packet) noexcept;

    // Verify packet
    [[nodiscard]] Result<bool> Verify(std::string_view packet, std::string_view hmac) noexcept;

    // Get current sequence
    [[nodiscard]] uint64 GetSequence() const noexcept { return sequence_; }
};

// -----------------------------------------------------------------------------
// Certificate Chain (for Master Server / Updates)
// -----------------------------------------------------------------------------
struct Certificate {
    PublicKey public_key;
    std::string subject; // CN=SixM Master Server, O=SixM Project
    std::string issuer;
    int64 not_before;
    int64 not_after;
    std::vector<std::string> key_usage; // "signing", "verification", "ca"
    Signature signature; // Signed by issuer
};

class SIXM_SHARED_API CertificateChain {
    std::vector<Certificate> chain_;

public:
    void AddCertificate(const Certificate& cert) noexcept { chain_.push_back(cert); }

    // Verify chain from leaf to root
    [[nodiscard]] Result<bool> VerifyChain(const Certificate& leaf) const noexcept;

    // Get root CA
    [[nodiscard]] const Certificate* GetRootCA() const noexcept;

    // Load from PEM bundle
    static Result<CertificateChain> LoadFromPem(std::string_view pem_bundle) noexcept;
};

// -----------------------------------------------------------------------------
// Trusted Publishers (for Resource Packages)
// -----------------------------------------------------------------------------
class SIXM_SHARED_API TrustedPublisherStore {
    std::unordered_map<std::string, PublicKey> publishers_; // name -> key
    std::mutex mutex_;

public:
    static TrustedPublisherStore& Instance() noexcept;

    void AddPublisher(std::string_view name, const PublicKey& key) noexcept;
    void RemovePublisher(std::string_view name) noexcept;
    [[nodiscard]] bool HasPublisher(std::string_view name) const noexcept;
    [[nodiscard]] const PublicKey* GetPublisher(std::string_view name) const noexcept;

    // Verify package against trusted publishers
    [[nodiscard]] Result<std::string> VerifyPackageSignature(
        std::string_view package_path,
        const Signature& sig) const noexcept;

    // Load from file
    [[nodiscard]] Result<void> LoadFromFile(std::string_view path) noexcept;
    [[nodiscard]] Result<void> SaveToFile(std::string_view path) const noexcept;
};

// -----------------------------------------------------------------------------
// Hash Functions (for Content Addressing)
// -----------------------------------------------------------------------------
namespace hash {

// SHA-256
[[nodiscard]] SIXM_SHARED_API std::array<uint8, 32> Sha256(std::string_view data) noexcept;
[[nodiscard]] SIXM_SHARED_API std::array<uint8, 32> Sha256(const void* data, size_t size) noexcept;

// SHA-384
[[nodiscard]] SIXM_SHARED_API std::array<uint8, 48> Sha384(std::string_view data) noexcept;

// SHA-512
[[nodiscard]] SIXM_SHARED_API std::array<uint8, 64> Sha512(std::string_view data) noexcept;

// BLAKE3 (fast, parallelizable)
[[nodiscard]] SIXM_SHARED_API std::array<uint8, 32> Blake3(std::string_view data) noexcept;
[[nodiscard]] SIXM_SHARED_API std::array<uint8, 32> Blake3(const void* data, size_t size) noexcept;

// HMAC
[[nodiscard]] SIXM_SHARED_API std::array<uint8, 32> HmacSha256(std::string_view key, std::string_view data) noexcept;

} // namespace hash

} // namespace sixm::security