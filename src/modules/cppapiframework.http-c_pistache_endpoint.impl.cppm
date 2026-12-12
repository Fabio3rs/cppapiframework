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

module cppapiframework.http;


/**
 *@file CPistacheEndpoint.cpp
 * @author Fabio Rossini Sluzala ()
 * @brief
 * @version 0.1
 *
 * @copyright Copyright (c) 2021
 *
 */


CPistacheEndpoint::CPistacheEndpoint() = default;

void CPistacheEndpoint::init(Pistache::Address addr, size_t thr) {
    httpEndpoint = std::make_shared<Pistache::Http::Endpoint>(addr);

    auto opts =
        Pistache::Http::Endpoint::options().threads(static_cast<int>(thr));
    opts.flags(Pistache::Tcp::Options::ReuseAddr);

    httpEndpoint->init(opts);
    setupRoutes();
}

void CPistacheEndpoint::init(Pistache::Address addr,
                             const Pistache::Http::Endpoint::Options &options) {
    httpEndpoint = std::make_shared<Pistache::Http::Endpoint>(addr);

    httpEndpoint->init(options);
    setupRoutes();
}

void CPistacheEndpoint::start() {
    httpEndpoint->setHandler(router.handler());
    httpEndpoint->serveThreaded();
}

void CPistacheEndpoint::stop() { httpEndpoint->shutdown(); }

void CPistacheEndpoint::setupRoutes() {
    using namespace Pistache;
    using namespace Pistache::Rest;

    // Routes::NotFound(router, Routes::bind(&CPistacheEndpoint::staticfile,
    // this));
}

void CPistacheEndpoint::register_controller(
    std::unique_ptr<CController> &&controller,
    const std::string &urlnamespace) {
    if (!controller) {
        return;
    }

    WebControllers.push_back(std::move(controller));
    WebControllers.back()->register_routes(urlnamespace, router);
}

void CPistacheEndpoint::staticfile(
    const Pistache::Rest::Request & /*request*/,
    const Pistache::Http::ResponseWriter & /*response*/) {
    /*if (request.resource().compare(0, sizeof("/static/") - 1, "/static/") == 0
    && request.method() == Pistache::Http::Method::Get)
    {
        Pistache::Http::serveFile(response, "files" + request.resource());
    }
    else
    {
        response.send(Pistache::Http::Code::Not_Found, "Isso non ecziste!");
    }*/
}
