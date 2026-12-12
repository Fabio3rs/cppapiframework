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

export module cppapiframework.queues;

import cppapiframework.core;

export {
class GenericQueue {
  private:
    /* data */
  public:
    using datamap_t = std::unordered_map<std::string, std::string>;

    virtual void push(const std::string &queue, const std::string &data) = 0;
    virtual void pushToLater(const std::string &queue, const std::string &data,
                             std::chrono::system_clock::time_point timep) = 0;

    [[nodiscard]] virtual auto getFullQueue(const std::string &queue) const
        -> std::vector<std::string> = 0;

    virtual auto pop(const std::string &queue, int timeout)
        -> std::optional<std::string> = 0;

    [[nodiscard]] virtual auto getName() const -> std::string = 0;
    virtual void setName(const std::string &name) = 0;

    [[nodiscard]] virtual auto getPersistentData(const std::string &name) const
        -> std::unordered_map<std::string, std::string> = 0;

    [[nodiscard]] virtual auto
    getPersistentDataField(const std::string &name,
                           const std::string &field) const
        -> std::optional<std::string> = 0;

    virtual void setPersistentData(
        const std::string &name,
        const std::unordered_map<std::string, std::string> &data) = 0;

    virtual void delPersistentData(const std::string &name) = 0;

    [[nodiscard]] virtual auto isConnected() const -> bool = 0;

    virtual auto expire(const std::string & /*name*/, int64_t /*seconds*/)
        -> bool {
        return false;
    }
    virtual auto ttl(const std::string & /*name*/) -> int64_t { return 0; }

    GenericQueue(const GenericQueue &) = default;
    auto operator=(const GenericQueue &) -> GenericQueue & = default;

    GenericQueue(GenericQueue &&) = default;
    auto operator=(GenericQueue &&) -> GenericQueue & = default;

    GenericQueue();
    virtual ~GenericQueue();
};

/**
 * @file LuaScripts.hpp
 * @brief This file was ported from Laravel LuaScripts.php.
 * https://github.com/laravel/framework/blob/8.x/src/Illuminate/Queue/LuaScripts.php
 * @date 2021-12-25
 *
 * @copyright MIT License
 * https://github.com/laravel/framework/blob/8.x/src/Illuminate/Queue/LICENSE.md
 * The MIT License (MIT)

Copyright (c) Taylor Otwell

Permission is hereby granted, free of charge, to any person obtaining a copy of
this software and associated documentation files (the "Software"), to deal in
the Software without restriction, including without limitation the rights to
use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of
the Software, and to permit persons to whom the Software is furnished to do so,
subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS
FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR
COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER
IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN
CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
 *
 */

class LuaScripts {
  public:
    /**
     * Get the Lua script for computing the size of queue.
     *
     * KEYS[1] - The name of the primary queue
     * KEYS[2] - The name of the "delayed" queue
     * KEYS[3] - The name of the "reserved" queue
     *
     * @return string
     */
    static auto size() -> std::string_view {
        return R"(
return redis.call('llen', KEYS[1]) + redis.call('zcard', KEYS[2]) + redis.call('zcard', KEYS[3])
)";
    }

    /**
     * Get the Lua script for pushing jobs onto the queue.
     *
     * KEYS[1] - The queue to push the job onto, for example: queues:foo
     * KEYS[2] - The notification list for the queue we are pushing jobs onto,
     * for example: queues:foo:notify ARGV[1] - The job payload
     *
     * @return string
     */
    static auto push() -> std::string_view {
        return R"(
-- Push the job onto the queue...
redis.call('rpush', KEYS[1], ARGV[1])
-- Push a notification onto the "notify" queue...
redis.call('rpush', KEYS[2], 1)
)";
    }

    /**
     * Get the Lua script for popping the next job off of the queue.
     *
     * KEYS[1] - The queue to pop jobs from, for example: queues:foo
     * KEYS[2] - The queue to place reserved jobs on, for example:
     * queues:foo:reserved KEYS[3] - The notify queue ARGV[1] - The time at
     * which the reserved job will expire
     *
     * @return string
     */
    static auto pop() -> std::string_view {
        return R"(
-- Pop the first job off of the queue...
local job = redis.call('lpop', KEYS[1])
local reserved = false

if(job ~= false) then
    -- Increment the attempt count and place job on the reserved queue...
    reserved = cjson.decode(job)
    reserved['attempts'] = reserved['attempts'] + 1
    reserved = cjson.encode(reserved)
    redis.call('zadd', KEYS[2], ARGV[1], reserved)
    redis.call('lpop', KEYS[3])
end

return {job, reserved}
)";
    }

    /**
     * Get the Lua script for releasing reserved jobs.
     *
     * KEYS[1] - The "delayed" queue we release jobs onto, for example:
     * queues:foo:delayed KEYS[2] - The queue the jobs are currently on, for
     * example: queues:foo:reserved ARGV[1] - The raw payload of the job to add
     * to the "delayed" queue ARGV[2] - The UNIX timestamp at which the job
     * should become available
     *
     * @return string
     */
    static auto release() -> std::string_view {
        return R"(
-- Remove the job from the current queue...
redis.call('zrem', KEYS[2], ARGV[1])

-- Add the job onto the "delayed" queue...
redis.call('zadd', KEYS[1], ARGV[2], ARGV[1])

return true
)";
    }

    /**
     * Get the Lua script to migrate expired jobs back onto the queue.
     *
     * KEYS[1] - The queue we are removing jobs from, for example:
     * queues:foo:reserved KEYS[2] - The queue we are moving jobs to, for
     * example: queues:foo KEYS[3] - The notification list for the queue we are
     * moving jobs to, for example queues:foo:notify ARGV[1] - The current UNIX
     * timestamp
     *
     * @return string
     */
    static auto migrateExpiredJobs() -> std::string_view {
        return R"(
-- Get all of the jobs with an expired "score"...
local val = redis.call('zrangebyscore', KEYS[1], '-inf', ARGV[1])

-- If we have values in the array, we will remove them from the first queue
-- and add them onto the destination queue in chunks of 100, which moves
-- all of the appropriate jobs onto the destination queue very safely.
if(next(val) ~= nil) then
    redis.call('zremrangebyrank', KEYS[1], 0, #val - 1)

    for i = 1, #val, 100 do
        redis.call('rpush', KEYS[2], unpack(val, i, math.min(i+99, #val)))
        -- Push a notification for every job that was migrated...
        for j = i, math.min(i+99, #val) do
            redis.call('rpush', KEYS[3], 1)
        end
    end
end

return val
)";
    }

    /**
     * Get the Lua script for removing all jobs from the queue.
     *
     * KEYS[1] - The name of the primary queue
     * KEYS[2] - The name of the "delayed" queue
     * KEYS[3] - The name of the "reserved" queue
     * KEYS[4] - The name of the "notify" queue
     *
     * @return string
     */
    static auto clear() -> std::string_view {
        return R"(
local size = redis.call('llen', KEYS[1]) + redis.call('zcard', KEYS[2]) + redis.call('zcard', KEYS[3])
redis.call('del', KEYS[1], KEYS[2], KEYS[3], KEYS[4])
return size
)";
    }
};

struct ScheduledStdQueueData {
    std::string data;
    int64_t pos;

    auto operator>(const ScheduledStdQueueData &other) const -> bool {
        return pos > other.pos;
    }

    auto operator<(const ScheduledStdQueueData &other) const -> bool {
        return pos < other.pos;
    }
};

class StdQueue : public GenericQueue {
    std::unordered_map<std::string, std::deque<std::string>> queue_map;
    std::unordered_map<std::string, std::priority_queue<ScheduledStdQueueData>>
        later_queue_map;
    std::unordered_map<std::string,
                       std::unordered_map<std::string, std::string>>
        persistentdata;

  public:
    void push(const std::string &queue, const std::string &data) override;
    void pushToLater(const std::string &queue, const std::string &data,
                     std::chrono::system_clock::time_point timep) override;

    auto getFullQueue(const std::string &queue) const
        -> std::vector<std::string> override {
        const auto &queueInst = queue_map.at(queue);
        std::vector<std::string> result;
        result.reserve(queueInst.size());
        result.assign(queueInst.begin(), queueInst.end());

        return result;
    }

    auto pop(const std::string &queue, int timeout)
        -> std::optional<std::string> override;

    auto getName() const -> std::string override;
    void setName(const std::string &name) override;

    auto getNumQueues() const -> size_t { return queue_map.size(); }
    auto getQueueSize(const std::string &queue) const -> size_t {
        return queue_map.at(queue).size();
    }

    auto getLaterQueueSize(const std::string &queue) const -> size_t {
        return later_queue_map.at(queue).size();
    }

    auto getLaterQueueTop(const std::string &queue) const
        -> ScheduledStdQueueData {
        return later_queue_map.at(queue).top();
    }

    auto getPersistentData(const std::string &name) const
        -> std::unordered_map<std::string, std::string> override {
        return persistentdata.at(name);
    }

    [[nodiscard]] auto getPersistentDataField(const std::string &name,
                                              const std::string &field) const
        -> std::optional<std::string> override {
        auto val = persistentdata.at(name);

        if (auto fieldData = val.find(field); fieldData != val.end()) {
            return fieldData->second;
        }

        return {};
    }

    void setPersistentData(
        const std::string &name,
        const std::unordered_map<std::string, std::string> &data) override {
        auto &map = persistentdata[name];
        for (const auto &dinst : data) {
            map.insert_or_assign(dinst.first, dinst.second);
        }
    }

    void delPersistentData(const std::string &name) override {
        persistentdata.erase(name);
    }

    auto isConnected() const -> bool override { return true; }

    StdQueue(const StdQueue &) = default;
    auto operator=(const StdQueue &) -> StdQueue & = default;

    StdQueue(StdQueue &&) = default;
    auto operator=(StdQueue &&) -> StdQueue & = default;

    StdQueue();
    ~StdQueue() override;
};

class RedisQueue : public GenericQueue {
  protected:
    std::string aliasname;

  public:
    void push(const std::string &queue, const std::string &data) override;
    void pushToLater(const std::string &queue, const std::string &data,
                     std::chrono::system_clock::time_point timep) override;

    [[nodiscard]] auto getFullQueue(const std::string &queue) const
        -> std::vector<std::string> override;

    auto pop(const std::string &queue, int timeout)
        -> std::optional<std::string> override;

    [[nodiscard]] auto getName() const -> std::string override;
    void setName(const std::string &name) override;

    [[nodiscard]] auto getPersistentData(const std::string &name) const
        -> std::unordered_map<std::string, std::string> override;

    [[nodiscard]] auto getPersistentDataField(const std::string &name,
                                              const std::string &field) const
        -> std::optional<std::string> override;

    void setPersistentData(
        const std::string &name,
        const std::unordered_map<std::string, std::string> &data) override;

    void delPersistentData(const std::string &name) override;

    [[nodiscard]] auto isConnected() const -> bool override;

    auto expire(const std::string &name, int64_t seconds) -> bool override;
    auto ttl(const std::string &name) -> int64_t override;

    RedisQueue(const RedisQueue &) = default;
    auto operator=(const RedisQueue &) -> RedisQueue & = default;

    RedisQueue(RedisQueue &&) = default;
    auto operator=(RedisQueue &&) -> RedisQueue & = default;

    RedisQueue();
    ~RedisQueue() override;
};
}
