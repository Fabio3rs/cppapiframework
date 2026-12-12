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

import cppapiframework.core;

/**
 *@file CSql.cpp
 * @author Fabio Rossini Sluzala ()
 * @brief CSql sql helper definitions
 * @version 0.1
 * @date 2021-05-16
 *
 * @copyright Copyright (c) 2021
 *
 */


auto CSql::instance() -> CSql & {
    static CSql sql;
    return sql;
}

auto CSql::string_to_system_clock(const std::string &str)
    -> std::optional<std::chrono::system_clock::time_point> {

    if (str.empty()) {
        return std::nullopt;
    }

    std::tm timestruct = {};
    std::stringstream sstr(str);
    sstr >> std::get_time(&timestruct, "%Y-%m-%d %H:%M:%S");
    return std::chrono::system_clock::from_time_t(std::mktime(&timestruct));
}

auto CSql::make_shr_connection_cfg() -> shared_conn_t {
    auto &conf = CConfig::config();

    // std::lock_guard<std::mutex> lck(sqldrvmtx);
    sql::mysql::MySQL_Driver *driver = get_sql_drv();

    std::shared_ptr<sql::Connection> con;

    con = std::shared_ptr<sql::Connection>(driver->connect(
        conf["MYSQL_HOST"], conf["MYSQL_USER"], conf["MYSQL_PASSWORD"]));
    con->setSchema(conf["MYSQL_DATABASE"]);

    return std::reinterpret_pointer_cast<GenericDBConnection>(con);
}

auto CSql::make_connection_cfg() -> unique_conn_t {
    auto &conf = CConfig::config();
    sql::mysql::MySQL_Driver *driver = get_sql_drv();

    unique_conn_t con;

    con = unique_conn_t(driver->connect(conf["MYSQL_HOST"], conf["MYSQL_USER"],
                                        conf["MYSQL_PASSWORD"]));
    con->setSchema(conf["MYSQL_DATABASE"]);

    return con;
}

auto CSql::make_connection_cfg_noschema() -> unique_conn_t {
    auto &conf = CConfig::config();
    sql::mysql::MySQL_Driver *driver = get_sql_drv();

    unique_conn_t con;
    con = unique_conn_t(driver->connect(conf["MYSQL_HOST"], conf["MYSQL_USER"],
                                        conf["MYSQL_PASSWORD"]));
    return con;
}

auto CSql::make_shr_connection_cfg_raii()
    -> RAIIConnectionWrapper<shared_conn_t> {
    auto &conf = CConfig::config();

    // std::lock_guard<std::mutex> lck(sqldrvmtx);
    sql::mysql::MySQL_Driver *driver = get_sql_drv();

    std::shared_ptr<sql::Connection> con;

    con = std::shared_ptr<sql::Connection>(driver->connect(
        conf["MYSQL_HOST"], conf["MYSQL_USER"], conf["MYSQL_PASSWORD"]));
    con->setSchema(conf["MYSQL_DATABASE"]);

    return RAIIConnectionWrapper<shared_conn_t>(
        std::reinterpret_pointer_cast<GenericDBConnection>(con));
}

auto CSql::make_connection_cfg_raii() -> RAIIConnectionWrapper<unique_conn_t> {
    auto &conf = CConfig::config();
    sql::mysql::MySQL_Driver *driver = get_sql_drv();

    unique_conn_t con;

    con = unique_conn_t(driver->connect(conf["MYSQL_HOST"], conf["MYSQL_USER"],
                                        conf["MYSQL_PASSWORD"]));
    con->setSchema(conf["MYSQL_DATABASE"]);

    return RAIIConnectionWrapper<unique_conn_t>(std::move(con));
}

auto CSql::make_connection_cfg_noschema_raii()
    -> RAIIConnectionWrapper<unique_conn_t> {
    auto &conf = CConfig::config();
    sql::mysql::MySQL_Driver *driver = get_sql_drv();

    unique_conn_t con;
    con = unique_conn_t(driver->connect(conf["MYSQL_HOST"], conf["MYSQL_USER"],
                                        conf["MYSQL_PASSWORD"]));
    return RAIIConnectionWrapper<unique_conn_t>(std::move(con));
}

auto CSql::get_sql_drv() -> sql::mysql::MySQL_Driver * {
    /* get_driver_instance() is not thread safe */
    std::lock_guard<std::mutex> lck(sqldrvmtx);
    return sql::mysql::get_mysql_driver_instance();
}
