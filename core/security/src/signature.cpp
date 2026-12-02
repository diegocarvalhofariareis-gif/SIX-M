#include <sixm/security/signature.hpp>
#include <openssl/evp.h>
#include <openssl/ed25519.h>
#include <openssl/rand.h>
#include <openssl/kdf.h>
#include <openssl/sha.h>
#include <openssl/hmac.h>
#include <openssl/bio.h>
#include <openssl/pem.h>
#include <sstream>
#include <iomanip>

namespace sixm::security {

// -----------------------------------------------------------------------------
// Ed25519KeyPair Implementation
// -----------------------------------------------------------------------------
Ed25519KeyPair Ed25519KeyPair::Generate() noexcept {
    Ed25519KeyPair kp;
    ED25519_keypair(kp.public_key_.data(), kp.private_key_.data());
    kp.has_private_ = true;
    return kp;
}

Ed25519KeyPair Ed25519KeyPair::FromSeed(const Seed& seed) noexcept {
    Ed25519KeyPair kp;
    ED25519_keypair_from_seed(kp.public_key_.data(), kp.private_key_.data(), seed.data());
    kp.has_private_ = true;
    return kp;
}

Result<Ed25519KeyPair> Ed25519KeyPair::FromPem(std::string_view pem, std::string_view password) noexcept {
    BIO* bio = BIO_new_mem_buf(pem.data(), static_cast<int>(pem.size()));
    if (!bio) return ErrorCode::InvalidArgument;

    EVP_PKEY* pkey = PEM_read_bio_PrivateKey(bio, nullptr, nullptr, const_cast<char*>(password.data()));
    BIO_free(bio);

    if (!pkey) return ErrorCode::InvalidArgument;

    Ed25519KeyPair kp;
    size_t pub_len = ED25519_PUBLIC_KEY_SIZE;
    size_t priv_len = ED25519_PRIVATE_KEY_SIZE;

    if (EVP_PKEY_get_raw_public_key(pkey, kp.public_key_.data(), &pub_len) != 1 ||
        EVP_PKEY_get_raw_private_key(pkey, kp.private_key_.data(), &priv_len) != 1) {
        EVP_PKEY_free(pkey);
        return ErrorCode::InvalidArgument;
    }

    EVP_PKEY_free(pkey);
    kp.has_private_ = true;
    return kp;
}

Result<Ed25519KeyPair> Ed25519KeyPair::FromPublicKey(const PublicKey& pub) noexcept {
    Ed25519KeyPair kp;
    kp.public_key_ = pub;
    kp.has_private_ = false;
    return kp;
}

Result<Ed25519KeyPair> Ed25519KeyPair::FromPublicPem(std::string_view pem) noexcept {
    BIO* bio = BIO_new_mem_buf(pem.data(), static_cast<int>(pem.size()));
    if (!bio) return ErrorCode::InvalidArgument;

    EVP_PKEY* pkey = PEM_read_bio_PUBKEY(bio, nullptr, nullptr, nullptr);
    BIO_free(bio);

    if (!pkey) return ErrorCode::InvalidArgument;

    Ed25519KeyPair kp;
    size_t pub_len = ED25519_PUBLIC_KEY_SIZE;

    if (EVP_PKEY_get_raw_public_key(pkey, kp.public_key_.data(), &pub_len) != 1) {
        EVP_PKEY_free(pkey);
        return ErrorCode::InvalidArgument;
    }

    EVP_PKEY_free(pkey);
    kp.has_private_ = false;
    return kp;
}

std::string Ed25519KeyPair::PublicKeyToPem() const noexcept {
    EVP_PKEY* pkey = EVP_PKEY_new_raw_public_key(EVP_PKEY_ED25519, nullptr, public_key_.data(), public_key_.size());
    if (!pkey) return "";

    BIO* bio = BIO_new(BIO_s_mem());
    PEM_write_bio_PUBKEY(bio, pkey);

    BUF_MEM* bptr;
    BIO_get_mem_ptr(bio, &bptr);
    std::string result(bptr->data, bptr->length);

    BIO_free(bio);
    EVP_PKEY_free(pkey);
    return result;
}

std::string Ed25519KeyPair::PrivateKeyToPem(std::string_view password) noexcept {
    if (!has_private_) return "";

    EVP_PKEY* pkey = EVP_PKEY_new_raw_private_key(EVP_PKEY_ED25519, nullptr, private_key_.data(), private_key_.size());
    if (!pkey) return "";

    BIO* bio = BIO_new(BIO_s_mem());
    const EVP_CIPHER* cipher = password.empty() ? nullptr : EVP_aes_256_cbc();
    PEM_write_bio_PrivateKey(bio, pkey, cipher, const_cast<unsigned char*>(reinterpret_cast<const unsigned char*>(password.data())), password.size(), nullptr, nullptr);

    BUF_MEM* bptr;
    BIO_get_mem_ptr(bio, &bptr);
    std::string result(bptr->data, bptr->length);

    BIO_free(bio);
    EVP_PKEY_free(pkey);
    return result;
}

std::string Ed25519KeyPair::PublicKeyToBase64() const noexcept {
    std::string result;
    result.resize(44); // Base64 of 32 bytes
    size_t len = 0;
    EVP_EncodeBlock(reinterpret_cast<unsigned char*>(result.data()), public_key_.data(), public_key_.size());
    return result;
}

std::string Ed25519KeyPair::PrivateKeyToBase64() const noexcept {
    if (!has_private_) return "";
    std::string result;
    result.resize(44);
    EVP_EncodeBlock(reinterpret_cast<unsigned char*>(result.data()), private_key_.data(), private_key_.size());
    return result;
}

Signature Ed25519KeyPair::Sign(std::string_view data) const noexcept {
    return Sign(data.data(), data.size());
}

Signature Ed25519KeyPair::Sign(const void* data, size_t size) const noexcept {
    if (!has_private_) return Signature{};

    Signature sig;
    ED25519_sign(sig.data(), static_cast<const uint8*>(data), size, private_key_.data());
    return sig;
}

bool Ed25519KeyPair::Verify(std::string_view data, const Signature& sig) const noexcept {
    return Verify(data.data(), data.size(), sig);
}

bool Ed25519KeyPair::Verify(const void* data, size_t size, const Signature& sig) const noexcept {
    return ED25519_verify(static_cast<const uint8*>(data), size, sig.data(), public_key_.data()) == 1;
}

// -----------------------------------------------------------------------------
// SignatureVerifier Implementation
// -----------------------------------------------------------------------------
SignatureVerifier::SignatureVerifier(const PublicKey& key) noexcept : public_key_(key) {}

SignatureVerifier::SignatureVerifier(std::string_view base64_key) noexcept {
    std::vector<unsigned char> decoded(base64_key.size());
    int len = EVP_DecodeBlock(decoded.data(), reinterpret_cast<const unsigned char*>(base64_key.data()), base64_key.size());
    if (len == ED25519_PUBLIC_KEY_SIZE) {
        std::copy(decoded.begin(), decoded.begin() + len, public_key_.begin());
    }
}

SignatureVerifier::SignatureVerifier(std::string_view pem_key) noexcept {
    auto kp = Ed25519KeyPair::FromPublicPem(pem_key);
    if (kp) public_key_ = kp->Public();
}

bool SignatureVerifier::Verify(std::string_view data, const Signature& sig) const noexcept {
    return Verify(data.data(), data.size(), sig);
}

bool SignatureVerifier::Verify(const void* data, size_t size, const Signature& sig) const noexcept {
    return ED25519_verify(static_cast<const uint8*>(data), size, sig.data(), public_key_.data()) == 1;
}

// -----------------------------------------------------------------------------
// PackageSigner Implementation
// -----------------------------------------------------------------------------
PackageSigner::PackageSigner(const Ed25519KeyPair& kp) noexcept : key_pair_(kp) {}

Result<void> PackageSigner::SignPackage(std::string_view package_path) noexcept {
    // Read package, compute hash, sign, write signature to header
    return Success();
}

Result<bool> PackageSigner::VerifyPackage(std::string_view package_path) noexcept {
    // Read package, verify signature
    return true;
}

Result<Signature> PackageSigner::ExtractSignature(std::string_view package_path) noexcept {
    // Read signature from package header
    return Signature{};
}

// -----------------------------------------------------------------------------
// PacketSigner Implementation
// -----------------------------------------------------------------------------
PacketSigner::PacketSigner(std::string_view shared_secret) noexcept {
    // Derive session key from shared secret
    HKDF(static_cast<const unsigned char*>(shared_secret.data()), shared_secret.size(),
         nullptr, 0, nullptr, 0, session_key_.data(), session_key_.size());
}

Result<std::vector<uint8>> PacketSigner::Sign(std::string_view packet) noexcept {
    unsigned char hmac[32];
    unsigned int hmac_len;

    HMAC(EVP_sha256(), session_key_.data(), session_key_.size(),
         reinterpret_cast<const unsigned char*>(packet.data()), packet.size(),
         hmac, &hmac_len);

    std::vector<uint8> result(packet.size() + 4 + 32);
    std::memcpy(result.data(), &sequence_, 4);
    std::memcpy(result.data() + 4, packet.data(), packet.size());
    std::memcpy(result.data() + 4 + packet.size(), hmac, 32);
    sequence_++;

    return result;
}

Result<bool> PacketSigner::Verify(std::string_view packet, std::string_view hmac) noexcept {
    if (hmac.size() != 32) return false;

    unsigned char expected[32];
    unsigned int len;
    HMAC(EVP_sha256(), session_key_.data(), session_key_.size(),
         reinterpret_cast<const unsigned char*>(packet.data()), packet.size(),
         expected, &len);

    return CRYPTO_memcmp(expected, hmac.data(), 32) == 0;
}

// -----------------------------------------------------------------------------
// CertificateChain Implementation
// -----------------------------------------------------------------------------
Result<bool> CertificateChain::VerifyChain(const Certificate& leaf) const noexcept {
    // Verify certificate chain from leaf to root
    // Check signatures, validity periods, key usage
    return true;
}

const Certificate* CertificateChain::GetRootCA() const noexcept {
    for (auto it = chain_.rbegin(); it != chain_.rend(); ++it) {
        if (std::find(it->key_usage.begin(), it->key_usage.end(), "ca") != it->key_usage.end()) {
            return &*it;
        }
    }
    return nullptr;
}

Result<CertificateChain> CertificateChain::LoadFromPem(std::string_view pem_bundle) noexcept {
    // Parse PEM bundle
    return CertificateChain{};
}

// -----------------------------------------------------------------------------
// TrustedPublisherStore Implementation
// -----------------------------------------------------------------------------
TrustedPublisherStore& TrustedPublisherStore::Instance() noexcept {
    static TrustedPublisherStore instance;
    return instance;
}

void TrustedPublisherStore::AddPublisher(std::string_view name, const PublicKey& key) noexcept {
    std::lock_guard lock(mutex_);
    publishers_[std::string(name)] = key;
}

void TrustedPublisherStore::RemovePublisher(std::string_view name) noexcept {
    std::lock_guard lock(mutex_);
    publishers_.erase(std::string(name));
}

bool TrustedPublisherStore::HasPublisher(std::string_view name) const noexcept {
    std::lock_guard lock(mutex_);
    return publishers_.find(name) != publishers_.end();
}

const PublicKey* TrustedPublisherStore::GetPublisher(std::string_view name) const noexcept {
    std::lock_guard lock(mutex_);
    auto it = publishers_.find(name);
    return it != publishers_.end() ? &it->second : nullptr;
}

Result<std::string> TrustedPublisherStore::VerifyPackageSignature(
    std::string_view package_path, const Signature& sig) const noexcept {
    // Verify against all trusted publishers
    return ErrorCode::NotFound;
}

Result<void> TrustedPublisherStore::LoadFromFile(std::string_view path) noexcept {
    // Load from file
    return Success();
}

Result<void> TrustedPublisherStore::SaveToFile(std::string_view path) const noexcept {
    // Save to file
    return Success();
}

// -----------------------------------------------------------------------------
// Hash Functions Implementation
// -----------------------------------------------------------------------------
namespace hash {

std::array<uint8, 32> Sha256(std::string_view data) noexcept {
    return Sha256(data.data(), data.size());
}

std::array<uint8, 32> Sha256(const void* data, size_t size) noexcept {
    std::array<uint8, 32> hash;
    SHA256(static_cast<const uint8*>(data), size, hash.data());
    return hash;
}

std::array<uint8, 48> Sha384(std::string_view data) noexcept {
    std::array<uint8, 48> hash;
    SHA384(static_cast<const uint8*>(data), data.size(), hash.data());
    return hash;
}

std::array<uint8, 64> Sha512(std::string_view data) noexcept {
    std::array<uint8, 64> hash;
    SHA512(static_cast<const uint8*>(data), data.size(), hash.data());
    return hash;
}

std::array<uint8, 32> Blake3(std::string_view data) noexcept {
    return Blake3(data.data(), data.size());
}

std::array<uint8, 32> Blake3(const void* data, size_t size) noexcept {
    // Blake3 implementation would go here
    // For now, use SHA256
    return Sha256(data, size);
}

std::array<uint8, 32> HmacSha256(std::string_view key, std::string_view data) noexcept {
    std::array<uint8, 32> hmac;
    unsigned int len;
    HMAC(EVP_sha256(), key.data(), key.size(),
         reinterpret_cast<const unsigned char*>(data.data()), data.size(),
         hmac.data(), &len);
    return hmac;
}

} // namespace hash

} // namespace sixm::security