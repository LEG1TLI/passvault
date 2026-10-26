#include "crypto/Crypto.hpp"
#include <sodium.h>
#include <stdexcept>

namespace pv::crypto {
    namespace 
    {
        constexpr std::size_t kNonce = crypto_aead_aes256gcm_NPUBBYTES;
        constexpr std::size_t kTag = crypto_aead_aes256gcm_ABYTES;
        static_assert(kSaltBytes == crypto_pwhash_SALTBYTES);
        static_assert(SecureKey::size == crypto_aead_aes256gcm_KEYBYTES);
    }
    void init() 
    {
        if (sodium_init() < 0) 
            throw std::runtime_error("failed to initialize libsodium.");
        if (!crypto_aead_aes256gcm_is_available())
            throw std::runtime_error("this CPU lackes AES-NI; AES-256-GCM unavailable.");
    }

    Bytes random_bytes(std::size_t n)
    {
        Bytes b(n);
        randombytes_buf(b.data(), n);
        return b;
    }

    std::string random_id()
    {
        unsigned char raw[16];
        char hex[33];
        randombytes_buf(raw, sizeof raw);
        sodium_bin2hex(hex, sizeof hex, raw, sizeof raw);
        return hex;
    }

    void derive_key(const std::string& password, const Bytes& salt, SecureKey& out)
    {
        if (salt.size() != kSaltBytes)
            throw std::runtime_error("invalid salt size.");
        if (crypto_pwhash(out.data(), SecureKey::size, password.data(), password.size(),
                            salt.data(), crypto_pwhash_OPSLIMIT_MODERATE,
                        crypto_pwhash_MEMLIMIT_MODERATE, crypto_pwhash_ALG_ARGON2ID13) != 0)
            throw std::runtime_error("failed to derive key (out of memory?)");
    }

    Bytes encrypt(const SecureKey& key, const Bytes& pt, const std::string& aad)
    {
        Bytes out(kNonce + pt.size() + kTag);
        randombytes_buf(out.data(), kNonce);
        unsigned long long clen = 0;
        crypto_aead_aes256gcm_encrypt(
            out.data() + kNonce, &clen, pt.data(), pt.size(),
            reinterpret_cast<const unsigned char*>(aad.data()), aad.size(),
            nullptr, out.data(), key.data());
        out.resize(kNonce + static_cast<std::size_t>(clen));
        return out;
    }

    std::optional<Bytes> decrypt(const SecureKey& key, const Bytes& blob, const std::string& aad)
    {
        if (blob.size() < kNonce + kTag)
            return std::nullopt;
        Bytes pt(blob.size() - kNonce - kTag);
        unsigned long long plen = 0;
        if (crypto_aead_aes256gcm_decrypt(
            pt.data(), &plen, nullptr, blob.data() + kNonce, blob.size() - kNonce,
            reinterpret_cast<const unsigned char*>(aad.data()), aad.size(),
            blob.data(), key.data()) != 0)
            return std::nullopt;
        pt.resize(static_cast<std::size_t>(plen));
    }
}