#pragma once

#include <string>
#include <map>
#include <sqlite3.h>
#include <mutex>

class SqliteDB
{
public:
    static SqliteDB* getInstance();

    // Init is safe to call many times; a second call is a no-op.
    bool init(const std::string& dbPath);
    // Returns true when the data was stored. Data is also kept in memory when
    // SQLite is not open yet or a write fails, so a later read still finds it.
    bool setDBData(const std::string& gameType, long long userId, int subKey, const std::string& data);
    std::string getDBData(const std::string& gameType, long long userId, int subKey, bool& found);
    // Number of rows held only in memory (not yet written to SQLite).
    size_t pendingCount();
    void close();

private:
    SqliteDB();
    ~SqliteDB();

    bool writeLocked(const std::string& gameType, long long userId, int subKey, const std::string& data);
    bool flushLocked();

    sqlite3* m_db;
    std::mutex m_mutex;
    bool m_initialized;
    bool m_openFailureLogged;
    std::map<std::string, std::string> m_memory; // key -> data, fallback store
};
