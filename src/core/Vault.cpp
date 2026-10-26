#include "core/Vault.hpp"
#include <stdexcept>
#include "crypto/Crypto.hpp"

namespace pv {
    namespace
    {
        const std::string kVerifierPlain = "passvault-verifier-v1";
        const std::string kVerifierAad = "verifier";
        std::string entryAad(const std::string& id) { return "entry:" + id; }
    }

    Vault::Vault(IEntryStore& store) : store_(store) {}

    bool Vault::isInitialized() 
    {
        return store_.getMeta("verifier").has_value();
    }

    void Vault::init(const std::string& pw)
    {
        if (isInitialized())
            throw std::runtime_error("vault already initalized");
        Bytes salt = crypto::random_bytes(crypto::kSaltBytes);
        auto key = std::make_unique<SecureKey>();
        crypto::derive_key(pw, salt, *key);
        store_.setMeta("salt", salt);
        store_.setMeta("verifier",
            crypto::encrypt(*key, Bytes(kVerifierPlain.begin(), kVerifierPlain.end()), kVerifierAad));
        key_ = std::move(key);
    }

    bool Vault::unlock(const std::string& pw)
    {
        auto salt = store_.getMeta("salt");
        auto verifier = store_.getMeta("verifier");
        if (!salt || !verifier)
            throw std::runtime_error("vault not initialized");
        auto key = std::make_unique<SecureKey>();
        crypto::derive_key(pw, *salt, *key);
        if (!crypto::decrypt(*key, *verifier, kVerifierAad))
            return false;
        key_ = std::move(key);
        return true;
    }

    void Vault::requireUnlocked() const {
        if (!key_) throw std::runtime_error("vault is locked");
    }

    std::string Vault::add(Entry e)
    {
        requireUnlocked();
        e.id = crypto::random_id();
        store_.put(e.id, crypto::encrypt(*key_, serialize(e), entryAad(e.id)));
        return e.id;
    }

    Entry Vault::decryptEntry(const std::string& id, const Bytes& blob) const
    {
        auto plain = crypto::decrypt(*key_, blob, entryAad(id));
        if (!plain)
            throw std::runtime_error("entry " + id + " is corrupted or has been tampered with.");
        Entry e = deserialize(*plain);
        e.id = id;
        return e;
    }

    std::optional<Entry> Vault::get(const std::string& id)
    {
        requireUnlocked();
        auto blob = store_.get(id);
        if (!blob) return std::nullopt;
        return decryptEntry(id, *blob);
    }

    std::vector<Entry> Vault::list()
    {
        requireUnlocked();
        std::vector<Entry> out;
        for (const auto& [id, blob] : store_.all()) out.push_back(decryptEntry(id, blob));
        return out;
    }

    bool Vault::remove(const std::string& id)
    {
        requireUnlocked();
        return store_.remove(id);
    }

    
    

}