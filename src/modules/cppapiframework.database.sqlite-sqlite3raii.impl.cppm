module;

#include <Poco/Base64Encoder.h>
#include <Poco/Crypto/DigestEngine.h>
#include <Poco/Dynamic/Var.h>
#include <Poco/Dynamic/VarHolder.h>
#include <Poco/HMACEngine.h>
#include <Poco/JSON/Array.h>
#include <Poco/JSON/JSON.h>
#include <Poco/JSON/Object.h>
#include <Poco/JSON/ParseHandler.h>
#include <Poco/JSON/Parser.h>
#include <Poco/Net/ConsoleCertificateHandler.h>
#include <Poco/Net/HTMLForm.h>
#include <Poco/Net/HTTPClientSession.h>
#include <Poco/Net/HTTPRequest.h>
#include <Poco/Net/HTTPRequestHandler.h>
#include <Poco/Net/HTTPResponse.h>
#include <Poco/Net/HTTPSClientSession.h>
#include <Poco/Net/KeyConsoleHandler.h>
#include <Poco/Net/MailMessage.h>
#include <Poco/Net/Net.h>
#include <Poco/Net/NetSSL.h>
#include <Poco/Net/SSLManager.h>
#include <Poco/Nullable.h>
#include <Poco/ObjectPool.h>
#include <Poco/Redis/Client.h>
#include <Poco/Redis/Command.h>
#include <Poco/Redis/Redis.h>
#include <Poco/Redis/Type.h>
#include <Poco/SHA1Engine.h>
#include <Poco/StreamCopier.h>
#include <Poco/URI.h>
#include <Poco/UUID.h>
#include <Poco/UUIDGenerator.h>
#include <algorithm>
#include <array>
#include <atomic>
#include <bitset>
#include <cctype>
#include <charconv>
#include <chrono>
#include <condition_variable>
#include <cppconn/driver.h>
#include <cppconn/exception.h>
#include <cppconn/prepared_statement.h>
#include <cppconn/resultset.h>
#include <cppconn/statement.h>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <deque>
#include <exception>
#include <filesystem>
#include <format>
#include <fstream>
#include <functional>
#include <iomanip>
#include <ios>
#include <iostream>
#include <iterator>
#include <limits>
#include <map>
#include <memory>
#include <mutex>
#include <mysql_connection.h>
#include <mysql_driver.h>
#include <optional>
#include <ostream>
#include <pistache/endpoint.h>
#include <pistache/http.h>
#include <pistache/net.h>
#include <pistache/peer.h>
#include <pistache/router.h>
#include <queue>
#include <random>
#include <ranges>
#include <regex>
#include <sqlite3.h>
#include <sstream>
#include <stack>
#include <stdexcept>
#include <string>
#include <string_view>
#include <thread>
#include <tuple>
#include <type_traits>
#include <unistd.h>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <variant>
#include <vector>
#include <version>

module cppapiframework.database.sqlite;


#if __cplusplus >= 202302L
using std::out_ptr;
#else
template <class T, class Deleter> struct out_ptr {
    T *ptrtmp{};                                               // NOLINT
    std::unique_ptr<T, Deleter> *inptr{};                      // NOLINT
    out_ptr(std::unique_ptr<T, Deleter> &ptr) : inptr(&ptr) {} // NOLINT

    operator T **() { return &ptrtmp; } // NOLINT

    ~out_ptr() { inptr->reset(ptrtmp); }
};

// Deduction guide to suppress "may not intend to support class template
// argument deduction" warning on some compilers.
template <class T, class Deleter>
out_ptr(std::unique_ptr<T, Deleter> &) -> out_ptr<T, Deleter>;

#endif

namespace {
[[noreturn]] inline void throw_with_errmsg(sqlite3 *db, const char *context) {
    const char *errmsg = sqlite3_errmsg(db);
    throw std::runtime_error(
        std::format("{}: {}", context,
                    (errmsg != nullptr) ? errmsg : "unknown sqlite error"));
}
} // namespace

// --- SqliteDb ---------------------------------------------------------------

SqliteDb::SqliteDb(std::string_view path) {
    sqlite3 *raw_db = nullptr;
    if (sqlite3_open(std::string{path}.c_str(), &raw_db) != SQLITE_OK) {
        throw_with_errmsg(raw_db, "sqlite3_open");
    }
    db_.reset(raw_db);

    // Use WAL for better writer/reader concurrency.
    exec("PRAGMA journal_mode=WAL;");
    exec("PRAGMA foreign_keys = ON;");
}

void SqliteDb::exec(std::string_view sql) const {
    sqlite3_errmsg_ptr errmsg;
    const int rc = sqlite3_exec(db_.get(), std::string{sql}.c_str(), nullptr,
                                nullptr, out_ptr(errmsg));
    if (rc != SQLITE_OK) {
        std::string msg = errmsg ? errmsg.get() : "unknown sqlite error";
        throw std::runtime_error(msg);
    }
}

