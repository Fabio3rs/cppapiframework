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

module cppapiframework.storage;


/*
 * @brief not tested yet
 */



auto Storage::put(const std::filesystem::path &path,
                  const std::string &contents) -> bool {
    std::fstream out(path, std::ios::binary | std::ios::out | std::ios::trunc);

    if (!out) {
        return false;
    }

    out.write(contents.c_str(), static_cast<std::streamsize>(contents.size()));

    out.flush();

    return out.good();
}

auto Storage::put(const std::filesystem::path &path,
                  const std::vector<uint8_t> &contents) -> bool {
    std::fstream out(path, std::ios::binary | std::ios::out | std::ios::trunc);

    if (!out) {
        return false;
    }

    std::ostream_iterator<uint8_t> itwrite(out);
    std::copy(contents.begin(), contents.end(), itwrite);

    out.flush();

    return out.good();
}

auto Storage::putPublicly(const std::string &name, const std::string &contents)
    -> std::filesystem::path {
    auto resultPath = buildPublicPath(name);

    if (!put(resultPath, contents)) {
        return {};
    }

    return resultPath;
}

auto Storage::putPublicly(const std::string &name,
                          const std::vector<uint8_t> &contents)
    -> std::filesystem::path {
    auto resultPath = buildPublicPath(name);

    if (!put(resultPath, contents)) {
        return {};
    }

    return resultPath;
}

auto Storage::uriFromPublic(const std::filesystem::path &path) -> std::string {
    // TODO: dynamically path detect
    return "/storage/public/" + path.filename().string();
}
