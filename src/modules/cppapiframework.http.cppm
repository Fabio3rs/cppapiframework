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

export module cppapiframework.http;

export import cppapiframework.deps.pistache;
export import cppapiframework.deps.poco;
export import cppapiframework.core;
import cppapiframework.validation;

export {
namespace httpwrappers {

using Ipv4 = Pistache::Ipv4;
using ReqRaw = const Pistache::Rest::Request &;
using RespRaw = Pistache::Http::ResponseWriter;
using Code = Pistache::Http::Code;
using Address = Pistache::Address;
using MediaType = Pistache::Http::Mime::MediaType;
using Cookie = Pistache::Http::Cookie;


inline auto jsonMimeType() {
    return MediaType(Pistache::Http::Mime::Type::Application,
                     Pistache::Http::Mime::Subtype::Json,
                     Pistache::Http::Mime::Suffix::None);
}

class Resp;
class Req;

class Req {
    friend class Session;
    friend class WebApp;

  public:
    const Pistache::Rest::Request *raw{nullptr};
    Resp *resp{nullptr};

    explicit Req(ReqRaw requestRaw) : raw(&requestRaw) {}
    Req() = default;
};

class Resp {
    friend class Session;
    friend class WebApp;

  public:
    Code RouteStatus = Code::Ok;
    Pistache::Http::ResponseWriter *response{nullptr};

    auto status(Code val) -> Resp & {
        RouteStatus = val;
        return *this;
    }

    auto send(const std::string &body, const MediaType &mime = MediaType())
        -> Resp & {
        response->send(RouteStatus, body, mime);
        return *this;
    }

    auto send(Code status, const std::string &body,
              const MediaType &mime = MediaType()) -> Resp & {
        RouteStatus = status;
        response->send(status, body, mime);
        return *this;
    }

    explicit Resp(Pistache::Http::ResponseWriter &res) : response(&res) {}
    Resp() = default;
};

class ResponseViaReturn {

  public:
    virtual void sendResponse(Req req, Resp resp) = 0;

    ResponseViaReturn(const ResponseViaReturn &) = default;
    ResponseViaReturn(ResponseViaReturn &&) = default;

    auto operator=(const ResponseViaReturn &) -> ResponseViaReturn & = default;
    auto operator=(ResponseViaReturn &&) -> ResponseViaReturn & = default;

    ResponseViaReturn();
    virtual ~ResponseViaReturn();
};

class ExceptionResponseViaReturn : public ResponseViaReturn {

  public:
    ExceptionResponseViaReturn(const ExceptionResponseViaReturn &) = default;
    ExceptionResponseViaReturn(ExceptionResponseViaReturn &&) = default;

    auto operator=(const ExceptionResponseViaReturn &)
        -> ExceptionResponseViaReturn & = default;
    auto operator=(ExceptionResponseViaReturn &&)
        -> ExceptionResponseViaReturn & = default;

    explicit ExceptionResponseViaReturn(const std::exception &except) {
        text = except.what();
    }

    void sendResponse(Req req, Resp resp) override {
        if (auto Accept = req.raw->headers().get("Accept")) {
            std::cout << Accept << std::endl;

            resp.send(Code::Internal_Server_Error,
                      R"({"message": "exception"})", jsonMimeType());
        } else {
            resp.send(Code::Internal_Server_Error, text);
        }
    }

    ~ExceptionResponseViaReturn() override;

  private:
    std::string text;
};

class RawStringResponse : public ResponseViaReturn {

  public:
    RawStringResponse(const RawStringResponse &) = default;
    RawStringResponse(RawStringResponse &&) = default;

    auto operator=(const RawStringResponse &) -> RawStringResponse & = default;
    auto operator=(RawStringResponse &&) -> RawStringResponse & = default;

    explicit RawStringResponse(std::string_view response, Code rCode = Code::Ok,
                               MediaType mime = {})
        : text(response), retCode(rCode), mimeType(std::move(mime)) {}

    void sendResponse(Req /*ununsed*/, Resp resp) override {
        resp.send(retCode, text, mimeType);
    }

    ~RawStringResponse() override;

  private:
    std::string text;
    Code retCode;
    MediaType mimeType;
};

class RouterWrapper {

  public:
    template <class> static inline constexpr bool always_false_v = false;

    using callbackDecl_t = std::unique_ptr<ResponseViaReturn>(Req, Resp);
    using callbackNoRetDecl_t = void(Req, Resp);

    using respviaretfn_t = std::function<callbackDecl_t>;
    using respnotviaretfn_t = std::function<callbackNoRetDecl_t>;

    using variant_t = std::variant<respviaretfn_t, respnotviaretfn_t>;

    void call(Resp &resp, Req &req,
              std::unique_ptr<ResponseViaReturn> &responseWrapper) {

        std::visit(
            [&](auto &&arg) {
                using T = std::decay_t<decltype(arg)>;
                if constexpr (std::is_same_v<T, respnotviaretfn_t>) {
                    if (arg) {
                        arg(req, resp);
                    }
                } else if constexpr (std::is_same_v<T, respviaretfn_t>) {
                    if (arg) {
                        responseWrapper = arg(req, resp);
                        responseWrapper->sendResponse(req, resp);
                    }
                } else {
                    static_assert(always_false_v<T>, "non-exhaustive visitor!");
                }
            },
            func);
    }

    auto operator()(const Pistache::Rest::Request &request,
                    Pistache::Http::ResponseWriter response)
        -> Pistache::Rest::Route::Result {
        Resp resp(response);
        Req req(request);

        prepareReqResp(req, resp);

        std::unique_ptr<ResponseViaReturn> responseWrapper;

        try {
            call(resp, req, responseWrapper);
        } catch (const std::exception &e) {
            ExceptionResponseViaReturn except(e);
            except.sendResponse(req, resp);
        }

        return Pistache::Rest::Route::Result::Ok;
    }

    static void prepareReqResp(Req &req, Resp &resp) {
        req.resp = &resp;
        // req.session.req = &req;
        // req.session.resp = &resp;
    }

    explicit RouterWrapper(respnotviaretfn_t callback)
        : func(std::move(callback)) {}

    explicit RouterWrapper(respviaretfn_t callback)
        : func(std::move(callback)) {}

  private:
    variant_t func;
};

inline auto callback_fn_cast(
    std::function<std::unique_ptr<ResponseViaReturn>(Req, Resp)> fnptr) {
    return fnptr;
}

template <class Signature,
          typename = std::enable_if_t<std::is_void<
              typename std::invoke_result<Signature, Req, Resp>::type>::value>>
inline auto callback_fn_cast(std::function<Signature> fnptr)
    -> RouterWrapper::respnotviaretfn_t {
    return fnptr;
}

inline auto callback_fn_cast(void (*fnptr)(Req, Resp))
    -> RouterWrapper::respnotviaretfn_t {
    return fnptr;
}

} // namespace httpwrappers

/**
 *@file CController.hpp
 * @author Fabio Rossini Sluzala ()
 * @brief Controller base class for use with CPistacheEndpoint
 * @version 0.1
 *
 */


struct httpStreamPack {
    const Pistache::Rest::Request &request;
    Pistache::Http::ResponseWriter &response;

    httpStreamPack(const Pistache::Rest::Request &req,
                   Pistache::Http::ResponseWriter &resp)
        : request(req), response(resp) {}
};

/**
 *@brief CControler base class
 *
 */
class CController {
    size_t min_json_body_size{0}, max_json_body_size{4 * 1024};

  protected:
    /**
     *@brief Nome do campo de hash do input json
     *
     */
    std::string defaulthashfield = "_hash";

    /**
     *@brief Ativa ou não a checagem de hash
     *
     */
    bool habilita_hash_input_json = false;

  public:
    using msg_pair_t = std::pair<bool, std::string>;

    const static Pistache::Http::Mime::MediaType JSON_RETURN;

    static void returnPocoJson(Pistache::Http::Code code,
                               const Poco::JSON::Object::Ptr &json,
                               Pistache::Http::ResponseWriter &response);

    static void Send(Pistache::Http::ResponseWriter &response,
                     Pistache::Http::Code code,
                     const Poco::JSON::Object::Ptr &json);

    static auto get_ip_host_from_header(const Pistache::Rest::Request &request)
        -> std::pair<std::string, std::string>;
    static auto get_ip_host_from_request(const Pistache::Rest::Request &request)
        -> std::pair<std::string, std::string>;

    auto input_json(httpStreamPack httpdata) -> Poco::JSON::Object::Ptr;
    static auto get_auth(httpStreamPack httpdata) -> std::optional<std::string>;
    static auto default_json_return(bool success, const std::string &msg)
        -> Poco::JSON::Object::Ptr;

    static auto default_json_return(bool success, const std::string &msg,
                                    const Poco::UUID &uuid)
        -> Poco::JSON::Object::Ptr;

    static auto default_json_return_as_str(bool success, const std::string &msg)
        -> std::string;

    static void throw_json_http_exception
        [[noreturn]] (Pistache::Http::Code code, bool success,
                      const std::string &msg,
                      Pistache::Http::ResponseWriter &response);

    static void throw_http_exception
        [[noreturn]] (Pistache::Http::Code code,
                      const std::string &fullreturndata);

    auto valida_hash_request(const Poco::JSON::Object::Ptr &param,
                             Pistache::Http::ResponseWriter &response) -> bool;

    static auto hash_json(const Poco::JSON::Object::Ptr &param,
                          const std::string &ignorefield)
        -> Poco::DigestEngine::Digest;

    static auto hash_json_cmp(const Poco::JSON::Object::Ptr &param,
                              const std::string &hashfield) -> bool;

    static auto response_file(const std::string &fullpath,
                              Pistache::Http::ResponseWriter &response) -> bool;

    static auto should_response_html(const Pistache::Rest::Request &request)
        -> bool;

    template <class stream_t>
    auto response_stream(const stream_t &inputstream,
                         Pistache::Http::ResponseWriter &response) -> bool {
        inputstream.seekg(0, std::ios::end);
        auto filesize = inputstream.tellg();
        inputstream.seekg(0, std::ios::beg);

        response.setMime(Pistache::Http::Mime::MediaType(
            Pistache::Http::Mime::Type::Application,
            Pistache::Http::Mime::Subtype::Ext,
            Pistache::Http::Mime::Suffix::Zip));

        auto stream = response.stream(Pistache::Http::Code::Ok,
                                      static_cast<size_t>(filesize));

        /**
         *@brief Executa a cópia do ifstream para a saída do pistache
         *
         * @todo pesquisar uma maneira mais eficiente com chunks e/ou melhorar a
         *implementação do pistache e enviar como pull request
         */
        for (auto it = std::istreambuf_iterator<char>(inputstream),
                  end = std::istreambuf_iterator<char>();
             it != end; it++) {
            char chr = *it;
            stream.write(&chr, 1);
        }
        stream << Pistache::Http::ends;

        return true;
    }

    /**
     *@brief Function CPistacheEndpoint calls to the controller register the
     *routes
     *
     */
    virtual void register_routes(const std::string & /*unused*/,
                                 Pistache::Rest::Router & /*unused*/);

    auto operator=(const CController &) -> CController & = delete;
    auto operator=(CController &&) -> CController & = delete;

    /**
     *@brief Ativa ou desativa a checagem de hash no input json das rotas, campo
     *_hash no json
     *
     * @param enable true - ativa a checagem de hash
     */
    void enableInputHashCheck(bool enable) {
        habilita_hash_input_json = enable;
    }

    template <class T>
    void route_get(Pistache::Rest::Router &router, const std::string &routepath,
                   T routefun) {
        Pistache::Rest::Routes::Get(router, routepath, routefun);
    }

    template <class T>
    void route_post(Pistache::Rest::Router &router,
                    const std::string &routepath, T routefun) {
        Pistache::Rest::Routes::Post(router, routepath, routefun);
    }

    CController() = default;
    CController(const CController &) = default;
    CController(CController &&) = default;

    virtual ~CController() = default;
};

/**
 *@file CPistacheEndpoint.hpp
 * @author Fabio Rossini Sluzala ()
 * @brief Pistache webserver helper with WebControllers
 * @version 0.1
 *
 * @copyright Copyright (c) 2021
 *
 */


/**
 *@brief CPistacheEndpoint webserver manager, the same program can have many of
 *this and each can have many WebControllers objects attached
 *
 */
class CPistacheEndpoint {
    /**
     *@brief Attached WebControllers vector
     * Maybe a deque or other non contiguous container will be a better option?
     */
    std::vector<std::unique_ptr<CController>> WebControllers;

  public:
    /**
     *@brief Initialize server options
     *
     * @param addr The address and port of the server
     * @param thr The number of threads the server is allowed to use
     */
    void init(Pistache::Address addr, size_t thr = 2);
    void init(Pistache::Address addr,
              const Pistache::Http::Endpoint::Options &options);

    auto getPort() const -> Pistache::Port {
        return httpEndpoint ? httpEndpoint->getPort() : Pistache::Port{0};
    }

    [[nodiscard]] auto getEndpoint() const
        -> const std::shared_ptr<Pistache::Http::Endpoint> & {
        return httpEndpoint;
    }

    /**
     *@brief Start pistache server threaded
     *
     */
    void start();

    /**
     *@brief Shutdown with safe the pistache server
     *
     */
    void stop();

    /**
     *@brief Attaches new CController derivated class to the server
     *
     * @param controller the controller
     * @param urlnamespace the base uri of the controller routes
     */
    void register_controller(std::unique_ptr<CController> &&controller,
                             const std::string &urlnamespace = "");

    /**
     * @brief Construct a new CPistacheEndpoint object
     *
     */
    CPistacheEndpoint();

    auto get_router() -> Pistache::Rest::Router & { return router; }

    /**
     *@brief Disable de construction of CPistacheEndpoint
     *
     */
    auto operator=(const CPistacheEndpoint &) -> CPistacheEndpoint & = delete;
    CPistacheEndpoint(const CPistacheEndpoint &) = delete;

    auto operator=(CPistacheEndpoint &&) -> CPistacheEndpoint & = default;
    CPistacheEndpoint(CPistacheEndpoint &&) = default;

    ~CPistacheEndpoint() = default;

  private:
    /**
     *@brief Internal setup routes functions
     *
     */
    static void setupRoutes();

    /**
     *@brief Route to serve files, disabled actually
     *
     * @param request pistache web request data
     * @param response pistache web response writer
     */
    void staticfile(const Pistache::Rest::Request &request,
                    const Pistache::Http::ResponseWriter &response);

    std::shared_ptr<Pistache::Http::Endpoint> httpEndpoint;
    Pistache::Rest::Router router;
};

namespace httpwrappers {
class JsonResponse : public ResponseViaReturn {

  public:
    JsonResponse(const JsonResponse &) = default;
    JsonResponse(JsonResponse &&) = default;

    auto operator=(const JsonResponse &) -> JsonResponse & = default;
    auto operator=(JsonResponse &&) -> JsonResponse & = default;

    explicit JsonResponse(Poco::JSON::Object::Ptr response,
                          Code rCode = Code::Ok)
        : respData(std::move(response)), retCode(rCode) {}

    void sendResponse(Req /*ununsed*/, Resp resp) override {
        if (respData.isNull()) {
            resp.send(retCode, "{}", jsonMimeType());
        } else {
            std::stringstream sstr;
            try {
                respData->stringify(sstr);
            } catch (...) {
                sstr.str("{}");
            }
            resp.send(retCode, sstr.str(), jsonMimeType());
        }
    }

    ~JsonResponse() override;

  private:
    Poco::JSON::Object::Ptr respData;
    Code retCode;
};
} // namespace httpwrappers

namespace webapp {

using namespace httpwrappers;

class WebApp {
  public:
    auto getPort() const -> Pistache::Port {
        return httpEndpoint ? httpEndpoint->getPort() : Pistache::Port{0};
    }

    auto init(Address addr, size_t thr) -> WebApp & {
        httpEndpoint = std::make_shared<Pistache::Http::Endpoint>(addr);

        auto opts =
            Pistache::Http::Endpoint::options().threads(static_cast<int>(thr));
        opts.flags(Pistache::Tcp::Options::ReuseAddr);

        httpEndpoint->init(opts);

        return *this;
    }

    auto startAsync() -> WebApp & {
        httpEndpoint->setHandler(router.handler());
        httpEndpoint->serveThreaded();

        return *this;
    }

    auto start(const std::function<void()> &callback) -> WebApp & {
        startAsync();

        if (callback) {
            callback();
        }

        while (keepRunning) {
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }

        return *this;
    }

    auto stop() -> WebApp & {
        keepRunning = false;
        if (httpEndpoint) {
            httpEndpoint->shutdown();
        }

        return *this;
    }

    auto get_router() -> Pistache::Rest::Router & { return router; }

    template <class T>
    auto get(const std::string &resource, T func) -> WebApp & {
        router.get(resource, RouterWrapper(callback_fn_cast(func)));
        return *this;
    }

    template <class T>
    auto post(const std::string &resource, T func) -> WebApp & {
        router.post(resource, RouterWrapper(callback_fn_cast(func)));
        return *this;
    }

    template <class T>
    auto put(const std::string &resource, T func) -> WebApp & {
        router.put(resource, RouterWrapper(callback_fn_cast(func)));
        return *this;
    }

    template <class T>
    auto del(const std::string &resource, T func) -> WebApp & {
        router.del(resource, RouterWrapper(callback_fn_cast(func)));
        return *this;
    }

    template <class T>
    auto patch(const std::string &resource, T func) -> WebApp & {
        router.patch(resource, RouterWrapper(callback_fn_cast(func)));
        return *this;
    }

    template <class T>
    auto options(const std::string &resource, T func) -> WebApp & {
        router.options(resource, RouterWrapper(callback_fn_cast(func)));
        return *this;
    }

    template <class T>
    auto head(const std::string &resource, T func) -> WebApp & {
        router.head(resource, RouterWrapper(callback_fn_cast(func)));
        return *this;
    }

    template <class T> auto notfound(T func) -> WebApp & {
        router.addNotFoundHandler(RouterWrapper(callback_fn_cast(func)));
        return *this;
    }

    WebApp(const WebApp &) = delete;
    auto operator=(const WebApp &) -> WebApp & = delete;

    WebApp(const WebApp &&) = delete;
    auto operator=(const WebApp &&) -> WebApp & = delete;

    WebApp() = default;
    WebApp(Address addr, size_t thr) { init(addr, thr); }
    WebApp(uint16_t port, size_t thr) { init({Ipv4::any(), port}, thr); }
    ~WebApp();

  protected:
    void prepareReqResp(Req &req, Resp &resp);

    std::shared_ptr<Pistache::Http::Endpoint> httpEndpoint;
    Pistache::Rest::Router router;
    std::atomic<bool> keepRunning{true};
};

} // namespace webapp

/**
 *@file WebInputValidator.hpp
 * @author Fabio Rossini Sluzala ()
 * @brief Desenhado para validar campos json com pistache
 * @version 0.1
 * @date 2021-08-04
 *
 * @copyright Copyright (c) 2021
 *
 */


class WebInputValidator {
    ControllerInputValidator inputValidator;
    Pistache::Http::ResponseWriter &response;
    std::function<void(ControllerInputValidator &)> fn_obj;

  public:
    /**
     *@brief Efetura a validação dos campos do json e seta o retorno em caso de
     *falha
     *
     * @return true validado com sucesso
     * @return false falha de validação. Response setado com os erros de
     *validação. Rota deve retornar
     */
    auto validate() -> bool;

    /**
     *@brief Construct a new Web Input Validator object
     *
     * @param parameters dados que chegaram no body da rota parseado para objeto
     *json
     * @param resp objeto de resposta do pistache
     * @param cb callback para efetuar as validações do usando um objeto
     *ControllerInputValidator
     */
    WebInputValidator(const Poco::JSON::Object::Ptr &parameters,
                      Pistache::Http::ResponseWriter &resp,
                      std::function<void(ControllerInputValidator &)> cb)
        : inputValidator(parameters), response(resp), fn_obj(std::move(cb)) {}
};

namespace PistacheCustomHttpHeaders {
class LastModified : public Pistache::Http::Header::Header {
  public:
    // NOLINTNEXTLINE
    NAME("Last-Modified")

    void parseRaw(const char *str, size_t len) override {
        formatedDate.append(str, len);
    }

    // NOLINTNEXTLINE
    void write(std::ostream &os) const override {
        if (formatedDate.empty()) {
            return;
        }

        os << formatedDate;
    }

    static auto getTimeFromStr(const std::string &dateTime) -> time_t {
        std::tm tmHeader{};
        std::stringstream ssdate(dateTime);
        ssdate >> std::get_time(&tmHeader, "%a, %d %b %Y %H:%M:%S %Z");

        return std::mktime(&tmHeader);
    }

    [[nodiscard]] auto getTimeT() const -> std::time_t {
        return getTimeFromStr(formatedDate);
    }

    static auto format(std::time_t cftime) -> std::string {
        std::array<char, 48> buffer{};
        std::tm tm_time{};
#if defined(_WIN32) || defined(_WIN64)
        // Use gmtime_s on Windows
        errno_t err = gmtime_s(&tm_time, &cftime);
        if (err != 0) {
            // Unable to convert time
            return {};
        }
#else
        // Use gmtime_r on POSIX
        if (!gmtime_r(&cftime, &tm_time)) {
            // Unable to convert time
            return {};
        }
#endif
        size_t strft_res_sz =
            strftime(buffer.data(), buffer.size(), "%a, %d %b %Y %H:%M:%S GMT",
                     &tm_time);

        return {buffer.data(), strft_res_sz};
    }

    template <class T>
    static auto timeCast(std::chrono::time_point<T> timePoint) -> time_t {
        using namespace std::chrono;
        auto sctp = time_point_cast<system_clock::duration>(
            timePoint - std::chrono::time_point<T>::clock::now() +
            system_clock::now());
        return system_clock::to_time_t(sctp);
    }

    template <class T>
    static auto format(std::chrono::time_point<T> timePoint) -> std::string {
        return format(timeCast(timePoint));
    }

    static auto make(std::time_t cftime) {
        return std::make_shared<LastModified>(cftime);
    }

    template <class T> static auto make(std::chrono::time_point<T> timePoint) {
        return std::make_shared<LastModified>(timePoint);
    }

    LastModified() = default;
    LastModified(const LastModified &) = default;
    LastModified(LastModified &&) = delete;
    auto operator=(const LastModified &) -> LastModified & = default;
    auto operator=(LastModified &&) -> LastModified & = delete;

    explicit LastModified(std::string Date) : formatedDate(std::move(Date)) {}
    explicit LastModified(std::time_t cftime) : formatedDate(format(cftime)) {}

    template <class T>
    explicit LastModified(std::chrono::time_point<T> timePoint)
        : formatedDate(format(timePoint)) {}

    ~LastModified() override;

    std::string formatedDate;
};
} // namespace PistacheCustomHttpHeaders




class TimeHandler: public Poco::Net::HTTPRequestHandler
{
public:
	void handleRequest(Poco::Net::HTTPServerRequest& request, Poco::Net::HTTPServerResponse& response) override;
	void stringify(std::ostream &responseStream, Poco::Net::HTMLForm &form);
};
}
