#pragma once
#include <sqlite3.h>
#include <vector>
#include <string>
#include <memory>
#include <stdexcept>
using Row = std::vector<std::string>;
using Rows = std::vector<Row>;

class Database {
    sqlite3* db = nullptr;
    void check(int code) {
        if (code != 0) throw std::runtime_error(sqlite3_errmsg(db));
    }
public:
    Database() { check(sqlite3_open("club.db", &db)); }
    Database(const Database&) = delete;
    ~Database() { sqlite3_close(db); }
    void script(const std::string& sql) {
        check(sqlite3_exec(db, sql.c_str(), nullptr, nullptr, nullptr));
    }
    Rows query(const std::string& sql, const Row& args = {}) {
        sqlite3_stmt* raw = nullptr;
        check(sqlite3_prepare_v2(db, sql.c_str(), -1, &raw, nullptr));
        std::unique_ptr<sqlite3_stmt, decltype(&sqlite3_finalize)> stmt(raw, sqlite3_finalize);
        int i = 0;
        for (auto& arg : args)
            check(sqlite3_bind_text(raw, ++i, arg.c_str(), -1, SQLITE_TRANSIENT));
        Rows rows;
        int code;
        while ((code = sqlite3_step(raw)) == SQLITE_ROW) {
            Row row;
            for (int j=0; j<sqlite3_column_count(raw); ++j) {
                auto p = sqlite3_column_text(raw,j);
                row.emplace_back(p ? reinterpret_cast<const char*>(p) : "∞");
            }
            rows.push_back(row);
        }
        if (code != SQLITE_DONE) check(code);
        return rows;
    }
};
