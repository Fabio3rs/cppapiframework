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

module cppapiframework.redis;

import cppapiframework.core;
import cppapiframework.json;

auto RedisService::default_inst() -> RedisService & {
    static RedisService instance;
    return instance;
}

RedisService::RedisService(size_t poolsize, std::string HostAddr, int port,
                           std::string pwd)
    : pool(poolsize) {
    auto &config = CConfig::config();
    if (HostAddr.empty()) {
        HostAddr = config.at("REDIS_HOST", "127.0.0.1");
    }

    if (port == 0) {
        try {
            port = std::stoi(config.at("REDIS_PORT", "6379"));
        } catch (const std::exception &ex) {
            std::cerr << "Invalid REDIS_PORT, error: " << ex.what()
                      << " data: " << config.at("REDIS_PORT") << std::endl;
            port = 6379;
        }
    }

    if (pwd.empty()) {
        pwd = config.at("REDIS_PASSWORD", "");
    }

    replicaList.push_back({std::move(HostAddr), port});

    password = std::move(pwd);
}

RedisService::RedisService(size_t poolsize,
                           std::vector<RedisServiceAddress> replicas,
                           std::string pwd)
    : pool(poolsize), replicaList(std::move(replicas)) {
    password = std::move(pwd);
}

auto RedisService::blpop(Poco::Redis::Client &cli,
                         const std::vector<std::string> &lista, int64_t timeout)
    -> std::optional<std::pair<std::string, std::string>> {
    std::optional<std::pair<std::string, std::string>> redisElement;

    auto result = cli.execute<Poco::Redis::Array>(
        Poco::Redis::Command::blpop(lista, timeout));

    if (result.isNull()) {
        return redisElement;
    }

    redisElement = {result.get<Poco::Redis::BulkString>(0).value(),
                    result.get<Poco::Redis::BulkString>(1).value()};

    return redisElement;
}

auto RedisService::blpop(const std::vector<std::string> &lista, int64_t timeout)
    -> std::optional<std::pair<std::string, std::string>> {
    auto connection = get_connection();

    if (!connection) {
        return std::nullopt;
    }

    return blpop(*connection, lista, timeout);
}

auto RedisService::setJson(Poco::Redis::Client &inst,
                           const std::string &key_name,
                           const Poco::Dynamic::Var &var, int key_expire)
    -> std::string {
    Poco::Redis::Command setcmd = Poco::Redis::Command::set(
        key_name, PocoJsonStringify::JsonToString(var), true);

    if (key_expire > 0) {
        setcmd << "EX" << std::to_string(key_expire);
    }

    return inst.execute<std::string>(setcmd);
}
