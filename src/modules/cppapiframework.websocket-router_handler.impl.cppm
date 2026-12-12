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
#include <cppapiframework/logging.inc>

module cppapiframework.websocket;

import cppapiframework.logging;

/*
 * @brief Test/dev code for websockets with pistache rest websever
 */



void RouterHandlerProxy::onConnection(
    const std::shared_ptr<Pistache::Tcp::Peer> &peer) {
    // std::cout << __func__ << ": " << peer->fd() << std::endl;
    peer->putData(ParserData, std::make_shared<Pistache::Http::RequestParser>(
                                  getMaxRequestSize()));
}

void RouterHandlerProxy::onDisconnection(
    const std::shared_ptr<Pistache::Tcp::Peer> &peer) {
    LOGVRB("Disconnected", "");
    if (auto WSHandler = peer->tryGetData("__WEBSOCKETHANDLER")) {
        auto handler = std::static_pointer_cast<WebSocketHandler>(WSHandler);
        std::cout << "Websocket disconnected" << std::endl;

        try {
            if (handler->onDisconnection) {
                handler->onDisconnection(*handler, peer);
            }
        } catch (...) {
        }
    }

    Pistache::Rest::Private::RouterHandler::onDisconnection(peer);
}

void RouterHandlerProxy::onInput(
    const char *buffer, size_t len,
    const std::shared_ptr<Pistache::Tcp::Peer> &peer) {
    auto parser = getParser(peer);

    if (auto WSHandler = peer->tryGetData("__WEBSOCKETHANDLER")) {
        peer->setIdle(false);
        auto handler = std::static_pointer_cast<WebSocketHandler>(WSHandler);
        handler->onInput(buffer, len, peer);
        return;
    }

    using namespace Pistache::Http;
    auto &request = parser->request;
    try {
        if (!parser->feed(buffer, len)) {
            parser->reset();
            throw HttpError(Code::Request_Entity_Too_Large,
                            "Request exceeded maximum buffer size");
        }

        auto state = parser->parse();

        if (state == Private::State::Done) {
            ResponseWriter response(request.version(), transport(), this, peer);

#ifdef LIBSTDCPP_SMARTPTR_LOCK_FIXME
            request.associatePeer(peer);
#endif

            request.copyAddress(peer->address());

            auto connection = request.headers().tryGet<Header::Connection>();

            if (connection) {
                response.headers().add<Header::Connection>(
                    connection->control());
            } else {
                response.headers().add<Header::Connection>(
                    ConnectionControl::Close);
            }

            onRequest(request, std::move(response));
            parser->reset();
        }
    } catch (const HttpError &err) {
        ResponseWriter response(request.version(), transport(), this, peer);
        response.send(static_cast<Code>(err.code()), err.reason());
        parser->reset();
    }

    catch (const std::exception &e) {
        ResponseWriter response(request.version(), transport(), this, peer);
        response.send(Code::Internal_Server_Error, e.what());
        parser->reset();
    }
}

RouterHandlerProxy::~RouterHandlerProxy() = default;
