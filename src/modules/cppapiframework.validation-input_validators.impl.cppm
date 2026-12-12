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

module cppapiframework.validation;


auto ObjectValidator::validate(std::string_view fieldname,
                               const Poco::Dynamic::Var &valchk)
    -> Poco::Dynamic::Var {
    // Recebemos um valor null
    // TODO: Implementar para controlar essa checagem se retorna erro ou não?
    if (valchk.isEmpty()) {
        return {};
    }

    Poco::JSON::Object::Ptr ptr;

    try {
        ptr = valchk.extract<Poco::JSON::Object::Ptr>();
    } catch (const std::exception & /***/) {
        // std::cerr << e.what() << '\n';
        return fail_message(fieldname);
    }

    if (ptr.isNull()) {
        return fail_message(fieldname);
    }

    ControllerInputValidator inputval(ptr);

    validatefn(fieldname, inputval);

    auto responsedata = inputval.get_only_messages();

    if (responsedata.isNull()) {
        return {};
    }

    return responsedata;
}

auto ArrayValidator::validate(std::string_view fieldname,
                              const Poco::Dynamic::Var &valchk)
    -> Poco::Dynamic::Var {
    // Recebemos um valor null
    // TODO: Implementar para controlar essa checagem se retorna erro ou não?
    if (valchk.isEmpty()) {
        return {};
    }

    Poco::JSON::Array::Ptr ptr;

    try {
        ptr = valchk.extract<Poco::JSON::Array::Ptr>();
    } catch (const std::exception & /***/) {
        // std::cerr << e.what() << '\n';
        return fail_message(fieldname);
    }

    if (ptr.isNull()) {
        return fail_message(fieldname);
    }

    Poco::JSON::Object::Ptr temporaryObject;
    Poco::Dynamic::Var resultadoValidacao;

    size_t index = 0;
    for (const auto &data : (*ptr)) {
        resultadoValidacao = validatefn(fieldname, index, data);

        // faz algo com o resultado aqui, por exemplo validar por linhas
        if (resultadoValidacao.isEmpty()) {
            if (temporaryObject.isNull()) {
                temporaryObject = new Poco::JSON::Object;
            }

            temporaryObject->set(std::to_string(index), resultadoValidacao);
        }
        ++index;
    }

    return resultadoValidacao;
}

RequiredValidator::~RequiredValidator() = default;

IntegerValidator::~IntegerValidator() = default;

InputValidator::~InputValidator() = default;

EmailValidator::EmailValidator() = default;

EmailValidator::~EmailValidator() = default;

DefaultIfNotPresentValidator::~DefaultIfNotPresentValidator() = default;

ObjectValidator::~ObjectValidator() = default;

ArrayValidator::~ArrayValidator() = default;

StringLengthValidator::~StringLengthValidator() = default;

ObjectValidator::ObjectValidator(std::function<callback_t> cbfn)
    : validatefn(std::move(cbfn)) {}

auto EmailValidator::validate(std::string_view fieldname,
                              const Poco::Dynamic::Var &valchk)
    -> Poco::Dynamic::Var {
    if (valchk.isEmpty()) {
        return {};
    }

    const std::regex pattern(
        R"((?:[A-z0-9!#$%&'*+/=?^_`{|}~-]+(?:\.[A-z0-9!#$%&'*+/=?^_`{|}~-]+)*|"(?:[\x01-\x08\x0b\x0c\x0e-\x1f\x21\x23-\x5b\x5d-\x7f]|\\[\x01-\x09\x0b\x0c\x0e-\x7f])*")@(?:(?:[A-z0-9](?:[A-z0-9-]*[A-z0-9])?\.)+[A-z0-9](?:[A-z0-9-]*[A-z0-9])?|\[(?:(?:25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)\.){3}(?:25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?|[A-z0-9-]*[A-z0-9]:(?:[\x01-\x08\x0b\x0c\x0e-\x1f\x21-\x5a\x53-\x7f]|\\[\x01-\x09\x0b\x0c\x0e-\x7f])+)\]))");

    if (!regex_match(valchk.toString(), pattern)) {
        return fail_message(fieldname);
    }

    return {};
}
