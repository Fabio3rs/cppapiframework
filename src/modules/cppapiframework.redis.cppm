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

export module cppapiframework.redis;

export import cppapiframework.deps.poco;
import cppapiframework.core;

export {
struct RedisServiceAddress {
    std::string host;
    int serverport{0};
};

class RedisService {
    using pool_t = BorrowPool<Poco::Redis::Client>;
    pool_t pool;

    std::vector<RedisServiceAddress> replicaList;

    std::string password;

  public:
    auto get_connection() {
        auto borrowed = pool.borrow();
        if (!borrowed) {
            return borrowed;
        }

        connect(*borrowed, borrowed.getId());
        return borrowed;
    }

    static auto rpush(Poco::Redis::Client &inst,
                      const std::pair<std::string, std::string> &data)
        -> int64_t {
        return inst.execute<Poco::Int64>(
            Poco::Redis::Command::rpush(data.first, data.second));
    }

    template <class T>
    static inline auto eval(Poco::Redis::Client &inst,
                            std::string_view luascript,
                            const std::vector<std::string> &keys,
                            const std::vector<Poco::Dynamic::Var> &args) -> T {
        Poco::Redis::Command cmd("eval");

        cmd << luascript.data();
        cmd << std::to_string(keys.size());

        for (const auto &key : keys) {
            cmd << key;
        }

        for (const auto &arg : args) {
            cmd << arg.toString();
        }

        return inst.execute<T>(cmd);
    }

    template <class T>
    inline auto eval(std::string_view luascript,
                     const std::vector<std::string> &keys,
                     const std::vector<Poco::Dynamic::Var> &args) -> T {
        auto connection = get_connection();

        if (!connection) {
            return T{};
        }

        return eval<T>(*connection, luascript, keys, args);
    }

    auto rpush(const std::pair<std::string, std::string> &data) -> int64_t {
        auto connection = get_connection();

        if (!connection) {
            return -1;
        }

        return rpush(*connection, data);
    }

    static auto blpop(Poco::Redis::Client &cli,
                      const std::vector<std::string> &lista, int64_t timeout)
        -> std::optional<std::pair<std::string, std::string>>;

    auto blpop(const std::vector<std::string> &lista, int64_t timeout)
        -> std::optional<std::pair<std::string, std::string>>;

    template <class T>
    static auto set_cache(Poco::Redis::Client &inst,
                          const std::pair<std::string, T> &data,
                          int key_expire = 0) {
        Poco::Redis::Command setcmd =
            Poco::Redis::Command::set(data.first, data.second, true);

        if (key_expire > 0) {
            setcmd << "EX" << std::to_string(key_expire);
        }

        return inst.execute<T>(setcmd);
    }

    template <class T>
    static auto set(Poco::Redis::Client &inst, const std::string &key,
                    const T &data, int key_expire = 0) {
        Poco::Redis::Command setcmd =
            Poco::Redis::Command::set(key, data, true);

        if (key_expire > 0) {
            setcmd << "EX" << std::to_string(key_expire);
        }

        return inst.execute<T>(setcmd);
    }

    template <class T>
    auto set_cache(const std::pair<std::string, T> &data, int key_expire = 0) {
        auto connection = get_connection();

        if (!connection) {
            return T{};
        }

        return set_cache<T>(*connection, data, key_expire);
    }

    template <class T>
    static auto get_cache(Poco::Redis::Client &inst,
                          const std::string &key_name) {
        return inst.execute<T>(Poco::Redis::Command::get(key_name));
    }

    static auto getJson(Poco::Redis::Client &inst, const std::string &key_name)
        -> Poco::Dynamic::Var {
        auto data = get_cache<Poco::Redis::BulkString>(inst, key_name);
        if (data.isNull()) {
            return {};
        }

        return Poco::JSON::Parser().parse(data.value());
    }

    static auto setJson(Poco::Redis::Client &inst, const std::string &key_name,
                        const Poco::Dynamic::Var &var, int key_expire = 0)
        -> std::string;

    template <class T> auto get_cache(const std::string &key_name) {
        auto connection = get_connection();

        if (!connection) {
            return T{};
        }

        return get_cache<T>(*connection, key_name);
    }

    template <class T>
    static auto hget(Poco::Redis::Client &inst, const std::string &key_name,
                     const std::string &field) {
        return inst.execute<T>(Poco::Redis::Command::hget(key_name, field));
    }

    template <class T>
    auto hget(const std::string &key_name, const std::string &field) {
        auto connection = get_connection();

        if (!connection) {
            return T{};
        }

        return hget<T>(*connection, key_name, field);
    }

    static auto hgetall(Poco::Redis::Client &inst,
                        const std::string &key_name) {
        auto result = inst.execute<Poco::Redis::Array>(
            Poco::Redis::Command::hgetall(key_name));

        std::unordered_map<std::string, std::string> resultmap;
        if (result.isNull()) {
            return resultmap;
        }

        if (result.size() % 2 != 0) {
            throw std::runtime_error("hgetall result is not multiple of 2");
        }

        resultmap.reserve(result.size() / 2);

        for (unsigned int i = 0; i < result.size(); i += 2) {
            resultmap[result.get<Poco::Redis::BulkString>(i).value(
                std::string())] =
                result.get<Poco::Redis::BulkString>(i + 1).value(std::string());
        }

        return resultmap;
    }

    auto hgetall(const std::string &key_name)
        -> std::unordered_map<std::string, std::string> {
        auto connection = get_connection();

        if (!connection) {
            return {};
        }

        return hgetall(*connection, key_name);
    }

    /**
     * @brief hset is like a map in the redis
     *
     * @param inst redis client instance
     * @param keyname name of the key
     * @param map map of the values
     * @return auto int64_t number of the new elements
     */
    static auto hset(Poco::Redis::Client &inst, const std::string &keyname,
                     const std::unordered_map<std::string, std::string> &map)
        -> int64_t {
        Poco::Redis::Command hsetcmd = Poco::Redis::Command("hset");

        hsetcmd << keyname;

        for (const auto &keypair : map) {
            hsetcmd << keypair.first << keypair.second;
        }

        return inst.execute<int64_t>(hsetcmd);
    }

    auto hset(const std::string &key_name,
              const std::unordered_map<std::string, std::string> &map)
        -> int64_t {
        auto connection = get_connection();

        if (!connection) {
            return -1;
        }

        return hset(*connection, key_name, map);
    }

    static auto hdel(Poco::Redis::Client &inst, const std::string &key_name,
                     const std::vector<std::string> &fieldsname) -> int64_t {
        Poco::Redis::Command hdelcmd =
            Poco::Redis::Command::hdel(key_name, fieldsname);
        return inst.execute<int64_t>(hdelcmd);
    }

    auto hdel(const std::string &key_name,
              const std::vector<std::string> &fieldsname) -> int64_t {
        auto connection = get_connection();

        if (!connection) {
            return -1;
        }

        return hdel(*connection, key_name, fieldsname);
    }

    static auto del(Poco::Redis::Client &inst,
                    const std::vector<std::string> &keysname) -> int64_t {
        Poco::Redis::Command delcmd = Poco::Redis::Command::del(keysname);
        return inst.execute<int64_t>(delcmd);
    }

    auto del(const std::vector<std::string> &keysname) -> int64_t {
        auto connection = get_connection();

        if (!connection) {
            return -1;
        }

        return del(*connection, keysname);
    }

    class argToString {
        std::string str;

      public:
        [[nodiscard]] inline auto getStr() const -> const std::string & {
            return str;
        }

        inline explicit argToString(bool value)
            : str(value ? "true" : "false") {}

        inline explicit argToString(const char *cstr) : str(cstr) {}

        inline explicit argToString(const std::exception &excp)
            : str(excp.what()) {}

        inline explicit argToString(std::string cppsstr)
            : str(std::move(cppsstr)) {}

        template <class T,
                  typename = std::enable_if_t<std::is_arithmetic<T>::value>>
        inline explicit argToString(T value) : str(std::to_string(value)) {}
    };

    template <class T, class... Types>
    static inline auto cmd_inst(Poco::Redis::Client &inst,
                                const std::string &cmd, Types &&...args) -> T {
        Poco::Redis::Command custom_cmd = Poco::Redis::Command(cmd);

        ((custom_cmd.add(argToString(args).getStr())), ...);

        return inst.execute<T>(custom_cmd);
    }

    template <class T, class... Types>
    inline auto cmd(const std::string &cmd, Types &&...args) -> T {
        auto connection = get_connection();

        if (!connection) {
            return T{};
        }

        return cmd_inst<T>(*connection, cmd, std::forward<Types>(args)...);
    }

    auto connect(Poco::Redis::Client &inst, size_t chooseReplica = 0) -> bool {
        if (inst.isConnected()) {
            return true;
        }

        try {
            const auto &choosenHost =
                replicaList[chooseReplica % replicaList.size()];
            inst.connect(choosenHost.host, choosenHost.serverport);

            if (!password.empty()) {
                Poco::Redis::Command authcmd("AUTH");
                authcmd << password;

                if (inst.execute<std::string>(authcmd) != "OK") {
                    throw std::invalid_argument("Senha incorreta para o REDIS");
                }
            }
        } catch (const std::exception &e) {
            std::cerr << e.what() << '\n';
            return false;
        }

        return inst.isConnected();
    }

    static auto default_inst() -> RedisService &;

    void set_credentials(std::string HostAddr = "127.0.0.1", int port = 6379,
                         std::string pwd = std::string()) {
        if (replicaList.empty()) {
            replicaList.push_back({std::move(HostAddr), port});
        } else {
            RedisServiceAddress &raddr = replicaList[0];
            raddr.host = std::move(HostAddr);
            raddr.serverport = port;
        }

        password = std::move(pwd);
    }

    void add_host_replica(std::string HostAddr = "127.0.0.1", int port = 6379) {
        replicaList.push_back({std::move(HostAddr), port});
    }

    RedisService(size_t poolsize, std::vector<RedisServiceAddress> replicas,
                 std::string pwd = std::string());

    explicit RedisService(size_t poolsize = 32, std::string HostAddr = {},
                          int port = 0, std::string pwd = {});
};
}
