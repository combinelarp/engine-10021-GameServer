#pragma once

#include <string>
#include <sqlite3.h>
#include <mutex>

class SqliteDB
{
public:
    static SqliteDB* getInstance();

    bool init(const std::string& dbPath);
    bool setDBData(const std::string& gameType, long long userId, int subKey, const std::string& data);
    std::string getDBData(const std::string& gameType, long long userId, int subKey, bool& found);
    void close();

private:
    SqliteDB();
    ~SqliteDB();

    sqlite3* m_db;
    std::mutex m_mutex;
    bool m_initialized;
};