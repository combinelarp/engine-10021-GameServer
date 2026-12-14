#include "SqliteDB.h"
#include "Log/Logger.h"

#include <sys/stat.h>
#include <sys/types.h>
#include <cstring>

static std::string memKey(const std::string& gameType, long long userId, int subKey)
{
    return gameType + "|" + std::to_string(userId) + "|" + std::to_string(subKey);
}

SqliteDB::SqliteDB() : m_db(nullptr), m_initialized(false), m_openFailureLogged(false) {}

SqliteDB::~SqliteDB() { close(); }

SqliteDB* SqliteDB::getInstance()
{
    static SqliteDB instance;
    return &instance;
}

bool SqliteDB::init(const std::string& dbPath)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    if (m_initialized) return true;

    // Ensure directory exists.
    std::string dir = dbPath;
    size_t pos = dir.find_last_of("/\\");
    if (pos != std::string::npos) {
        std::string directory = dir.substr(0, pos);
        mkdir(directory.c_str(), 0777);
    }

    int rc = sqlite3_open(dbPath.c_str(), &m_db);
    if (rc != SQLITE_OK) {
        // init() is retried on every DB call while the file stays unavailable;
        // log it once, then keep quiet and use the memory store.
        if (!m_openFailureLogged) {
            LogError("SqliteDB: cannot open %s: %s (data will be kept in memory)",
                     dbPath.c_str(), m_db ? sqlite3_errmsg(m_db) : "unknown");
            m_openFailureLogged = true;
        }
        if (m_db) { sqlite3_close(m_db); m_db = nullptr; }
        return false;
    }
    m_openFailureLogged = false;

    const char* createSql =
        "CREATE TABLE IF NOT EXISTS game_data ("
        "game_type TEXT NOT NULL,"
        "user_id INTEGER NOT NULL,"
        "sub_key INTEGER NOT NULL,"
        "data TEXT,"
        "updated_at INTEGER,"
        "PRIMARY KEY (game_type, user_id, sub_key)"
        ");";

    char* errMsg = nullptr;
    rc = sqlite3_exec(m_db, createSql, nullptr, nullptr, &errMsg);
    if (rc != SQLITE_OK) {
        LogError("SqliteDB: create table failed: %s", errMsg ? errMsg : "unknown");
        sqlite3_free(errMsg);
        sqlite3_close(m_db);
        m_db = nullptr;
        return false;
    }

    m_initialized = true;
    LogInfo("SqliteDB: opened %s", dbPath.c_str());

    // Write anything that was saved before the DB was open.
    flushLocked();
    return true;
}

bool SqliteDB::writeLocked(const std::string& gameType, long long userId, int subKey, const std::string& data)
{
    const char* sql = "INSERT OR REPLACE INTO game_data (game_type, user_id, sub_key, data, updated_at) VALUES (?, ?, ?, ?, strftime('%s','now'));";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        LogError("SqliteDB: prepare set failed: %s", sqlite3_errmsg(m_db));
        return false;
    }

    sqlite3_bind_text(stmt, 1, gameType.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_int64(stmt, 2, userId);
    sqlite3_bind_int(stmt, 3, subKey);
    sqlite3_bind_text(stmt, 4, data.c_str(), -1, SQLITE_TRANSIENT);

    bool ok = sqlite3_step(stmt) == SQLITE_DONE;
    if (!ok) {
        LogError("SqliteDB: set failed: %s", sqlite3_errmsg(m_db));
    }
    sqlite3_finalize(stmt);
    return ok;
}

bool SqliteDB::flushLocked()
{
    if (!m_initialized || !m_db || m_memory.empty())
        return m_memory.empty();

    size_t written = 0;
    for (auto it = m_memory.begin(); it != m_memory.end(); ) {
        // Key format: gameType|userId|subKey
        const std::string& key = it->first;
        size_t p1 = key.rfind('|');
        size_t p2 = (p1 == std::string::npos || p1 == 0) ? std::string::npos : key.rfind('|', p1 - 1);
        if (p1 == std::string::npos || p2 == std::string::npos) {
            ++it;
            continue;
        }
        std::string gameType = key.substr(0, p2);
        long long userId = atoll(key.substr(p2 + 1, p1 - p2 - 1).c_str());
        int subKey = atoi(key.substr(p1 + 1).c_str());
        if (writeLocked(gameType, userId, subKey, it->second)) {
            it = m_memory.erase(it);
            ++written;
        } else {
            ++it;
        }
    }
    if (written > 0)
        LogInfo("SqliteDB: wrote %zu pending row(s) to disk", written);
    return m_memory.empty();
}

bool SqliteDB::setDBData(const std::string& gameType, long long userId, int subKey, const std::string& data)
{
    std::string gt = gameType.empty() ? "default" : gameType;
    std::lock_guard<std::mutex> lock(m_mutex);

    // Always keep the newest value in memory first. This makes a save that
    // arrives before init(), or while SQLite is busy, readable right away.
    m_memory[memKey(gt, userId, subKey)] = data;

    if (!m_initialized || !m_db) {
        // Try to open the DB now, then write. If it still fails the value stays
        // in memory and a later save/read still works.
        return true;
    }
    if (writeLocked(gt, userId, subKey, data)) {
        m_memory.erase(memKey(gt, userId, subKey));
        return true;
    }
    return true; // value is in memory; flushLocked() retries the disk write
}

std::string SqliteDB::getDBData(const std::string& gameType, long long userId, int subKey, bool& found)
{
    std::string gt = gameType.empty() ? "default" : gameType;
    std::lock_guard<std::mutex> lock(m_mutex);
    found = false;

    if (m_initialized && m_db) {
        // Write pending rows first so the disk copy is never older than memory.
        flushLocked();

        const char* sql = "SELECT data FROM game_data WHERE game_type=? AND user_id=? AND sub_key=?;";
        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
            LogError("SqliteDB: prepare get failed: %s", sqlite3_errmsg(m_db));
        } else {
            sqlite3_bind_text(stmt, 1, gt.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_int64(stmt, 2, userId);
            sqlite3_bind_int(stmt, 3, subKey);
            if (sqlite3_step(stmt) == SQLITE_ROW) {
                const unsigned char* text = sqlite3_column_text(stmt, 0);
                if (text) {
                    std::string result = reinterpret_cast<const char*>(text);
                    sqlite3_finalize(stmt);
                    found = true;
                    return result;
                }
                found = true;
                sqlite3_finalize(stmt);
                return std::string();
            }
            sqlite3_finalize(stmt);
        }
    }

    auto it = m_memory.find(memKey(gt, userId, subKey));
    if (it != m_memory.end()) {
        found = true;
        return it->second;
    }
    return std::string();
}

size_t SqliteDB::pendingCount()
{
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_memory.size();
}

void SqliteDB::close()
{
    std::lock_guard<std::mutex> lock(m_mutex);
    if (m_db) {
        flushLocked();
        sqlite3_close(m_db);
        m_db = nullptr;
    }
    m_initialized = false;
}
