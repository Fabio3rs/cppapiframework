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

module cppapiframework.database;


namespace Database {
static auto connect_db(const DatabaseAddress &info) {
    sql::mysql::MySQL_Driver *driver = CSql::instance().get_sql_drv();

    unique_conn_t con;

    con = unique_conn_t(driver->connect(info.host, info.user, info.pwd));
    con->setSchema(info.db);

    return con;
}

auto DBMigrate::singleton() -> DBMigrate & {
    static DBMigrate instance;
    return instance;
}

void DBMigrate::init_migration_table() {
    auto conn = connect_db(databaseInfo);
    std::string query =
        "CREATE TABLE IF NOT EXISTS `migrations` (   `id` int(10) unsigned NOT "
        "NULL "
        "AUTO_INCREMENT,   `migration` varchar(255) COLLATE utf8mb4_unicode_ci "
        "NOT "
        "NULL,   `batch` int(11) NOT NULL,   PRIMARY KEY (`id`) ) "
        "ENGINE=InnoDB "
        "AUTO_INCREMENT=2 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;";

    auto ssmt = unique_statement_t(conn->createStatement());

    ssmt->execute(query);
}

void DBMigrate::drop_all() {
    /**
     *@brief Unimplemented
     *
     */
}

void DBMigrate::push_migration(const std::string &name,
                               std::shared_ptr<Migration> data) {
    migration_list[name] = std::move(data);
}

static void
build_insert_migration_query(std::string &query, const std::string &migration,
                             sql::mysql::MySQL_Connection *msqlconn) {
    using pfd = CSql::field_data_pair_t;
    query.clear();
    CSql::build_generic_insert_query(
        query, "migrations",
        std::array{pfd{"migration", CSql::esc_add_q(msqlconn, migration)},
                   pfd{"batch", 1}});

    query += ";";
}

void DBMigrate::migrate(const std::shared_ptr<Migration> &migration,
                        unique_conn_t &conn, std::string &query,
                        std::string &migrationName) {
    migration->setConnection(conn.get());
    migration->setQueryBuildBuffer(&query);
    migration->setMigrationName(migrationName);

    migration->begin();
    migration->migrate();

    query.clear();
    build_insert_migration_query(query, migrationName,
                                 CSql::mysql_cast(conn.get()));
    migration->statement->execute(query);
    migration->commit();

    migration->resetTmp();
}

static auto is_migrated(const std::string &name, unique_conn_t &conn) -> bool {
    std::unique_ptr<sql::PreparedStatement> stmnt(
        conn->prepareStatement("SELECT COUNT(id) as nmigration FROM migrations "
                               "WHERE migration = ? LIMIT 1"));

    stmnt->setString(1, name);
    auto res = unique_resultset_t(stmnt->executeQuery());

    if (!res->next()) {
        return false;
    }

    return res->getUInt64("nmigration") != 0;
}

void DBMigrate::run() {
    auto conn = connect_db(databaseInfo);
    conn->setAutoCommit(false);

    std::string query;
    query.reserve(512);

    for (auto &migrating : migration_list) {
        if (is_migrated(migrating.first, conn)) {
            continue;
        }

        std::string migrationName = migrating.first;
        std::cout << "\033[33mMigrating:\033[39m " << migrationName
                  << std::endl;
        auto &migration = migrating.second;

        try {
            migrate(migration, conn, query, migrationName);
            std::cout << "\033[32mMigrated:\033[39m " << migrationName
                      << std::endl;
        } catch (const std::exception &e) {
            std::cerr << "\033[31mMigration failed:\033[39m " << migrationName
                      << ": " << e.what() << '\n';
            std::cerr << "DEBUG QUERY: " << query << std::endl;
            migration->resetTmp();
            throw;
        }
    }
}
} // namespace Database
