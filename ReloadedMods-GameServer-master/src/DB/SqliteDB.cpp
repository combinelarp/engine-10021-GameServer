#include "SqliteDB.h"
#include "Log/Logger.h"

#include <sys/stat.h>
#include <sys/types.h>
#include <cstring>

SqliteDB::SqliteDB() : m_db(nullptr), m_initialized(false) {}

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
        LogError("SqliteDB: cannot open %s: %s", dbPath.c_str(), sqlite3_errmsg(m_db));
        if (m_db) { sqlite3_close(m_db); m_db = nullptr; }
        return false;
    }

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
    return true;
}

bool SqliteDB::setDBData(const std::string& gameType, long long userId, int subKey, const std::string& data)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    if (!m_initialized || !m_db) return false;

    const char* sql = "INSERT OR REPLACE INTO game_data (game_type, user_id, sub_key, data, updated_at) VALUES (?, ?, ?, ?, strftime('%s','now'));";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        LogError("SqliteDB: prepare set failed: %s", sqlite3_errmsg(m_db));
        return false;
    }

    std::string gt = gameType.empty() ? "default" : gameType;
    sqlite3_bind_text(stmt, 1, gt.c_str(), -1, SQLITE_TRANSIENT);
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

std::string SqliteDB::getDBData(const std::string& gameType, long long userId, int subKey, bool& found)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    found = false;
    if (!m_initialized || !m_db) return "";

    const char* sql = "SELECT data FROM game_data WHERE game_type=? AND user_id=? AND sub_key=?;";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        LogError("SqliteDB: prepare get failed: %s", sqlite3_errmsg(m_db));
        return "";
    }

    std::string gt = gameType.empty() ? "default" : gameType;
    sqlite3_bind_text(stmt, 1, gt.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_int64(stmt, 2, userId);
    sqlite3_bind_int(stmt, 3, subKey);

    std::string result;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        const unsigned char* text = sqlite3_column_text(stmt, 0);
        if (text) result = reinterpret_cast<const char*>(text);
        found = true;
    }
    sqlite3_finalize(stmt);
    return result;
}

void SqliteDB::close()
{
    std::lock_guard<std::mutex> lock(m_mutex);
    if (m_db) {
        sqlite3_close(m_db);
        m_db = nullptr;
    }
    m_initialized = false;
}