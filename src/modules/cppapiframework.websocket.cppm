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

export module cppapiframework.websocket;

export import cppapiframework.deps.pistache;
import cppapiframework.core;

export {
/*
 * @brief Test/dev code for websockets with pistache rest websever
 */






namespace WebSocket {

class DisableParserStep : public Pistache::Http::Private::Step {
  public:
    // NOLINTNEXTLINE
    static constexpr Pistache::Http::Private::StepId Id =
        Pistache::Meta::Hash::fnv1a("DisableParserStep");

    explicit DisableParserStep(Pistache::Http::Request *request)
        : Step(request) {}

    explicit DisableParserStep(Pistache::Http::Private::Step &step)
        : Step(step) {}

    [[nodiscard]] auto id() const -> Pistache::Http::Private::StepId override {
        return Id;
    }

    auto apply(Pistache::StreamCursor & /*cursor*/)
        -> Pistache::Http::Private::State override {
        return Pistache::Http::Private::State::Again;
    }

    DisableParserStep(const DisableParserStep &) = default;
    auto operator=(const DisableParserStep &) -> DisableParserStep & = default;

    DisableParserStep(DisableParserStep &&) = default;
    auto operator=(DisableParserStep &&) -> DisableParserStep & = default;

    ~DisableParserStep() override;
};

/*
 * @brief this workaround class is for reconfigure the original pistache's http
 * parser after the handshake for upgrade connection
 */
class ParserChanger : public Pistache::Http::RequestParser {
  public:
    void disableParserStep() {
        reset();

        allSteps[0] = std::make_unique<DisableParserStep>(*allSteps[0]);
        currentStep = 0;
    }

    ParserChanger(const ParserChanger &) = delete;
    auto operator=(const ParserChanger &) -> ParserChanger & = delete;
    ParserChanger(ParserChanger &&) = default;
    auto operator=(ParserChanger &&) -> ParserChanger & = default;

    explicit ParserChanger(Pistache::Http::RequestParser &&other);

    ~ParserChanger() override;
};

class HandshakeWebSocket {

  public:
    /*
     * @brief this is a workaround
     */
    static void
    tweakDefaultHttpParser(const std::shared_ptr<Pistache::Tcp::Peer> &peer) {
        auto parser = Pistache::Http::Handler::getParser(peer);

        parser->reset();
        ParserChanger tmp(std::move(*parser));

        tmp.disableParserStep();
        *parser = std::move(tmp);
    }

    static void doAccept(const Pistache::Rest::Request &request,
                         Pistache::Http::ResponseWriter &response);
};

} // namespace WebSocket

/*
 * @brief Test/dev code for websockets with pistache rest websever
 */



class WebSocketHandler {
  public:
    struct frame {
        int32_t flags{}, lenByte{};
        uint64_t size{};
        std::array<int8_t, 4> mask{};
        int32_t readingState{};

        std::string payload{};
        size_t bufferPos{};
        std::array<char, 16> bufferTmp{};

        const std::shared_ptr<Pistache::Tcp::Peer> *peer{};

        bool useMask{};

        auto receiveData(const char *buffer, size_t lenraw)
            -> std::pair<size_t, bool>;
    };

    std::atomic<bool> disconnected{false};

  protected:
    frame frameInst;

  public:
    std::function<void(const frame &)> onMessage;
    std::function<void(const WebSocketHandler &,
                       const std::shared_ptr<Pistache::Tcp::Peer> &peer)>
        onDisconnection;
    std::weak_ptr<Pistache::Tcp::Peer> peer;

    void onInput(const char *buffer, size_t len,
                 const std::shared_ptr<Pistache::Tcp::Peer> &peer);
};

/*
 * @brief Test/dev code for websockets with pistache rest websever
 */




class RouterHandlerProxy : public Pistache::Rest::Private::RouterHandler {

  public:
    /*void onRequest(const Pistache::Http::Request &request,
                   Pistache::Http::ResponseWriter response) override;*/

    void
    onConnection(const std::shared_ptr<Pistache::Tcp::Peer> &peer) override;
    void
    onDisconnection(const std::shared_ptr<Pistache::Tcp::Peer> &peer) override;
    void onInput(const char *buffer, size_t len,
                 const std::shared_ptr<Pistache::Tcp::Peer> &peer) override;

    explicit RouterHandlerProxy(Pistache::Rest::Router &router)
        : Pistache::Rest::Private::RouterHandler(router) {}

    [[nodiscard]] auto clone() const
        -> std::shared_ptr<Pistache::Tcp::Handler> override {
        return std::make_shared<RouterHandlerProxy>(*this);
    }

    RouterHandlerProxy(const RouterHandlerProxy &) = default;
    RouterHandlerProxy(RouterHandlerProxy &&) = default;
    auto operator=(const RouterHandlerProxy &)
        -> RouterHandlerProxy & = default;
    auto operator=(RouterHandlerProxy &&) -> RouterHandlerProxy & = default;
    ~RouterHandlerProxy() override;
};
}
