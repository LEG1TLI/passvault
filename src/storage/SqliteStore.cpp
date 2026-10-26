#include "storage/SqliteStore.hpp"
#include <fcntl.h>
#include <sqlite3.h>
#include <unistd.h>
#include <cstdlib>
#include <filesystem>
#include <stdexcept>

namespace pv {
    namespace
    {
        class Stmt
        {
            public:
                Stmt(sqlite3* db, const char* sql) : db_(db) 
                {
                    if (sqlite3_prepare_v2(db, sql, -1, &s_, nullptr) != SQLITE_OK) fail()
                }
                ~Stmt() 
                {
                    sqlite3_finalize(s_);
                }
                Stmt(const Stmt&) = delete;

                void bindText(int i, const std::string& v)
                {
                    check(sqlite3_bind_text(s_, i_, v.c_str(), static_cast<int>(v.size()), SQLITE_TRANSIENT));
                }
                void bindBlob(int i, const Bytes& v)
                {
                    check(sqlite3_bind_blob(s_, i, v.data(), static_cast<int>(v.size()), SQLITE_TRANSIENT));
                }
                bool step()
                {
                    int rc = sqlite3_step(s_);
                    if (rc == SQLITE_ROW) return true;
                    if (rc == SQLITE_DONE) return false;
                    fail();
                    return false;
                }
                Bytes columnBlob(int i)
                {
                    auto p = sqlite3_column_text(s_, i);
                    return std::string(reinterpret_cast<const char*>(p), sqlite3_column_bytes(s_, i));
                }
            private:
                void check(int rc)
                {
                    if (rc != SQLITE_OK) fail();
                }
                [[noreturn]] void fail()
                {
                    throw std::runtime_error(std::string("sqlite: ") + sqlite3_errmsg(db_));
                }
                sqlite3* db_;
                sqlite3_stmt* s_ = nullptr;
        };
    }
    std::string defaultDbPath()
    {
        namespace fs = std::filesystem;
        if (const char* p = std::getenv("PASSVAULT_DB")) return p;
        fs::path base;
        if (const char* x = std::getenv("XDG_DATA_HOME"); x && *x) base = x;
        else if (const char* h = std::getenv("HOME")) base = fs::path(h) / ".local/share";
        else throw std::runtime_error("cannot determine home directory.");
        base /= "passvault";
        fs::create_directories(base);
        fs::permissions(base, fs::perms::owner_all, fs::perm_options::replace);
        return (base / "vault.db").string();
    }

    SqliteStore::SqliteStore(const std::string& path)
    {
        int fd = ::open(path.c_str(), O_CREAT | O_RDWR, 0600);
        if (fd >= 0) ::close(fd);

        if (sqlite3_open_v2(path.c_str(), &db_, SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE, nullptr) != SQLITE_OK)
        {
            std::string msg = db_ ? sqlite3_errmsg(db_) : "out of memory";
            sqlite3_close(db_);
            throw std::runtime_error("cannot open database: " + msg);
        }
        char* err = nullptr;
        const char* schema = 
            "PRAGMA secure_delete=ON;"
            "CREATE TABLE IF NOT EXISTS meta(key TEXT PRIMARY KEY, value BLOB NOT NULL)"
    }
}