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
                    if (sqlite3_prepare_v2(db, sql, -1, &s_, nullptr) != SQLITE_OK) fail();
                }
                ~Stmt() 
                {
                    sqlite3_finalize(s_);
                }
                Stmt(const Stmt&) = delete;

                void bindText(int i, const std::string& v)
                {
                    check(sqlite3_bind_text(s_, i, v.c_str(), static_cast<int>(v.size()), SQLITE_TRANSIENT));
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
                    auto p = static_cast<const unsigned char*>(sqlite3_column_blob(s_, i));
                    int n = sqlite3_column_bytes(s_, i);
                    return p ? Bytes(p, p + n) : Bytes();
                }
                std::string columnText(int i)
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
            "CREATE TABLE IF NOT EXISTS meta(key TEXT PRIMARY KEY, value BLOB NOT NULL);"
            "CREATE TABLE IF NOT EXISTS entries("
            "   id TEXT PRIMARY KEY, blob BLOB NOT NULL, updated_at INTEGER NOT NULL);";
        if (sqlite3_exec(db_, schema, nullptr, nullptr, &err) != SQLITE_OK)
        {
            std::string msg = err ? err : "unknown error";
            sqlite3_free(err);
            sqlite3_close(db_);
            throw std::runtime_error("schema error: " + msg);
        }
    }

    SqliteStore::~SqliteStore() 
    {
        sqlite3_close(db_);
    }

    std::optional<Bytes> SqliteStore::getMeta(const std::string& key)
    {
        Stmt s(db_, "SELECT value FROM meta WHERE key=?1");
        s.bindText(1, key);
        if (!s.step()) return std::nullopt;
        return s.columnBlob(0);
    }

    void SqliteStore::setMeta(const std::string& key, const Bytes& value)
    {
        Stmt s(db_, "INSERT OR REPLACE INTO meta(key, value) VALUES(?1, ?2)");
        s.bindText(1, key);
        s.bindBlob(2, value);
        s.step();
    }

    void SqliteStore::put(const std::string& id, const Bytes& blob)
    {
        Stmt s(db_, "INSERT OR REPLACE INTO entries(id,blob,updated_at) VALUES(?1,?2,strftime('%s','now'))");
        s.bindText(1, id);
        s.bindBlob(2, blob);
        s.step();
    }

    std::optional<Bytes> SqliteStore::get(const std::string& id)
    {
        Stmt s(db_, "SELECT blob FROM entries WHERE id=?1");
        if (!s.step()) return std::nullopt;
        return s.columnBlob(0);
    }

    std::vector<std::pair<std::string, Bytes>> SqliteStore::all()
    {
        Stmt s(db_, "SELECT id, blob FROM entries ORDER BY updated_at, id");
        std::vector<std::pair<std::string, Bytes>> out;
        while (s.step()) out.emplace_back(s.columnText(0), s.columnBlob(1));
        return out;
    }

    bool SqliteStore::remove(const std::string& id)
    {
        Stmt s(db_, "DELETE FROM entries WHERE id=?1");
        s.bindText(1, id);
        s.step();
        return sqlite3_changes(db_) > 0;
    }


}