#pragma once

#include "../utils/LifetimeBound.hpp"
#include <memory>
#include <optional>
#include <sqlite3.h>
#include <string>
#include <string_view>

struct SQLiteFinalizer {
    void operator()(sqlite3_stmt *ptr) const noexcept { sqlite3_finalize(ptr); }
};

struct SQLiteClose {
    void operator()(sqlite3 *ptr) const noexcept { sqlite3_close(ptr); }
};

struct SQLiteFree {
    void operator()(void *ptr) const noexcept { sqlite3_free(ptr); }
};

using sqlite3_stmt_ptr = std::unique_ptr<sqlite3_stmt, SQLiteFinalizer>;
using sqlite3_db_ptr = std::unique_ptr<sqlite3, SQLiteClose>;
using sqlite3_errmsg_ptr = std::unique_ptr<char, SQLiteFree>;

class SqliteDb;
class SqliteStatement;
class SqliteTxn;

// Lightweight RAII wrapper around sqlite3* and sqlite3_stmt*
class SqliteDb {
  public:
    explicit SqliteDb(std::string_view path);
    [[nodiscard]] sqlite3 *get() const noexcept CPPAPI_LIFETIMEBOUND {
        return db_.get();
    }
    [[nodiscard]] sqlite3_db_ptr &&release() noexcept CPPAPI_LIFETIMEBOUND {
        return std::move(db_);
    }

    [[nodiscard]] auto lastInsertRowId() const -> int64_t {
        return sqlite3_last_insert_rowid(db_.get());
    }

    void exec(std::string_view sql) const;
    SqliteStatement prepare(std::string_view sql,
                            const char *context) const CPPAPI_LIFETIMEBOUND;

  private:
    sqlite3_db_ptr db_;
};

class SqliteStatement {
  public:
    SqliteStatement(sqlite3 *db CPPAPI_LIFETIMEBOUND, sqlite3_stmt_ptr stmt,
                    const char *ctx);

    SqliteStatement &bind(int idx, int value) CPPAPI_LIFETIMEBOUND;
    SqliteStatement &bind(int idx, int64_t value) CPPAPI_LIFETIMEBOUND;
    SqliteStatement &bind(int idx, double value) CPPAPI_LIFETIMEBOUND;
    SqliteStatement &bind(int idx,
                          const std::string &value) CPPAPI_LIFETIMEBOUND;
    SqliteStatement &bind(int idx, const char *value) CPPAPI_LIFETIMEBOUND;
    SqliteStatement &bind(int idx, std::string_view value) CPPAPI_LIFETIMEBOUND;
    SqliteStatement &bind(int idx, const std::optional<std::string_view> &value)
        CPPAPI_LIFETIMEBOUND;

    [[nodiscard]] int step();
    void reset();
    void clear();

    [[nodiscard]] sqlite3_stmt *get() const noexcept CPPAPI_LIFETIMEBOUND {
        return stmt_.get();
    }

  private:
    sqlite3 *db_;
    sqlite3_stmt_ptr stmt_;
    std::string context_;
};

class SqliteTxn {
  public:
    explicit SqliteTxn(const SqliteDb &db CPPAPI_LIFETIMEBOUND);
    ~SqliteTxn();

    void commit();

  private:
    const SqliteDb *db_;
    bool committed_ = false;
};

// Backwards-compatible helpers
void exec_or_throw(sqlite3 *db, const char *sql);
void exec_or_throw(const sqlite3_db_ptr &db, const char *sql);

void check_sqlite_rc(sqlite3 *db, int rc, const char *context);
void check_sqlite_rc(const sqlite3_db_ptr &db, int rc, const char *context);

sqlite3_stmt_ptr prepare_or_throw(sqlite3 *db, const char *sql,
                                  const char *context);
sqlite3_stmt_ptr prepare_or_throw(const sqlite3_db_ptr &db, const char *sql,
                                  const char *context);
