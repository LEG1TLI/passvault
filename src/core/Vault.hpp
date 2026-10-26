#pragma once
#include <memory>
#include <optional>
#include <string>
#include <vector>
#include "core/Entry.hpp"
#include "crypto/SecureKey.hpp"
#include "storage/IEntryStore.hpp"

namespace pv {
    class Vault
    {
        public:
            explicit Vault(IEntryStore& store);

            bool isInitialized();
            void init(const std::string& masterPassword);
            bool unlock(const std::string& masterPassword);
            bool isUnlocked() const { return key_ != nullptr; }
            void lock() { key_.reset(); }

            std::string add(Entry e);
            std::optional<Entry> get(const std::string& id);
            std::vector<Entry> list();
            bool remove(const std::string& id);

        private:
            void requireUnlocked() const;
            Entry decryptEntry(const std::string& id, const Bytes& blob) const;

            IEntryStore& store_;
            std::unique_ptr<SecureKey> key_;
    };
}