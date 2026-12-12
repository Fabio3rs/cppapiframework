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
#include <pistache/http_defs.h>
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
#include <system_error>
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

module cppapiframework.http.storage;

import cppapiframework.http;

using namespace Pistache::Http;

auto CStorageController::getFilePath(
    const Pistache::Rest::Request &request) const -> std::filesystem::path {
    std::filesystem::path fileName;
    try {
        auto fileNameStr = request.param(":fileName").as<std::string>();

        if (fileNameStr.at(0) == '.') {
            return {};
        }

        fileName = fileNameStr;
    } catch (...) {
        throw HttpError(Pistache::Http::Code::Not_Found, "");
    }

    if (fileName.empty()) {
        throw HttpError(Pistache::Http::Code::Not_Found, "");
    }

    auto absStorage =
        std::filesystem::absolute(std::filesystem::canonical(storageDirectory));

    auto fullName = absStorage / fileName;

    try {
        fullName =
            std::filesystem::absolute(std::filesystem::canonical(fullName));
    } catch (...) {
        throw HttpError(Pistache::Http::Code::Not_Found, "");
    }

    if (!std::filesystem::exists(fullName)) {
        throw HttpError(Pistache::Http::Code::Not_Found, "");
    }

    if (fullName.string().find(absStorage) != 0) {
        throw HttpError(Pistache::Http::Code::Bad_Request, "");
    }

    return fullName;
}

// NOLINTNEXTLINE
void CStorageController::request_file(const Pistache::Rest::Request &request,
                                      ResponseWriter response) {
    std::filesystem::path fullName = getFilePath(request);

    if (fullName.empty()) {
        throw HttpError(Pistache::Http::Code::Not_Found, "");
    }

    std::filesystem::file_time_type lastWriteTime =
        std::filesystem::last_write_time(fullName);

    auto lastWriteTimeCTime =
        PistacheCustomHttpHeaders::LastModified::timeCast(lastWriteTime);
    auto lastWriteTimeGmt = (lastWriteTimeCTime + timezone);

    if (auto IfModifiedSince =
            request.headers().tryGetRaw("If-Modified-Since")) {
        auto cTimeIfModifiedSince =
            PistacheCustomHttpHeaders::LastModified::getTimeFromStr(
                IfModifiedSince->value());
        if (lastWriteTimeGmt <= cTimeIfModifiedSince) {
            response.send(Pistache::Http::Code::Not_Modified);
            return;
        }
    }

    response.headers().add(
        std::make_shared<PistacheCustomHttpHeaders::LastModified>(
            lastWriteTime));

    if (request.method() == Pistache::Http::Method::Get) {
        Pistache::Http::serveFile(response, fullName);
        return;
    }

    auto fileSize = std::filesystem::file_size(fullName);
    response.headers().add(
        std::make_shared<Pistache::Http::Header::ContentLength>(fileSize));

    auto stream = response.stream(Pistache::Http::Code::Ok);
    stream.ends();
}

void CStorageController::register_routes(const std::string &baseAddr,
                                         Pistache::Rest::Router &router) {
    std::error_code eCode;
    std::filesystem::create_directories(storageDirectory, eCode);
    Pistache::Rest::Routes::Get(
        router, baseAddr + "/storage/:fileName",
        Pistache::Rest::Routes::bind(&CStorageController::request_file, this));
    Pistache::Rest::Routes::Head(
        router, baseAddr + "/storage/:fileName",
        Pistache::Rest::Routes::bind(&CStorageController::request_file, this));
}

CStorageController::~CStorageController() = default;