SqliteStatement SqliteDb::prepare(std::string_view sql,
                                  const char *context) const {
    sqlite3_stmt_ptr stmt;
    const int rc = sqlite3_prepare_v2(db_.get(), std::string{sql}.c_str(), -1,
                                      out_ptr(stmt), nullptr);
    check_sqlite_rc(db_, rc, context);
    return SqliteStatement{db_.get(), std::move(stmt), context};
}

// --- SqliteStatement --------------------------------------------------------

SqliteStatement::SqliteStatement(sqlite3 *db, sqlite3_stmt_ptr stmt,
                                 const char *ctx)
    : db_(db), stmt_(std::move(stmt)), context_((ctx != nullptr) ? ctx : "") {}

SqliteStatement &SqliteStatement::bind(int idx, int value) {
    check_sqlite_rc(db_, sqlite3_bind_int(stmt_.get(), idx, value),
                    context_.c_str());
    return *this;
}

SqliteStatement &SqliteStatement::bind(int idx, const std::string &value) {
    return bind(idx, std::string_view{value});
}

SqliteStatement &SqliteStatement::bind(int idx, const char *value) {
    return bind(idx, std::string_view{(value != nullptr) ? value : ""});
}

SqliteStatement &SqliteStatement::bind(int idx, int64_t value) {
    check_sqlite_rc(db_, sqlite3_bind_int64(stmt_.get(), idx, value),
                    context_.c_str());
    return *this;
}

SqliteStatement &SqliteStatement::bind(int idx, double value) {
    check_sqlite_rc(db_, sqlite3_bind_double(stmt_.get(), idx, value),
                    context_.c_str());
    return *this;
}

SqliteStatement &SqliteStatement::bind(int idx, std::string_view value) {
    check_sqlite_rc(db_,
                    sqlite3_bind_text(stmt_.get(), idx, value.data(),
                                      static_cast<int>(value.size()),
                                      SQLITE_TRANSIENT),
                    context_.c_str());
    return *this;
}

SqliteStatement &
SqliteStatement::bind(int idx, const std::optional<std::string_view> &value) {
    if (value.has_value()) {
        return bind(idx, *value);
    }
    check_sqlite_rc(db_, sqlite3_bind_null(stmt_.get(), idx), context_.c_str());
    return *this;
}

int SqliteStatement::step() {
    const int rc = sqlite3_step(stmt_.get());
    if (rc != SQLITE_ROW && rc != SQLITE_DONE) {
        check_sqlite_rc(db_, rc, context_.c_str());
    }
    return rc;
}

void SqliteStatement::reset() {
    check_sqlite_rc(db_, sqlite3_reset(stmt_.get()), context_.c_str());
}

void SqliteStatement::clear() {
    check_sqlite_rc(db_, sqlite3_clear_bindings(stmt_.get()), context_.c_str());
}

// --- SqliteTxn --------------------------------------------------------------

SqliteTxn::SqliteTxn(const SqliteDb &db) : db_(&db) { db_->exec("BEGIN;"); }

SqliteTxn::~SqliteTxn() {
    if (!committed_ && db_ != nullptr) {
        try {
            db_->exec("ROLLBACK;");
        } catch (...) { // NOLINT
            // swallow in destructor
        }
    }
}

void SqliteTxn::commit() {
    if (db_ == nullptr) {
        throw std::runtime_error(
            "SqliteTxn: commit() called on moved-from object");
    }

    db_->exec("COMMIT;");
    committed_ = true;
}

// --- Legacy helpers ---------------------------------------------------------

void exec_or_throw(sqlite3 *db, const char *sql) {
    sqlite3_errmsg_ptr errmsg;
    const int rc = sqlite3_exec(db, sql, nullptr, nullptr, out_ptr(errmsg));
    if (rc != SQLITE_OK) {
        std::string msg = errmsg ? errmsg.get() : "unknown sqlite error";
        throw std::runtime_error(msg);
    }
}

void exec_or_throw(const sqlite3_db_ptr &db, const char *sql) {
    exec_or_throw(db.get(), sql);
}

void check_sqlite_rc(sqlite3 *db, int rc, const char *context) {
    if (rc == SQLITE_OK || rc == SQLITE_ROW || rc == SQLITE_DONE) {
        return;
    }

    throw_with_errmsg(db, context);
}

void check_sqlite_rc(const sqlite3_db_ptr &db, int rc, const char *context) {
    check_sqlite_rc(db.get(), rc, context);
}

sqlite3_stmt_ptr prepare_or_throw(sqlite3 *db, const char *sql,
                                  const char *context) {
    sqlite3_stmt_ptr stmt;
    const int rc = sqlite3_prepare_v2(db, sql, -1, out_ptr(stmt), nullptr);
    check_sqlite_rc(db, rc, context);
    return stmt;
}

sqlite3_stmt_ptr prepare_or_throw(const sqlite3_db_ptr &db, const char *sql,
                                  const char *context) {
    return prepare_or_throw(db.get(), sql, context);
}
