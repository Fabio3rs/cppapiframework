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

export module cppapiframework.validation;

export import cppapiframework.deps.poco;
import cppapiframework.core;

export {
/**
 *@file InputValidators.hpp
 * @author Fabio Rossini Sluzala ()
 * @brief Fornece classes para validação de input de dados json
 * @todo Separar as sub-classes em arquivos próprios
 * @version 0.1
 * @date 2021-07-20
 *
 * @copyright Copyright (c) 2021
 *
 */


/**
 *@brief Base da interface de inputs usados nos validadores de input json,
 *
 */
class InputValidator {

  public:
    /**
     *@brief Retorna uma mensagem em caso de falha de validação
     *
     * @param fieldname nome do campo
     * @param valchk valor do campo
     * @return std::optional<std::string> retorno, std::nullopt se estiver tudo
     *certo, std::string para mensagem de erro
     */
    virtual auto validate(std::string_view fieldname,
                          const Poco::Dynamic::Var &valchk)
        -> Poco::Dynamic::Var = 0;

    /**
     *@brief Retorna uma mensagem em caso de falha de validação/Pode modificar o
     *conteúdo do campo com um versão do valor corrigida
     *
     * @param fieldname nome do campo
     * @param valchk valor do campo
     * @return std::optional<std::string>
     */
    virtual auto validate_and_modify(Poco::JSON::Object::Ptr jsondata,
                                     std::string_view fieldname,
                                     const Poco::Dynamic::Var &valchk)
        -> Poco::Dynamic::Var = 0;

    /**
     *@brief mensagem padrão de falha de validação
     *
     * @param fieldname nome do campo
     * @return std::string mensagem preparada para o usuário
     */
    [[nodiscard]] virtual auto fail_message(std::string_view fieldname) const
        -> std::string = 0;

    // callback for array
    virtual auto operator()(std::string_view fieldname, size_t /*ununsed*/,
                            const Poco::Dynamic::Var &valchk)
        -> Poco::Dynamic::Var {
        return validate(fieldname, valchk);
    }

    InputValidator(const InputValidator &) = default;
    auto operator=(const InputValidator &) -> InputValidator & = default;

    InputValidator(InputValidator &&) = default;
    auto operator=(InputValidator &&) -> InputValidator & = default;

    inline InputValidator() = default;
    virtual ~InputValidator();
};

/**
 *@brief Validador de email simples baseado em regex
 *@todo Mais testes no padrão de regex usado
 */
class EmailValidator : public InputValidator {

  public:
    auto validate(std::string_view fieldname, const Poco::Dynamic::Var &valchk)
        -> Poco::Dynamic::Var override;

    auto validate_and_modify(Poco::JSON::Object::Ptr /*jsondata*/,
                             std::string_view fieldname,
                             const Poco::Dynamic::Var &valchk)
        -> Poco::Dynamic::Var override {
        return validate(fieldname, valchk);
    }

    [[nodiscard]] auto fail_message(std::string_view fieldname) const
        -> std::string override {
        return fieldname.data() + std::string(" deve ser um email válido");
    }

    EmailValidator(const EmailValidator &) = default;
    auto operator=(const EmailValidator &) -> EmailValidator & = default;

    EmailValidator(EmailValidator &&) = default;
    auto operator=(EmailValidator &&) -> EmailValidator & = default;

    EmailValidator();

    ~EmailValidator() override;
};

/**
 *@brief Validador de inteiro ou conversível válido
 *@todo colocar parâmetros para tratar dados específicos
 */
class IntegerValidator : public InputValidator {

  public:
    auto validate(std::string_view fieldname, const Poco::Dynamic::Var &valchk)
        -> Poco::Dynamic::Var override {
        if (valchk.isEmpty()) {
            return {};
        }

        try {
            std::stoll(valchk.toString());
        } catch (const std::exception &) {
            return fail_message(fieldname);
        }

        return {};
    }

    auto validate_and_modify(Poco::JSON::Object::Ptr /*jsondata*/,
                             std::string_view fieldname,
                             const Poco::Dynamic::Var &valchk)
        -> Poco::Dynamic::Var override {
        return validate(fieldname, valchk);
    }

    [[nodiscard]] auto fail_message(std::string_view fieldname) const
        -> std::string override {
        return fieldname.data() + std::string(" deve ser um inteiro válido");
    }

    IntegerValidator(const IntegerValidator &) = default;
    auto operator=(const IntegerValidator &) -> IntegerValidator & = default;

    IntegerValidator(IntegerValidator &&) = default;
    auto operator=(IntegerValidator &&) -> IntegerValidator & = default;

    IntegerValidator() = default;

    ~IntegerValidator() override;
};

/**
 *@brief Validador que exige presença de um dado, pode ser qualquer tipo
 *
 */
class RequiredValidator : public InputValidator {

  public:
    auto validate(std::string_view fieldname, const Poco::Dynamic::Var &valchk)
        -> Poco::Dynamic::Var override {
        if (valchk.isEmpty()) {
            return fail_message(fieldname);
        }

        return {};
    }

    auto validate_and_modify(Poco::JSON::Object::Ptr /*jsondata*/,
                             std::string_view fieldname,
                             const Poco::Dynamic::Var &valchk)
        -> Poco::Dynamic::Var override {
        return validate(fieldname, valchk);
    }

    [[nodiscard]] auto fail_message(std::string_view fieldname) const
        -> std::string override {
        return fieldname.data() + std::string(" deve possuir um valor");
    }

    RequiredValidator(const RequiredValidator &) = default;
    auto operator=(const RequiredValidator &) -> RequiredValidator & = default;

    RequiredValidator(RequiredValidator &&) = default;
    auto operator=(RequiredValidator &&) -> RequiredValidator & = default;

    RequiredValidator() = default;

    ~RequiredValidator() override;
};

class ControllerInputValidator;

class ObjectValidator : public InputValidator {
    using callback_t = void(std::string_view, ControllerInputValidator &);

    std::function<callback_t> validatefn;

  public:
    auto validate(std::string_view fieldname, const Poco::Dynamic::Var &valchk)
        -> Poco::Dynamic::Var override;

    auto validate_and_modify(Poco::JSON::Object::Ptr /*jsondata*/,
                             std::string_view fieldname,
                             const Poco::Dynamic::Var &valchk)
        -> Poco::Dynamic::Var override {
        return validate(fieldname, valchk);
    }

    [[nodiscard]] auto fail_message(std::string_view fieldname) const
        -> std::string override {
        return fieldname.data() + std::string(" deve ser um objeto");
    }

    ObjectValidator(const ObjectValidator &) = default;
    auto operator=(const ObjectValidator &) -> ObjectValidator & = default;

    ObjectValidator(ObjectValidator &&) = default;
    auto operator=(ObjectValidator &&) -> ObjectValidator & = default;

    explicit ObjectValidator(std::function<callback_t> cbfn);

    ~ObjectValidator() override;
};

/**
 * @brief Valida campos do tipo Array
 *
 */
class ArrayValidator : public InputValidator {

    using callback_t = Poco::Dynamic::Var(std::string_view, size_t,
                                          Poco::Dynamic::Var);
    std::function<callback_t> validatefn;

  public:
    auto validate(std::string_view fieldname, const Poco::Dynamic::Var &valchk)
        -> Poco::Dynamic::Var override;

    auto validate_and_modify(Poco::JSON::Object::Ptr /*jsondata*/,
                             std::string_view fieldname,
                             const Poco::Dynamic::Var &valchk)
        -> Poco::Dynamic::Var override {
        return validate(fieldname, valchk);
    }

    [[nodiscard]] auto fail_message(std::string_view fieldname) const
        -> std::string override {
        return fieldname.data() + std::string(" deve ser um array");
    }

    ArrayValidator(const ArrayValidator &) = default;
    auto operator=(const ArrayValidator &) -> ArrayValidator & = default;

    ArrayValidator(ArrayValidator &&) = default;
    auto operator=(ArrayValidator &&) -> ArrayValidator & = default;

    explicit ArrayValidator(std::function<callback_t> cbfn)
        : validatefn(std::move(cbfn)) {}

    ~ArrayValidator() override;
};

template <class... Types> class OrValidator : public InputValidator {
    std::tuple<Types...> rules;

    static void validate_or(InputValidator &val, std::string_view fieldname,
                            const Poco::Dynamic::Var &valchk, bool &success,
                            Poco::JSON::Array::Ptr &resultInfo) {
        if (success) {
            return; // sucesso já, não precisa dar push
        }

        auto valres = val.validate(fieldname, valchk);
        if (valres.isEmpty()) {
            success = true;
        } else {
            if (resultInfo.isNull()) {
                resultInfo = new Poco::JSON::Array;
            }

            resultInfo->add(valres);
        }
    }

  public:
    auto validate(std::string_view fieldname, const Poco::Dynamic::Var &valchk)
        -> Poco::Dynamic::Var override {
        bool success = false;
        Poco::JSON::Array::Ptr resultInfo;

        std::apply(
            [fieldname, &valchk, &resultInfo, &success](auto &&...args) {
                ((validate_or(args, fieldname, valchk, success, resultInfo)),
                 ...);
            },
            rules);

        if (!success) {
            Poco::JSON::Object::Ptr result(new Poco::JSON::Object);

            result->set(
                "mensagem",
                "Valor inválido, deve atender uma das regras a seguir:");
            result->set("regras", resultInfo);

            return result;
        }

        return {};
    }

    auto validate_and_modify(Poco::JSON::Object::Ptr /*jsondata*/,
                             std::string_view fieldname,
                             const Poco::Dynamic::Var &valchk)
        -> Poco::Dynamic::Var override {
        return validate(fieldname, valchk);
    }

    [[nodiscard]] auto fail_message(std::string_view fieldname) const
        -> std::string override {
        return fieldname.data() + std::string(" deve possuir um valor");
    }

    OrValidator(const OrValidator &) = default;
    auto operator=(const OrValidator &) -> OrValidator & = default;

    OrValidator(OrValidator &&) noexcept = default;
    auto operator=(OrValidator &&) noexcept -> OrValidator & = default;

    explicit OrValidator(Types &&...args)
        : InputValidator(), rules(std::forward<Types>(args)...) {}

    ~OrValidator() override = default;
};

template <class... Types> inline auto make_orvalidator(Types &&...args) {
    return OrValidator<Types...>(std::forward<Types>(args)...);
}

class StringLengthValidator : public InputValidator {
    size_t min{1};
    size_t max;

  public:
    auto validate(std::string_view fieldname, const Poco::Dynamic::Var &valchk)
        -> Poco::Dynamic::Var override {

        if (valchk.isEmpty()) {
            return fail_message(fieldname);
        }

        std::string str = valchk.toString();
        if (str.empty() && min > 0) {
            return fail_message_empty(fieldname);
        }
        if (str.size() >= min && str.size() <= max) {
            return {};
        }
        return fail_message(fieldname);
    }

    auto validate_and_modify(Poco::JSON::Object::Ptr /*jsondata*/,
                             std::string_view fieldname,
                             const Poco::Dynamic::Var &valchk)
        -> Poco::Dynamic::Var override {
        return validate(fieldname, valchk);
    }

    [[nodiscard]] auto fail_message(std::string_view fieldname) const
        -> std::string override {
        std::string fail_message;
        fail_message.reserve(56);

        fail_message.append(fieldname);
        fail_message.append(" deve ter entre ");
        fail_message.append(std::to_string(min));
        fail_message.append(" e ");
        fail_message.append(std::to_string(max));
        fail_message.append(" caracteres");

        return fail_message;
    }

    [[nodiscard]] static auto fail_message_empty(std::string_view fieldname)
        -> std::string {
        std::string fail_message;
        fail_message.reserve(16);

        fail_message.append(fieldname);
        fail_message.append(" não pode ser vazio");

        return fail_message;
    }

    StringLengthValidator(const StringLengthValidator &) = default;
    auto operator=(const StringLengthValidator &)
        -> StringLengthValidator & = default;

    StringLengthValidator(StringLengthValidator &&) = default;
    auto operator=(StringLengthValidator &&)
        -> StringLengthValidator & = default;

    StringLengthValidator(size_t minimum, size_t maximum)
        : min(minimum), max(maximum) {}

    explicit StringLengthValidator()
        : max(std::numeric_limits<size_t>::max()) {}

    ~StringLengthValidator() override;
};

template <class T> class InArrayValidator : public InputValidator {
    T dataarray;
    bool empty_pass;

  public:
    auto validate(std::string_view fieldname, const Poco::Dynamic::Var &valchk)
        -> Poco::Dynamic::Var override {
        if (empty_pass && valchk.isEmpty()) {
            return fail_message(fieldname);
        }

        try {
            auto itinst = std::find(dataarray.begin(), dataarray.end(), valchk);

            if (itinst == dataarray.end()) {
                return fail_message(fieldname);
            }
        } catch (const std::exception &e) {
            std::cerr << e.what() << std::endl;
            return fail_message(fieldname);
        }

        return {};
    }

    auto validate_and_modify(Poco::JSON::Object::Ptr /*jsondata*/,
                             std::string_view fieldname,
                             const Poco::Dynamic::Var &valchk)
        -> Poco::Dynamic::Var override {
        return validate(fieldname, valchk);
    }

    template <class C,
              typename = std::enable_if_t<std::is_arithmetic<C>::value>>
    static auto convert(C val) -> std::string {
        return std::to_string(val);
    }

    static auto convert(const std::string &val) -> std::string { return val; }
    static auto convert(std::string_view val) -> std::string {
        return val.data();
    }

    [[nodiscard]] auto fail_message(std::string_view fieldname) const
        -> std::string override {
        std::string msg = fieldname.data() +
                          std::string(" deve ser um dos seguintes itens: [");

        bool first = true;

        for (const auto &item : dataarray) {
            if (!first) {
                msg += ", ";
            }

            first = false;

            msg += convert(item);
        }

        msg += "]";

        return msg;
    }

    InArrayValidator(const InArrayValidator &) = default;
    auto operator=(const InArrayValidator &) -> InArrayValidator & = default;

    InArrayValidator(InArrayValidator &&) noexcept = default;
    auto operator=(InArrayValidator &&) noexcept
        -> InArrayValidator & = default;

    explicit InArrayValidator(T allowed_values, bool allow_empty = false)
        : InputValidator(), dataarray(std::move(allowed_values)),
          empty_pass(allow_empty) {}

    ~InArrayValidator() override = default;
};

/**
 *@brief Aplica um valor se o input estiver vazio
 *
 */
class DefaultIfNotPresentValidator : public InputValidator {
    const Poco::Dynamic::Var default_value;

  public:
    /**
     *@brief Does nothing
     *
     * @return std::optional<std::string> std::nullopt
     */
    auto validate(std::string_view /*fieldname*/, const Poco::Dynamic::Var &
                  /*s*/) -> Poco::Dynamic::Var override {
        return {};
    }

    /**
     *@brief Modifica o input se não houver o valor padrão
     *
     * @param jsondata json da requisição
     * @param fieldname nome do campo
     * @param valchk valor do campo
     * @return std::optional<std::string> sempre retorna std::nullopt
     */
    auto validate_and_modify(Poco::JSON::Object::Ptr jsondata,
                             std::string_view fieldname,
                             const Poco::Dynamic::Var &valchk)
        -> Poco::Dynamic::Var override {
        if (valchk.isEmpty()) {
            jsondata->set(fieldname.data(), default_value);
        }
        return {};
    }

    [[nodiscard]] auto fail_message(std::string_view fieldname) const
        -> std::string override {
        return fieldname.data();
    }

    DefaultIfNotPresentValidator(const DefaultIfNotPresentValidator &) =
        default;
    auto operator=(const DefaultIfNotPresentValidator &)
        -> DefaultIfNotPresentValidator & = delete;

    DefaultIfNotPresentValidator(DefaultIfNotPresentValidator &&) = default;
    auto operator=(DefaultIfNotPresentValidator &&)
        -> DefaultIfNotPresentValidator & = delete;

    explicit DefaultIfNotPresentValidator(const Poco::Dynamic::Var &dval)
        : default_value(dval) {}

    ~DefaultIfNotPresentValidator() override;
};

/**
 *@file ControllerInputValidator.hpp
 * @author Fabio Rossini Sluzala ()
 * @brief Implementação de templates para rodar a validação de campos de json
 * @version 0.1
 * @date 2021-08-04
 *
 * @copyright Copyright (c) 2021
 *
 */


class ControllerInputValidator {
    const Poco::JSON::Object::Ptr parameters;
    Poco::JSON::Object::Ptr resultadofinal;
    Poco::JSON::Object::Ptr resobj;
    bool validation_failed{};

  public:
    std::string RESULT{"resultado"};
    std::string SUCCESS{"sucesso"};
    std::string MESSAGE{"mensagem"};
    std::string DEFAULT_MESSAGE{"Falha na validação de um ou mais campos"};
    std::string UNKNOWN_FIELD{"Não é um parâmetro reconhecido"};

    /**
     *@brief pequeno helper que recebe um pair e guarda o first como
     *std::string_view, criado para ser usado em conjunto com
     *find_values_not_in_list para testar se um campo json está fora da lista de
     *validação
     *
     */
    struct pair_first {
        std::string_view str;

        auto operator==(const std::string &strtocmp) const -> bool {
            return strtocmp == str;
        }

        // NOLINTNEXTLINE(hicpp-explicit-conversions)
        template <class P> pair_first(const P &pair) : str(pair.first) {}
    };

    static void push_validation_msg(const Poco::Dynamic::Var &var,
                                    Poco::JSON::Array &data) {
        if (var.isEmpty()) {
            return;
        }

        data.add(var);
    }

    /**
     *@brief Registra mensagens de erro de validação
     *
     * @param fieldname nome do campo
     * @param arr lista de mensagens de erro
     */
    void push_val_list(std::string_view fieldname,
                       const Poco::JSON::Array &arr) {
        if (arr.size() == 0) {
            return;
        }

        /**
         *@brief "Lazy pointer", alocando apenas se houver necessidade
         *
         */
        if (resultadofinal.isNull()) {
            resultadofinal = new Poco::JSON::Object;
            resultadofinal->set(SUCCESS, false);
            resultadofinal->set(MESSAGE, DEFAULT_MESSAGE);
        }

        if (resobj.isNull()) {
            resobj = new Poco::JSON::Object;
        }

        validation_failed = true;
        resobj->set(fieldname.data(), arr);
    }

    /**
     *@brief Efetua validação de um campo específico do json e grava os erros de
     *validação
     *
     * @tparam Types InputValidator
     * @param fieldname nome do campo
     * @param args sequencia de objetos de validadores para serem testados com
     *os dados do campo
     * @return true um ou mais validadores falharam
     * @return false não houveram falhas
     */
    template <class... Types>
    auto validate_input(std::string_view fieldname, Types... args) -> bool {
        const Poco::Dynamic::Var data = parameters->get(fieldname.data());
        Poco::JSON::Array result;

        ((push_validation_msg(args.validate(fieldname, data), result)), ...);

        bool failed = result.size() > 0;
        push_val_list(fieldname, result);

        return failed;
    }

    template <class N, class T>
    auto validate_input_custom(N name, T data) -> bool {
        return std::apply(
            [&](auto &&...validation_list) {
                return validate_input(name, validation_list...);
            },
            data);
    }

    /**
     *@brief Valida se o json possui campos que não estão na lista de validação
     *
     * @tparam Types std::pair(std::string_view, {...})...
     * @param args std::pair(nome_campo, std::tuple{ validadores })...
     * @return auto .
     */
    template <class... Types> auto find_values_not_in_list(Types... args) {
        const std::array<pair_first,
                         std::tuple_size<std::tuple<Types...>>::value>
            valid = {std::forward<Types>(args)...};

        for (const auto &item : *parameters) {
            auto itval = std::find(valid.begin(), valid.end(), item.first);

            if (itval == valid.end()) {
                Poco::JSON::Array resultmsg;
                resultmsg.add(UNKNOWN_FIELD);

                push_val_list(item.first, resultmsg);
            }
        }
    }

    /**
     *@brief Valida os tipos dos parâmetros do json e valida se há parâmetros
     *desconhecidos
     *
     * @tparam Types std::pair(std::string_view, {...})...
     * @param args std::pair(nome_campo, std::tuple{ validadores })...
     * @return true ocorreu um erro
     * @return false não foi encontrado problema
     */
    template <class... Types> auto full_validation(Types... args) -> bool {
        bool result = false;

        ((result |= validate_input_custom(args.first, args.second)), ...);

        find_values_not_in_list(std::forward<Types>(args)...);

        return result;
    }

    /**
     *@brief Recebe um json de resposta ao usuário
     *
     * @return auto Poco::JSON::Object::Ptr
     */
    auto get_response() {
        if (!resultadofinal.isNull()) {
            resultadofinal->set(RESULT, resobj);
        }
        return resultadofinal;
    }

    [[nodiscard]] auto get_only_messages() const { return resobj; }

    [[nodiscard]] auto get_parameters() const { return parameters; }

    /**
     *@brief Construct a new Controller Input Validator object
     *
     * @param inputvalues json com os dados para serem validados
     */
    explicit ControllerInputValidator(
        const Poco::JSON::Object::Ptr &inputvalues)
        : parameters(inputvalues) {
        validation_failed = false;
    }
};

/**
 *@file ControllerInputModifier.hpp
 * @author Fabio Rossini Sluzala ()
 * @brief Validador e modificador de input
 * @version 0.1
 * @date 2021-07-26
 *
 * @copyright Copyright (c) 2021
 *
 */


/**
 *@brief Valida e pode modificar o json de input de dados
 *
 */
class ControllerInputModifier {
    Poco::JSON::Object::Ptr parameters;
    Poco::JSON::Object::Ptr resultadofinal;
    Poco::JSON::Object::Ptr resobj;
    bool validation_failed;

  public:
    static void push_validation_msg(const std::optional<std::string> &str,
                                    Poco::JSON::Array &data) {
        if (!str.has_value()) {
            return;
        }

        data.add(str.value());
    }

    void push_val_list(std::string_view fieldname,
                       const Poco::JSON::Array &arr) {
        if (arr.size() == 0) {
            return;
        }

        /**
         *@brief "Lazy pointer", alocando apenas se houver necessidade
         *
         */
        if (resultadofinal.isNull()) {
            resultadofinal = new Poco::JSON::Object;
            resultadofinal->set("sucesso", false);
            resultadofinal->set("mensagem",
                                "Falha na validação de um ou mais campos");
        }

        if (resobj.isNull()) {
            resobj = new Poco::JSON::Object;
        }

        validation_failed = true;
        resobj->set(fieldname.data(), arr);
    }

    /**
     *@brief Chama os validadores indicados do input
     *
     * @tparam Types tipos das classes de validação, devem seguir o padrão da
     *classe InputValidator
     * @param fieldname nome do campo
     * @param args lista de objetos de classe de validação
     * @return true validação falhou
     * @return false o campo passou por todos os testes com sucesso
     */
    template <class... Types>
    auto validate_input(std::string_view fieldname, Types... args) -> bool {
        const Poco::Dynamic::Var data = parameters->get(fieldname.data());
        Poco::JSON::Array result;

        ((push_validation_msg(
             args.validate_and_modify(parameters, fieldname, data), result)),
         ...);

        bool failed = result.size() > 0;
        push_val_list(fieldname, result);

        return failed;
    }

    /**
     *@brief Lê a resposta dos validadores
     *
     * @return auto Json com dados de validação a ser apresentado ao usuário
     */
    auto get_response() {
        if (!resultadofinal.isNull()) {
            resultadofinal->set("resultado", resobj);
        }
        return resultadofinal;
    }

    // NOLINTNEXTLINE(hicpp-explicit-conversions)
    ControllerInputModifier(const Poco::JSON::Object::Ptr &inputvalues)
        : parameters(inputvalues) {
        validation_failed = false;
    }
};

namespace ShortValidationsName {

using required = RequiredValidator;
using email = EmailValidator;
using integer = IntegerValidator;
using object = ObjectValidator;
using array = ArrayValidator;
using stringlen = StringLengthValidator;
using nullable = DefaultIfNotPresentValidator;

} // namespace ShortValidationsName

class ValidatorException : public std::exception {
    std::string msg, fieldname;

  public:
    [[nodiscard]] auto what() const noexcept -> const char * override;

    inline ValidatorException(std::string textmsg, std::string fname) noexcept
        : msg(std::move(textmsg)), fieldname(std::move(fname)) {}

    [[nodiscard]] auto to_json() const -> Poco::JSON::Object::Ptr;

    ValidatorException(const ValidatorException &) = default;
    auto operator=(const ValidatorException &)
        -> ValidatorException & = default;

    ValidatorException(ValidatorException &&) = default;
    auto operator=(ValidatorException &&) -> ValidatorException & = default;

    ~ValidatorException() override = default;
};

class Validator {
  public:
    static inline auto parse_json_from_string(const std::string &str)
        -> Poco::JSON::Object::Ptr {
        Poco::JSON::Parser parser;
        Poco::Dynamic::Var jsonvar = parser.parse(str);
        return jsonvar.extract<Poco::JSON::Object::Ptr>();
    }

    static inline auto
    request_to_json(const Pistache::Rest::Request &request, size_t minsize = 0,
                    size_t maxsize = std::numeric_limits<size_t>::max())
        -> Poco::JSON::Object::Ptr {
        if (request.body().size() < minsize) {
            throw ValidatorException("Input data is small than expected",
                                     "input");
        }

        if (request.body().size() > maxsize) {
            throw ValidatorException("Input data is larger than expected",
                                     "input");
        }

        return parse_json_from_string(request.body());
    }

    static inline auto is_alphanum(int chval) -> bool {
        return isalnum(chval) != 0;
    }

    template <class T, class... Types>
    static inline constexpr auto custom_array(Types... args) {
        std::array<T, std::tuple_size<std::tuple<Types...>>::value> newarray = {
            std::forward<Types>(args)...};

        return newarray;
    }

    static auto CheckSQL(const std::string &sql) -> bool {
        auto key = custom_array<std::string_view>("%", "/", "union", "|", "&",
                                                  "^", "#", "/*", "*/");

        return std::all_of(key.begin(), key.end(),
                           [&sql](const std::string_view &str) {
                               return sql.find(str) == std::string::npos;
                           });
    }

    static auto CheckParameter(const std::string &Parameter) -> bool {
        auto key = custom_array<std::string_view>("and", "*", "=", " ", "%0a",
                                                  "%", "/", "union", "|", "&",
                                                  "^", "#", "/*", "*/");
        return std::all_of(key.begin(), key.end(),
                           [&Parameter](const std::string_view &str) {
                               return Parameter.find(str) == std::string::npos;
                           });
    }
};
}
