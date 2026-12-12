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

export module cppapiframework.logging;

import cppapiframework.core;
import cppapiframework.strings;
import cppapiframework.strformat;

export {

struct logOutputInfo {
    std::string filename;
    std::ostream *stream{nullptr};
};

class CLog {

  public:
    ~CLog() noexcept;
    void AddToLog(const std::string &Text, const std::string &extraid = "");

    template <class... Types>
    auto multiRegister(std::string_view format, Types &&...args)
        -> std::string {
        std::string printbuf = StrFormat::multiRegister(
            getLineBreakPolicy(), format, std::forward<Types>(args)...);

        AddToLog(printbuf);
        return printbuf;
    }

    template <class... Types>
    auto multiRegisterLN(std::string_view file, unsigned int line,
                         std::string_view level, std::string_view format,
                         Types &&...args) -> std::string {
        std::string printbuf = Strutils::multi_concat(
            file, ":", std::to_string(line), " ", level, " ",
            StrFormat::multiRegister(getLineBreakPolicy(), format,
                                     std::forward<Types>(args)...));

        AddToLog(printbuf);
        return printbuf;
    }

    void PrepareToFork();
    void SignalFork();
    void ParentPostFork();

    void FinishLog();
    void operator<<(const std::string &Text) { AddToLog(Text); }

    static auto log() -> CLog &;
    static auto initSingleton(const logOutputInfo &logcfg = {}) -> CLog &;
    static auto initSingleton(std::string_view filepath) -> CLog &;

    CLog(const CLog &) = delete;
    CLog(CLog &&) = delete;

    auto operator=(const CLog &) -> CLog & = delete;
    auto operator=(CLog &&) -> CLog & = delete;

    static logOutputInfo defaultcfg;

    explicit CLog(const logOutputInfo &logcfg = {});

    auto setLineBreakPolicy(StrFormat::LineBreakPolicy lbPolicy) -> void {
        lineBreakPolicy.store(lbPolicy, std::memory_order_relaxed);
    }

    auto getLineBreakPolicy() const -> StrFormat::LineBreakPolicy {
        return lineBreakPolicy.load(std::memory_order_relaxed);
    }

  private:
    static auto addLinesToLog(CLog &logInst) -> bool;
    static void threadFn(CLog &logInst);

    std::fstream LogFile;
    std::thread writterThreadInst;
    std::mutex cmdmtx;
    std::condition_variable waitcmd;
    std::atomic<bool> running;

    std::unique_ptr<ScopedStreamRedirect> streamRedirect;

    std::atomic<StrFormat::LineBreakPolicy> lineBreakPolicy{
        StrFormat::LineBreakPolicy::Escape};
    bool Finished;

    void insertLogHeader();
};
}
