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

module cppapiframework.queues;

import cppapiframework.redis;

namespace {
auto RedisToBulkString(const Poco::Redis::RedisType::Ptr &element)
    -> Poco::Redis::BulkString {
    if (Poco::Redis::RedisTypeTraits<Poco::Redis::BulkString>::TypeId ==
        element->type()) {
        const auto *concrete =
            dynamic_cast<const Poco::Redis::Type<Poco::Redis::BulkString> *>(
                element.get());
        if (concrete != nullptr) {
            return concrete->value();
        }
    }

    throw std::bad_cast();
}
} // namespace

void RedisQueue::push(const std::string &queue, const std::string &data) {
    RedisService::default_inst().rpush({aliasname + queue, data});
}

void RedisQueue::pushToLater(const std::string &queue, const std::string &data,
                             std::chrono::system_clock::time_point timep) {
    auto conn = RedisService::default_inst().get_connection();

    if (!conn) {
        throw std::runtime_error("Redis connection failed");
    }

    Poco::Redis::Command cmd("zadd");

    cmd << (aliasname + queue + ":later");
    cmd << std::to_string(std::chrono::system_clock::to_time_t(timep));
    cmd << data;

    if (conn->execute<int64_t>(cmd) == 0) {
        throw std::runtime_error("Job not added");
    }
}

auto RedisQueue::getFullQueue(const std::string &queue) const
    -> std::vector<std::string> {
    auto conn = RedisService::default_inst().get_connection();

    if (!conn) {
        return {};
    }
    Poco::Redis::Command cmd("lrange");
    cmd << queue << "0"
        << "9999999";

    auto resp = conn->execute<Poco::Redis::Array>(cmd);

    std::vector<std::string> result;
    result.reserve(resp.size());

    std::back_insert_iterator<decltype(result)> out(result);

    std::transform(resp.begin(), resp.end(), out,
                   [](const Poco::Redis::RedisType::Ptr &val) {
                       return RedisToBulkString(val).value({});
                   });

    return result;
}

auto RedisQueue::pop(const std::string &queue, int timeout)
    -> std::optional<std::string> {
    auto conn = RedisService::default_inst().get_connection();

    if (!conn) {
        return std::nullopt;
    }

    auto defaultQueue = aliasname + queue;
    auto ret = RedisService::blpop(*conn, {defaultQueue}, timeout);
    if (ret) {
        return {ret.value().second};
    }

    std::string popScript = R"lua(
local expired = redis.call('zrangebyscore', KEYS[1], '-inf', ARGV[1], 'LIMIT', 0, 1)

if (expired ~= nil) and #expired > 0 then
    redis.call('zremrangebyrank', KEYS[1], 0, 0)
end

return expired
)lua";

    auto now = std::to_string(time(nullptr));
    auto laterQueue = (defaultQueue + ":later");

    auto result = RedisService::eval<Poco::Redis::Array>(*conn, popScript,
                                                         {laterQueue}, {now});

    if (!result.isNull() && result.size() > 0) {
        auto jobuuid = result.get<Poco::Redis::BulkString>(0);

        if (!jobuuid.isNull()) {
            return {jobuuid.value()};
        }
    }

    return std::nullopt;
}

auto RedisQueue::getName() const -> std::string { return "redis"; }
void RedisQueue::setName(const std::string & /*ununsed*/) {}

auto RedisQueue::isConnected() const -> bool {
    return RedisService::default_inst().get_connection()->isConnected();
}

auto RedisQueue::getPersistentData(const std::string &name) const
    -> std::unordered_map<std::string, std::string> {
    return RedisService::default_inst().hgetall(aliasname + name);
}

auto RedisQueue::getPersistentDataField(const std::string &name,
                                        const std::string &field) const
    -> std::optional<std::string> {
    if (auto res = RedisService::default_inst().hget<Poco::Redis::BulkString>(
            aliasname + name, field);
        !res.isNull()) {
        return res.value();
    }

    return {};
}

void RedisQueue::setPersistentData(
    const std::string &name,
    const std::unordered_map<std::string, std::string> &data) {

    RedisService::default_inst().hset(aliasname + name, data);
}

void RedisQueue::delPersistentData(const std::string &name) {
    RedisService::default_inst().del({aliasname + name});
}

auto RedisQueue::expire(const std::string &name, int64_t seconds) -> bool {
    return RedisService::default_inst().cmd<int64_t>("expire", aliasname + name,
                                                     seconds) != 0;
}

auto RedisQueue::ttl(const std::string &name) -> int64_t {
    return RedisService::default_inst().cmd<int64_t>("ttl", aliasname + name);
}

RedisQueue::RedisQueue() = default;

RedisQueue::~RedisQueue() = default;
