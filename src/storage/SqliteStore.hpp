#pragma once
#include <string>
#include "storage/IEntryStore.hpp"

struct sqlite3;     //keeps sqlite3 out of the header

namespace pv {
    // $PASSVAULT_DB, else $XDG_DATA_HOME/passvault/vault.db, else ~/.local/share/passvault/vault.db
    std::string defaultDbPath();

    class SqliteStore : public IEntryStore {
        public:
            explicit SqliteStore(const std::string& path);
            ~SqliteStore() override;
            SqliteStore(const SqliteStore&) = delete;
            SqliteStore& operator=(const SqliteStore&) = delete;

            std::optional<Bytes> getMeta(const std::string& key) override;
            void setMeta(const std::string& key, const Bytes& value) override;
            void put(const std::string& id, const Bytes& blob) override;
            std::optional<Bytes> get(const std::string& id) override;
            std::vector<std::pair<std::string, Bytes>> all() override;
            bool remove(const std::string& id) override;

        private:
            sqlite3* db_ = nullptr;
    };
}