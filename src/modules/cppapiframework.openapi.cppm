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

export module cppapiframework.openapi;

export import cppapiframework.deps.pistache;
export import cppapiframework.deps.poco;
import cppapiframework.core;

export {
/**
 *@file DocAPI.hpp
 * @author Fabio Rossini Sluzala ()
 * @brief Helper para autodocumentação das rotas da API com swagger. Output json
 *openapi
 * @version 0.1
 * @date 2021-08-07
 *
 * @copyright Copyright (c) 2021
 *
 */


class DocAPI {
    std::fstream log;
    std::string lastroute, lastmethod;

    Poco::JSON::Object::Ptr lastroutedata;

    Poco::JSON::Object::Ptr mainobj;
    Poco::JSON::Object::Ptr paths;

    DocAPI();

  public:
    struct securitySchemaStruct {
        std::string type;
        std::string scheme;
        std::string bearerFormat;
    };

    static auto json_to_swagger(const Poco::Dynamic::Var &obj)
        -> Poco::JSON::Object::Ptr;

    static auto json_return_example_to_swagger(Poco::Dynamic::Var obj)
        -> Poco::JSON::Object::Ptr;

    static auto content_schema_json(const Poco::JSON::Object::Ptr &json)
        -> Poco::JSON::Object::Ptr;

    void register_route_in(const Pistache::Rest::Request &request);
    void register_route_body(const Poco::JSON::Object::Ptr &json);
    void register_route_param(const std::string &field);
    void register_route_resp_json(Pistache::Http::Code code,
                                  const Poco::JSON::Object::Ptr &json);
    void register_route_security(const std::string &securityName);
    void register_route_description(const std::vector<std::string> &tags,
                                    const std::string &description);

    void set_contact(const std::string &name, const std::string &email,
                     const std::string &url);
    void add_server(const std::string &description, const std::string &url);
    void set_api_info_basic(const std::string &title,
                            const std::string &description);

    void set_security_schema(const std::string &name,
                             const securitySchemaStruct &description);

    void dump();

    static auto singleton() -> DocAPI &;
};


}
