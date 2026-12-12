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

export module cppapiframework.database;

export import cppapiframework.deps.mysql;
import cppapiframework.core;

export {
class GenericDBConnection;

/**
 *@file CSql.hpp
 * @author Fabio Rossini Sluzala ()
 * @brief CSql sql helper header
 * @version 0.1
 *
 * @copyright Copyright (c) 2021
 *
 */


using unique_conn_t = std::unique_ptr<sql::Connection>;
using shared_conn_t = std::shared_ptr<GenericDBConnection>;
using unique_prepstatement_t = std::unique_ptr<sql::PreparedStatement>;
using unique_statement_t = std::unique_ptr<sql::Statement>;
using unique_resultset_t = std::unique_ptr<sql::ResultSet>;

template <class T = unique_statement_t> struct StatementWrapper {
    T stmt;

    void clearParameters() {}

    [[nodiscard]] auto execute(const sql::SQLString &sql) const -> bool {
        return stmt->execute(sql);
    }
    [[nodiscard]] auto execute() const -> bool { return stmt->execute(); }

    [[nodiscard]] auto executeQuery(const sql::SQLString &sql) const
        -> unique_resultset_t {
        return unique_resultset_t(stmt->executeQuery(sql));
    }
    [[nodiscard]] auto executeQuery() const -> unique_resultset_t {
        return unique_resultset_t(stmt->executeQuery());
    }

    [[nodiscard]] auto executeUpdate(const sql::SQLString &sql) const -> int {
        return stmt->executeUpdate(sql);
    }
    [[nodiscard]] auto executeUpdate() const -> int {
        return stmt->executeUpdate();
    }

    [[nodiscard]] auto getMetaData() const -> sql::ResultSetMetaData * {
        return stmt->getMetaData();
    }

    [[nodiscard]] auto getParameterMetaData() const
        -> sql::ParameterMetaData * {
        return stmt->getParameterMetaData();
    }

    [[nodiscard]] auto getMoreResults() const -> bool {
        return stmt->getMoreResults();
    }

    void setBigInt(unsigned int parameterIndex,
                   const sql::SQLString &value) const {
        stmt->setBigInt(parameterIndex, value);
    }

    void setBlob(unsigned int parameterIndex, std::istream *blob) const {
        stmt->setBlob(parameterIndex, blob);
    }

    void setBoolean(unsigned int parameterIndex, bool value) const {
        stmt->setBoolean(parameterIndex, value);
    }

    void setDateTime(unsigned int parameterIndex,
                     const sql::SQLString &value) const {
        stmt->setDateTime(parameterIndex, value);
    }

    void setDouble(unsigned int parameterIndex, double value) const {
        stmt->setDouble(parameterIndex, value);
    }

    void setInt(unsigned int parameterIndex, int32_t value) const {
        stmt->setInt(parameterIndex, value);
    }

    void setUInt(unsigned int parameterIndex, uint32_t value) const {
        stmt->setUInt(parameterIndex, value);
    }

    void setInt64(unsigned int parameterIndex, int64_t value) const {
        stmt->setInt64(parameterIndex, value);
    }

    void setUInt64(unsigned int parameterIndex, uint64_t value) const {
        stmt->setUInt64(parameterIndex, value);
    }

    void setNull(unsigned int parameterIndex, int sqlType) const {
        stmt->setNull(parameterIndex, sqlType);
    }

    void setString(unsigned int parameterIndex,
                   const sql::SQLString &value) const {
        stmt->setString(parameterIndex, value);
    }

    // NOLINTNEXTLINE(hicpp-explicit-conversions)
    StatementWrapper(T sqlstatement) : stmt(std::move(sqlstatement)) {}
    StatementWrapper() = default;
    StatementWrapper(StatementWrapper &&) noexcept = default;
    StatementWrapper(const StatementWrapper &) noexcept = delete;

    auto operator=(StatementWrapper &&) noexcept
        -> StatementWrapper & = default;
    auto operator=(const StatementWrapper &) noexcept
        -> StatementWrapper & = delete;

    ~StatementWrapper() = default;
};

template <class conn_t = unique_conn_t> class RAIIConnectionWrapper {

  public:
    conn_t conn;

    [[nodiscard]] auto prepareStatement(const sql::SQLString &sql) const
        -> StatementWrapper<unique_prepstatement_t> {
        return unique_prepstatement_t(conn->prepareStatement(sql));
    }

    [[nodiscard]] auto prepareStatement(const sql::SQLString &sql,
                                        int autoGeneratedKeys) const
        -> StatementWrapper<unique_prepstatement_t> {
        return unique_prepstatement_t(
            conn->prepareStatement(sql, autoGeneratedKeys));
    }

    [[nodiscard]] auto prepareStatement(const sql::SQLString &sql,
                                        int *columnIndexes) const
        -> StatementWrapper<unique_prepstatement_t> {
        return unique_prepstatement_t(
            conn->prepareStatement(sql, columnIndexes));
    }

    [[nodiscard]] auto prepareStatement(const sql::SQLString &sql,
                                        int resultSetType,
                                        int resultSetConcurrency) const
        -> StatementWrapper<unique_prepstatement_t> {
        return unique_prepstatement_t(
            conn->prepareStatement(sql, resultSetType, resultSetConcurrency));
    }

    [[nodiscard]] auto
    prepareStatement(const sql::SQLString &sql, int resultSetType,
                     int resultSetConcurrency, int resultSetHoldability) const
        -> StatementWrapper<unique_prepstatement_t> {
        return unique_prepstatement_t(conn->prepareStatement(
            sql, resultSetType, resultSetConcurrency, resultSetHoldability));
    }

    template <size_t Narray>
    // NOLINTBEGIN(hicpp-avoid-c-arrays, modernize-avoid-c-arrays)
    [[nodiscard]] auto
    prepareStatement(const sql::SQLString &sql,
                     std::array<sql::SQLString, Narray> columnNames) const
        -> StatementWrapper<unique_prepstatement_t> {
        return unique_prepstatement_t(
            conn->prepareStatement(sql, columnNames.data()));
    }
    // NOLINTEND(hicpp-avoid-c-arrays, modernize-avoid-c-arrays)

    [[nodiscard]] auto createStatement() const
        -> StatementWrapper<unique_statement_t> {
        return unique_statement_t(conn->createStatement());
    }

    RAIIConnectionWrapper() = default;
    explicit RAIIConnectionWrapper(conn_t inConn) : conn(std::move(inConn)) {}

    RAIIConnectionWrapper(RAIIConnectionWrapper &&) noexcept = default;
    RAIIConnectionWrapper(const RAIIConnectionWrapper &) noexcept = default;

    auto operator=(RAIIConnectionWrapper &&) noexcept
        -> RAIIConnectionWrapper & = default;
    auto operator=(const RAIIConnectionWrapper &) noexcept
        -> RAIIConnectionWrapper & = default;

    ~RAIIConnectionWrapper() = default;
};

class CSql {
    std::mutex sqldrvmtx;

    CSql() = default;
    ~CSql() = default;

  public:
    CSql(CSql &&) = delete;
    auto operator=(CSql &&) -> CSql & = delete;
    auto operator=(const CSql &) -> CSql & = delete;

    CSql(const CSql &) = delete;

    static inline auto high_precision_time_to_str(
        std::chrono::high_resolution_clock::time_point timeval) -> std::string {
        std::time_t timet =
            std::chrono::high_resolution_clock::to_time_t(timeval);

        auto mksec = std::chrono::duration_cast<std::chrono::microseconds>(
                         timeval.time_since_epoch())
                         .count();
        mksec %= 1000000;

        std::string str;

        {
            std::array<char, 32> buf{};

            std::tm tmLocal{};

            localtime_r(&timet, &tmLocal);

            size_t strft_res_sz = strftime(buf.data(), buf.size(),
                                           "%Y/%m/%d %H:%M:%S.", &tmLocal);

            str.reserve(28);
            str.append(buf.data(), strft_res_sz);
        }

        {
            std::string mksecstr = std::to_string(mksec);
            size_t mksecsz = mksecstr.size();

            if (mksecsz < 6) {
                {
                    str.append(6 - mksecsz, '0');
                }
            }

            str += mksecstr;
        }

        return str;
    }

    static inline auto system_time_to_str(
        std::optional<std::chrono::system_clock::time_point> timeval)
        -> std::string {
        if (!timeval.has_value()) {
            return {};
        }

        std::time_t timet =
            std::chrono::system_clock::to_time_t(timeval.value());

        std::string str;

        {
            std::array<char, 32> buf{};
            std::tm tmLocal{};

            localtime_r(&timet, &tmLocal);

            size_t strft_res_sz =
                strftime(buf.data(), buf.size(), "%Y/%m/%d %H:%M:%S", &tmLocal);

            str.reserve(28);
            str.append(buf.data(), strft_res_sz);
        }

        return str;
    }

    static auto string_to_system_clock(const std::string &str)
        -> std::optional<std::chrono::system_clock::time_point>;

    /**
     * @brief time_point - now() to seconds
     */
    template <class Tclock>
    static inline auto
    time_point_to_seconds(std::chrono::time_point<Tclock> timeval)
        -> std::chrono::seconds {
        return std::chrono::duration_cast<std::chrono::seconds>(timeval -
                                                                Tclock::now());
    }

    /**
     * @brief returns a sql DATE_ADD(NOW(), INTERVAL input SECOND)
     */
    static inline auto sql_date_add_now_seconds(std::chrono::seconds input)
        -> std::string {
        return "DATE_ADD(NOW(), INTERVAL " + std::to_string(input.count()) +
               " SECOND)";
    }

    auto make_shr_connection_cfg_raii() -> RAIIConnectionWrapper<shared_conn_t>;

    auto make_shr_connection_cfg() -> shared_conn_t;

    /**
     *@brief Conversão genérica de valores de multiplos tipos para string
     *
     */
    class argToString {
        const std::string str;

      public:
        [[nodiscard]] auto getStr() const -> std::string_view { return str; }

        [[nodiscard]] auto size() const { return str.size(); }

        explicit argToString(bool value) : str(value ? "true" : "false") {}

        explicit argToString(const char *istr) : str(istr) {}

        explicit argToString(const std::exception &expt) : str(expt.what()) {}

        explicit argToString(std::string istr) : str(std::move(istr)) {}

        template <class T,
                  typename = std::enable_if_t<std::is_arithmetic<T>::value>>
        explicit argToString(T value) : str(std::to_string(value)) {}

        explicit operator std::string_view() { return str; }
    };

    using field_data_pair_t = std::pair<std::string_view, argToString>;

    // Singleton
    static auto instance() -> CSql &;

    /**
     *@brief Usa a classe CConfig para obter credenciais e gerar uma conexão a
     *um servidor Mysql
     *
     * @return unique_conn_t unique da conexão
     */
    auto make_connection_cfg() -> unique_conn_t;

    auto make_connection_cfg_noschema() -> unique_conn_t;

    auto make_connection_cfg_raii() -> RAIIConnectionWrapper<unique_conn_t>;

    auto make_connection_cfg_noschema_raii()
        -> RAIIConnectionWrapper<unique_conn_t>;

    /**
     *@brief Get the sql drv object. Objeto de driver do sql não é garantido
     *contra concorrência
     *
     * @return sql::mysql::MySQL_Driver* ponteiro
     */
    auto get_sql_drv() -> sql::mysql::MySQL_Driver *;

    static inline auto mysql_cast(sql::Connection *conn)
        -> sql::mysql::MySQL_Connection * {
        auto *mconn = dynamic_cast<sql::mysql::MySQL_Connection *>(conn);

        if (mconn == nullptr) {
            throw std::bad_cast();
        }

        return mconn;
    }

    /**
     *@brief Escape de string para evitar SQL Injection e inserir corretamente
     *strings com caracteres não textuais
     *
     * @param conn unique de conexão ao banco
     * @param val valor a ser escapado
     * @param null_if_empty retorna o texto NULL se a strng estiver vazia
     * @return std::string resultado do escape
     */
    static inline auto escape(sql::mysql::MySQL_Connection *conn,
                              const std::string &val,
                              bool null_if_empty = false) -> std::string {
        if (conn == nullptr) {
            {
                throw std::invalid_argument("Resource is null");
            }
        }

        if (null_if_empty && val.empty()) {
            return "NULL";
        }

        return {conn->escapeString(val)};
    }

    /**
     *@brief Performs escape of special characters in string to use in sql
     *queries
     *
     * @param conn the mysql connection pointer
     * @param val string value to escape
     * @param null_if_empty return NULL if the string is empty
     * @return std::string
     */
    static inline auto esc_add_q(sql::mysql::MySQL_Connection *conn,
                                 const std::string &val,
                                 bool null_if_empty = false) -> std::string {
        if (conn == nullptr) {
            {
                throw std::invalid_argument("Resource is null");
            }
        }

        if (null_if_empty && val.empty()) {
            return "NULL";
        }

        std::string result;
        result.reserve(val.size() + 2);

        result = "'";
        result += conn->escapeString(val);
        result += "'";

        return result;
    }

    /**
     *@brief Adiciona função UNHEX() de SQL em uma string
     *
     * @param conn conexão ao banco de dados
     * @param val string
     * @param null_if_empty retornar NULL se o val for vazio
     * @return std::string
     */
    static inline auto
    escape_add_qwith_unhex(sql::mysql::MySQL_Connection *conn,
                           const std::string &val, bool null_if_empty = false)
        -> std::string {
        if (conn == nullptr) {
            {
                throw std::invalid_argument("Resource is null");
            }
        }

        if (null_if_empty && val.empty()) {
            return "NULL";
        }

        std::string result;
        result.reserve(val.size() + 9);

        result = "UNHEX('";
        result += conn->escapeString(val);
        result += "')";

        return result;
    }

    template <class... Types, size_t N>
    static inline constexpr void build_generic_insert_query(
        std::string &fullquery, const std::string_view table_name,
        std::array<field_data_pair_t, N> const &fielddata) noexcept {
        {
            size_t fieldListSize = 0;
            size_t fieldDataSize = 0;

            for (const auto &arg : fielddata) {
                fieldListSize += arg.first.size() + 2;
                fieldDataSize += arg.second.size() + 2;
            }

            const size_t FINAL_QUERY_SIZE =
                (sizeof("INSERT INTO () VALUES ();") + table_name.size() +
                 fieldListSize + fieldDataSize); /*"(" + fieldList + ") VALUES
                                                    (" + fieldData + ")"*/

            if ((fullquery.capacity() - fullquery.size()) < FINAL_QUERY_SIZE) {
                fullquery.reserve(FINAL_QUERY_SIZE);
            }
        }

        bool firstList = true;

        {
            fullquery += "INSERT INTO ";
            fullquery += table_name;
            fullquery += "(";
            for (const auto &arg : fielddata) {
                if (!firstList) {
                    fullquery += ", ";
                }

                fullquery += arg.first;
                firstList = false;
            }
            fullquery += ") VALUES (";
        }

        {
            firstList = true;

            for (const auto &arg : fielddata) {
                if (!firstList) {
                    fullquery += ", ";
                }

                fullquery += arg.second.getStr();
                firstList = false;
            }
            fullquery += ")";
        }
    }

    static auto get_insert_query_size(std::string_view table_name,
                                      const Poco::JSON::Object::Ptr &fielddata)
        -> size_t {
        size_t fieldListSize = 0;
        size_t fieldDataSize = 0;

        for (const auto &arg : *fielddata) {
            fieldListSize += arg.first.size() + 2;
            fieldDataSize +=
                arg.second.size() + (arg.second.isString() ? 4 : 2);
        }

        const size_t FINAL_QUERY_SIZE =
            (sizeof("INSERT INTO () VALUES ();") + table_name.size() +
             fieldListSize + fieldDataSize); /*"(" + fieldList + ") VALUES (" +
                                                fieldData + ")"*/

        return FINAL_QUERY_SIZE;
    }

    static auto
    append_comma_separed_fields(std::string &fullquery,
                                const Poco::JSON::Object::Ptr &fielddata) {
        bool firstList = true;

        for (const auto &arg : *fielddata) {
            if (!firstList) {
                fullquery += ", ";
            }

            fullquery += arg.first;
            firstList = false;
        }
    }

    static auto
    append_comma_separed_values(std::string &fullquery,
                                const Poco::JSON::Object::Ptr &fielddata,
                                sql::mysql::MySQL_Connection *mscon) {
        bool firstList = true;

        for (const auto &arg : *fielddata) {
            if (!firstList) {
                fullquery += ", ";
            }

            if (arg.second.isNumeric()) {
                fullquery += arg.second.toString();
            } else {
                fullquery += esc_add_q(mscon, arg.second.toString());
            }
            firstList = false;
        }
    }

    static auto should_resize_string(size_t desired_size, std::string &str)
        -> bool {
        return (str.capacity() - str.size()) < desired_size;
    }

    static void
    build_generic_insert_query_json(std::string &fullquery,
                                    std::string_view table_name,
                                    const Poco::JSON::Object::Ptr &fielddata,
                                    sql::mysql::MySQL_Connection *mscon) {
        size_t FINAL_QUERY_SIZE = get_insert_query_size(table_name, fielddata);

        if (should_resize_string(FINAL_QUERY_SIZE, fullquery)) {
            fullquery.reserve(FINAL_QUERY_SIZE);
        }

        fullquery += "INSERT INTO ";
        fullquery += table_name;
        fullquery += "(";

        append_comma_separed_fields(fullquery, fielddata);

        fullquery += ") VALUES (";

        append_comma_separed_values(fullquery, fielddata, mscon);

        fullquery += ")";
    }

    static auto inline get_last_inserted_id(unique_statement_t &stmt)
        -> uint64_t {
        unique_resultset_t results(
            stmt->executeQuery("SELECT LAST_INSERT_ID() as id;"));

        if (!results->next()) {
            return 0;
        }

        return results->getUInt64("id");
    }
};

namespace Database {
class DBMigrate;

class Migration {
    friend class DBMigrate;

  public:
    auto operator=(const Migration &) -> Migration & = delete;
    auto operator=(Migration &&) -> Migration & = default;
    Migration(const Migration &) = delete;
    Migration(Migration &&) = default;
    Migration() = default;

    virtual void migrate() = 0;
    virtual void rollback() = 0;

    virtual ~Migration();

    virtual void setConnection(sql::Connection *conn) { dbConnection = conn; }
    virtual void setQueryBuildBuffer(std::string *buffer) {
        queryBuildBuffer = buffer;
    }

    virtual void setMigrationName(const std::string &name) {
        migrationName = name;
    }

    virtual void resetTmp() {
        dbConnection = nullptr;
        queryBuildBuffer = nullptr;
        statement.reset();
    }

    virtual void begin() {
        if (dbConnection == nullptr) {
            throw std::runtime_error("No connection");
        }

        if (queryBuildBuffer == nullptr) {
            throw std::runtime_error("No query buffer");
        }

        auto &queryBuffer = *queryBuildBuffer;
        queryBuffer.clear();

        statement = unique_statement_t(dbConnection->createStatement());

        if (!statement) {
            throw std::runtime_error("No statement");
        }

        statement->execute("BEGIN;");
    }

    virtual void commit() {
        if (!statement || (dbConnection == nullptr)) {
            throw std::runtime_error("No connection or statement");
        }

        statement->execute("COMMIT;");
        dbConnection->commit();
    }

  protected:
    sql::Connection *dbConnection{nullptr};
    std::string *queryBuildBuffer{nullptr};
    std::string migrationName;
    unique_statement_t statement;
};
} // namespace Database

/**
 *@file DBMigrate.hpp
 * @author Fabio Rossini Sluzala ()
 * @brief Cria uma tabela migrations no db e efetua migrações de comandos SQL,
 *tentando manter compatibilidade com o Laravel
 * @version 0.1
 * @date 2021-08-21
 *
 * @copyright Copyright (c) 2021
 *
 */


namespace Database {

/**
 *@brief dados de conexão com o banco de dados
 *
 */
struct DatabaseAddress {
    std::string host;
    std::string db;
    std::string user;
    std::string pwd;
};

class DBMigrate {
    std::map<std::string, std::shared_ptr<Migration>> migration_list;
    DatabaseAddress databaseInfo;

    DBMigrate() = default;

  public:
    /**
     *@brief Set the connection info object
     *
     * @param conn_info dados da conexão com o banco de dados
     */
    void set_connection_info(const DatabaseAddress &conn_info) {
        databaseInfo = conn_info;
    }

    /**
     *@brief Cria a tabela migrations se não existir
     *
     */
    void init_migration_table();

    /**
     *@brief Apaga todas as tabelas desse db
     *
     */
    void drop_all();

    /**
     *@brief Adiciona uma migração para a lista a ser migrada
     *
     * @param name nome da migração de preferência seguindo o estilo do laravel
     *(nome do arquivo de migration sem o .php)
     * @param data comando sql para migração
     */
    void push_migration(const std::string &name,
                        std::shared_ptr<Migration> data);

    /**
     *@brief Roda a lista de migrações
     *
     */
    void run();

    /**
     *@brief Objeto singleton da classe de migração
     *
     * @return DBMigrate& objeto
     */
    static auto singleton() -> DBMigrate &;

  private:
    static void migrate(const std::shared_ptr<Migration> &migration,
                        unique_conn_t &conn, std::string &query,
                        std::string &migrationName);
};
} // namespace Database
}
