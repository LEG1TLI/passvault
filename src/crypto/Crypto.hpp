#pragma once
#include <cstddef>
#include <optional>
#include <string>
#include "common/Types.hpp"
#include "crypto/SecureKey.hpp"

namespace pv::crypto {
    constexpr std::size_t kSaltBytes = 16;

    void init();
    Bytes random_bytes(std::size_t n);
    std::string random_id();
    
    void derive_key(const std::string& password, const Bytes& salt, SecureKey& out);
    Bytes encrypt(const SecureKey& key, const Bytes& plaintext, const std::string& add);
    std::optional<Bytes> decrypt(const SecureKey& key, const Bytes& blob, const std::string& aad);
}