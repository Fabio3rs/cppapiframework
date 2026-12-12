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

export module cppapiframework.database.sqlite;


export {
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
    [[nodiscard]] sqlite3 *get() const noexcept { return db_.get(); }
    [[nodiscard]] sqlite3_db_ptr &&release() noexcept { return std::move(db_); }

    [[nodiscard]] auto lastInsertRowId() const -> int64_t {
        return sqlite3_last_insert_rowid(db_.get());
    }

    void exec(std::string_view sql) const;
    SqliteStatement prepare(std::string_view sql, const char *context) const;

  private:
    sqlite3_db_ptr db_;
};

class SqliteStatement {
  public:
    SqliteStatement(sqlite3 *db, sqlite3_stmt_ptr stmt, const char *ctx);

    SqliteStatement &bind(int idx, int value);
    SqliteStatement &bind(int idx, int64_t value);
    SqliteStatement &bind(int idx, double value);
    SqliteStatement &bind(int idx, const std::string &value);
    SqliteStatement &bind(int idx, const char *value);
    SqliteStatement &bind(int idx, std::string_view value);
    SqliteStatement &bind(int idx,
                          const std::optional<std::string_view> &value);

    [[nodiscard]] int step();
    void reset();
    void clear();

    [[nodiscard]] sqlite3_stmt *get() const noexcept { return stmt_.get(); }

  private:
    sqlite3 *db_;
    sqlite3_stmt_ptr stmt_;
    std::string context_;
};

class SqliteTxn {
  public:
    explicit SqliteTxn(const SqliteDb &db);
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
}
