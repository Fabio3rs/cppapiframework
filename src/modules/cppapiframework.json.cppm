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

export module cppapiframework.json;

export import cppapiframework.deps.poco;
import cppapiframework.core;

export {
namespace NestedJson {
template <class T, class... Types>
auto getNestedValue(const Poco::JSON::Object::Ptr &startobject, Types &&...args)
    -> T {
    const std::array<std::string_view,
                     std::tuple_size<std::tuple<Types...>>::value>
        arglist{std::forward<std::string_view>(args)...};

    if (arglist.empty()) {
        return {};
    }

    Poco::JSON::Object::Ptr current = startobject;

    auto lastit = std::end(arglist) - 1;

    for (auto it = arglist.begin(), end = lastit; it != end; it++) {
        current = current->getObject(std::string(*it));
    }

    return current->getValue<T>(std::string(*lastit));
}

template <class C, typename = std::enable_if_t<std::is_arithmetic<C>::value>>
auto getNextNested(const Poco::Dynamic::Var &enclosing, C index)
    -> Poco::Dynamic::Var {
    using ArrPtr = Poco::JSON::Array::Ptr;
    return enclosing.extract<ArrPtr>()->get(static_cast<unsigned int>(index));
}

inline auto getNextNested(const Poco::Dynamic::Var &enclosing,
                          const std::string &name) -> Poco::Dynamic::Var {
    using ObjPtr = Poco::JSON::Object::Ptr;
    return enclosing.extract<ObjPtr>()->get(name);
}

template <class T, class... Types>
auto getArrObjNestedValue(const Poco::Dynamic::Var &enclosing, Types &&...args)
    -> T {
    const std::tuple<Types...> arglist{std::forward<Types>(args)...};

    if (std::tuple_size<std::tuple<Types...>>::value == 0) {
        return {};
    }

    Poco::Dynamic::Var last = enclosing;

    // NOLINTNEXTLINE(hicpp-no-array-decay)
    ((last = getNextNested(last, args)), ...);

    return last.convert<T>();
}

template <class... Types>
auto getArrObjNestedVar(const Poco::Dynamic::Var &enclosing, Types &&...args)
    -> Poco::Dynamic::Var {
    const std::tuple<Types...> arglist{std::forward<Types>(args)...};

    if (std::tuple_size<std::tuple<Types...>>::value == 0) {
        return {};
    }

    Poco::Dynamic::Var last = enclosing;

    // NOLINTNEXTLINE(hicpp-no-array-decay)
    ((last = getNextNested(last, args)), ...);

    return last;
}

template <class T, class... Types>
auto getArrObjNestedExtract(const Poco::Dynamic::Var &enclosing,
                            Types &&...args) -> T {
    const std::tuple<Types...> arglist{std::forward<Types>(args)...};

    if (std::tuple_size<std::tuple<Types...>>::value == 0) {
        return {};
    }

    Poco::Dynamic::Var last = enclosing;

    // NOLINTNEXTLINE(hicpp-no-array-decay)
    ((last = getNextNested(last, args)), ...);

    return last.extract<T>();
}

} // namespace NestedJson

/**
* @brief for testing purposes
*/



















namespace JSONStructParser {
template <class T, std::size_t = sizeof(
                       static_cast<void (Poco::Dynamic::VarHolder::*)(
                           T &) const>(&Poco::Dynamic::VarHolder::convert))>
auto has_var_holder_overload(T *) -> std::true_type;

auto has_var_holder_overload(...) -> std::false_type;

template <class T>
using has_complete_overl =
    decltype(has_var_holder_overload(std::declval<T *>()));

class StructParser;

struct StructFiller {
    using ptr_t = std::unique_ptr<StructFiller>;

    virtual void reset() = 0;
    /// Resets the handler state.

    virtual auto startObject(StructParser &parser) -> ptr_t = 0;
    /// The parser has read a {, meaning a new object will be read.

    virtual void endObject(StructParser &parser) = 0;
    /// The parser has read a }, meaning the object is read.

    virtual auto startArray(StructParser &parser) -> ptr_t = 0;
    /// The parser has read a [, meaning a new array will be read.

    virtual void endArray(StructParser &parser) = 0;
    /// The parser has read a ], meaning the array is read.

    virtual void key(StructParser &parser, const std::string &k) = 0;
    /// A key of an object is read.

    virtual void null(StructParser &parser) = 0;
    /// A null value is read.

    virtual void value(StructParser &parser, int v) = 0;
    /// An integer value is read.

    virtual void value(StructParser &parser, unsigned v) = 0;
    /// An unsigned value is read. This will only be triggered if the
    /// value cannot fit into a signed int.

    virtual void value(StructParser &parser, int64_t v) = 0;
    /// A 64-bit integer value is read.

    virtual void value(StructParser &parser, uint64_t v) = 0;

    virtual void value(StructParser &parser, const std::string &value) = 0;
    /// A string value is read.

    virtual void value(StructParser &parser, double d) = 0;
    /// A double value is read.

    virtual void value(StructParser &parser, bool b) = 0;
    /// A boolean value is read.

    virtual ~StructFiller();
};

class StructParser : public Poco::JSON::Handler {

  public:
    void reset() override {}
    /// Resets the handler state.

    void startObject() override {
        if (currentKey.empty()) {
            return;
        }

        auto res = current->startObject(*this);
        stack.push(std::move(current));
        current = std::move(res);
    }
    /// Handles a '{'; a new object is started.

    void endObject() override {
        if (!stack.empty()) {
            current = std::move(stack.top());
            stack.pop();
        }
    }
    /// Handles a '}'; the object is closed.

    void startArray() override {
        if (currentKey.empty()) {
            return;
        }

        auto res = current->startArray(*this);
        stack.push(std::move(current));
        current = std::move(res);
    }
    /// Handles a '['; a new array is started.

    void endArray() override {
        if (!stack.empty()) {
            current = std::move(stack.top());
            stack.pop();
        }
    }
    /// Handles a ']'; the array is closed.

    void key(const std::string &k) override { currentKey = k; }
    /// A key is read

    [[nodiscard]] auto asVar() const -> Poco::Dynamic::Var override {
        return {};
    }
    /// Returns the result of the parser (an object or an array).

    void value(int v) override {
        // std::cout  << "key " << currentKey << " : " << v << "\n";
        current->value(*this, v);
    }
    /// An integer value is read

    void value(unsigned v) override {
        // std::cout  << "key " << currentKey << " : " << v << "\n";
        current->value(*this, v);
    }
    /// An unsigned value is read. This will only be triggered if the
    /// value cannot fit into a signed int.

    void value(int64_t v) override {
        // std::cout  << "key " << currentKey << " : " << v << "\n";
        current->value(*this, v);
    }
    /// A 64-bit integer value is read

    void value(uint64_t v) override {
        // std::cout  << "key " << currentKey << " : " << v << "\n";
        current->value(*this, v);
    }

    void value(const std::string &s) override {
        // std::cout  << "key " << currentKey << " : " << s << "\n";
        current->value(*this, s);
    }
    /// A string value is read.

    void value(double d) override {
        // std::cout  << "key " << currentKey << " : " << d << "\n";
        current->value(*this, d);
    }
    /// A double value is read.

    void value(bool b) override {
        // std::cout  << "key " << currentKey << " : " << b << "\n";
        current->value(*this, b);
    }
    /// A boolean value is read.

    void null() override {
        // std::cout  << "key " << currentKey << " : null\n";
    }
    /// A null value is read.

    std::string currentKey;
    std::unique_ptr<StructFiller> current;
    std::stack<std::unique_ptr<StructFiller>> stack;

    StructParser() = default;
    StructParser(const StructParser &) = delete;
    StructParser(StructParser &&) = delete;
    auto operator=(const StructParser &) -> StructParser & = delete;
    auto operator=(StructParser &&) -> StructParser & = delete;
    explicit StructParser(std::unique_ptr<StructFiller> &&filler)
        : current(std::move(filler)) {}
    ~StructParser() override;
};

template <class T = void, size_t N>
inline constexpr void
ctexppairsort(std::array<std::pair<std::string_view, T>, N> &val) {
    for (size_t i = 0; i < val.size(); ++i) {
        for (size_t j = i + 1; j < val.size(); ++j) {
            if (val[i].first.compare(val[j].first) > 0) {
                auto first = std::move(val[j].first);
                auto second = std::move(val[j].second);
                val[j].first = std::move(val[i].first);
                val[j].second = std::move(val[i].second);
                val[i].first = std::move(first);
                val[i].second = std::move(second);
            }
        }
    }
}

template <class T = void, size_t N>
constexpr auto
compileTimeSort(std::array<std::pair<std::string_view, T>, N> val) {
    ctexppairsort(val);
    return val;
}

struct InitializeCallbacks {
    void (*set)(void *indata, Poco::Dynamic::VarHolder &val){};
    std::unique_ptr<StructFiller> (*makeArray)(void *indata){};
    std::unique_ptr<StructFiller> (*makeObject)(void *indata){};
};

using npair_t = std::pair<std::string_view, InitializeCallbacks>;
using namespace std::string_view_literals;

template <class T> struct startObjectFor {
    auto operator()(T & /*ref*/) -> StructFiller::ptr_t {
        throw std::runtime_error("Unknown type " +
                                 std::string(typeid(T).name()));
    }
};

template <class T> struct startArrayFor {
    auto operator()(T & /*ref*/) -> StructFiller::ptr_t {
        throw std::runtime_error("Unknown type " +
                                 std::string(typeid(T).name()));
    }
};

template <class T> struct Filter : public StructFiller {
    void reset() override {
        throw std::runtime_error("Unknown type " +
                                 std::string(typeid(T).name()));
    }
    /// Resets the handler state.

    auto startObject(StructParser & /*parser*/) -> ptr_t override {
        throw std::runtime_error("Unknown type " +
                                 std::string(typeid(T).name()));
    }
    /// The parser has read a {, meaning a new object will be read.

    void endObject(StructParser & /*parser*/) override {
        throw std::runtime_error("Unknown type " +
                                 std::string(typeid(T).name()));
    }
    /// The parser has read a }, meaning the object is read.

    auto startArray(StructParser & /*parser*/) -> ptr_t override {
        throw std::runtime_error("Unknown type " +
                                 std::string(typeid(T).name()));
    }
    /// The parser has read a [, meaning a new array will be read.

    void endArray(StructParser & /*parser*/) override {
        throw std::runtime_error("Unknown type " +
                                 std::string(typeid(T).name()));
    }
    /// The parser has read a ], meaning the array is read.

    void key(StructParser & /*parser*/, const std::string & /*k*/) override {
        throw std::runtime_error("Unknown type " +
                                 std::string(typeid(T).name()));
    }
    /// A key of an object is read.

    void null(StructParser & /*parser*/) override {
        throw std::runtime_error("Unknown type " +
                                 std::string(typeid(T).name()));
    }
    /// A null value is read.

    void value(StructParser & /*parser*/, int /*v*/) override {
        throw std::runtime_error("Unknown type " +
                                 std::string(typeid(T).name()));
    }
    /// An integer value is read.

    void value(StructParser & /*parser*/, unsigned /*v*/) override {
        throw std::runtime_error("Unknown type " +
                                 std::string(typeid(T).name()));
    }
    /// An unsigned value is read. This will only be triggered if the
    /// value cannot fit into a signed int.

    void value(StructParser & /*parser*/, int64_t /*v*/) override {
        throw std::runtime_error("Unknown type " +
                                 std::string(typeid(T).name()));
    }
    /// A 64-bit integer value is read.

    void value(StructParser & /*parser*/, uint64_t /*v*/) override {
        throw std::runtime_error("Unknown type " +
                                 std::string(typeid(T).name()));
    }

    void value(StructParser & /*parser*/,
               const std::string & /*value*/) override {
        throw std::runtime_error("Unknown type " +
                                 std::string(typeid(T).name()));
    }
    /// A string value is read.

    void value(StructParser & /*parser*/, double /*d*/) override {
        throw std::runtime_error("Unknown type " +
                                 std::string(typeid(T).name()));
    }
    /// A double value is read.

    void value(StructParser & /*parser*/, bool /*b*/) override {
        throw std::runtime_error("Unknown type " +
                                 std::string(typeid(T).name()));
    }

    Filter() = default;
    explicit Filter(T & /*data*/) {
        throw std::runtime_error("Unknown type " +
                                 std::string(typeid(T).name()));
    }
    ~Filter() override = default;
};

template <> struct Filter<std::string> : public StructFiller {
    void reset() override { ptrdata->clear(); }
    /// Resets the handler state.

    auto startObject(StructParser & /*parser*/) -> ptr_t override {
        throw std::runtime_error("inconvesible");
    }
    /// The parser has read a {, meaning a new object will be read.

    void endObject(StructParser & /*parser*/) override {
        throw std::runtime_error("inconvesible");
    }
    /// The parser has read a }, meaning the object is read.

    auto startArray(StructParser & /*parser*/) -> ptr_t override {
        throw std::runtime_error("inconvesible");
    }
    /// The parser has read a [, meaning a new array will be read.

    void endArray(StructParser & /*parser*/) override {
        throw std::runtime_error("inconvesible");
    }
    /// The parser has read a ], meaning the array is read.

    void key(StructParser & /*parser*/, const std::string & /*k*/) override {
        throw std::runtime_error("inconvesible");
    }
    /// A key of an object is read.

    void null(StructParser & /*parser*/) override {}
    /// A null value is read.

    void value(StructParser & /*parser*/, int v) override {
        *ptrdata = std::to_string(v);
    }
    /// An integer value is read.

    void value(StructParser & /*parser*/, unsigned v) override {
        *ptrdata = std::to_string(v);
    }
    /// An unsigned value is read. This will only be triggered if the
    /// value cannot fit into a signed int.

    void value(StructParser & /*parser*/, int64_t v) override {
        *ptrdata = std::to_string(v);
    }
    /// A 64-bit integer value is read.

    void value(StructParser & /*parser*/, uint64_t v) override {
        *ptrdata = std::to_string(v);
    }

    void value(StructParser & /*parser*/, const std::string &value) override {
        *ptrdata = value;
    }
    /// A string value is read.

    void value(StructParser & /*parser*/, double d) override {
        *ptrdata = std::to_string(d);
    }
    /// A double value is read.

    void value(StructParser & /*parser*/, bool b) override {
        *ptrdata = std::to_string(static_cast<int>(b));
    }

    std::string *ptrdata{};

    Filter() = default;
    explicit Filter(std::string &data) : ptrdata(&data) {}
    ~Filter() override;
};

template <class T> struct setField {
    void operator()(T &field, Poco::Dynamic::VarHolder &val) {
        if (val.type() == typeid(T)) {
            auto &pHolderImpl =
                static_cast<Poco::Dynamic::VarHolderImpl<T> &>(val);
            field = std::move(pHolderImpl.value());
        } else {
            val.convert(field);
        }
    }
};

template <class Tp> struct setField<std::vector<Tp>> {
    void operator()(std::vector<Tp> & /*field*/,
                    Poco::Dynamic::VarHolder & /*val*/) {
        throw std::runtime_error("Unavailable");
    }
};

template <class T> auto realMakeObjectFor(T &field) {
    startObjectFor<T> maker;
    return maker(field);
}

template <class ndata_t>
inline void emplace_data(std::vector<ndata_t> &vec,
                         Poco::Dynamic::VarHolder &val, std::true_type /**/) {
    if (val.type() == typeid(ndata_t)) {
        auto &pHolderImpl =
            static_cast<Poco::Dynamic::VarHolderImpl<ndata_t> &>(val);
        vec.emplace_back(std::move(pHolderImpl.value()));
    } else {
        vec.emplace_back();
        val.convert(vec.back());
    }
}

template <class ndata_t>
inline void emplace_data(std::vector<ndata_t> &vec,
                         Poco::Dynamic::VarHolder &val, std::false_type /**/) {
    vec.emplace_back();
    setField<ndata_t> data;
    data(vec.back(), val);
}

template <class vecdata_t>
struct Filter<std::vector<vecdata_t>> : public StructFiller {
    void reset() override { ptrdata->clear(); }
    /// Resets the handler state.

    template <class T> void set(const T &data) {
        Poco::Dynamic::VarHolderImpl<T> val(data);
        emplace_data(*ptrdata, val, has_complete_overl<vecdata_t>{});
    }

    auto startObject(StructParser & /*parser*/) -> ptr_t override {
        ptrdata->emplace_back();
        startObjectFor<vecdata_t> maker;
        return maker(ptrdata->back());
    }
    /// The parser has read a {, meaning a new object will be read.

    void endObject(StructParser & /*parser*/) override {
        throw std::runtime_error("inconvesible");
    }
    /// The parser has read a }, meaning the object is read.

    auto startArray(StructParser & /*parser*/) -> ptr_t override {
        ptrdata->emplace_back();
        startArrayFor<vecdata_t> maker;
        return maker(ptrdata->back());
    }
    /// The parser has read a [, meaning a new array will be read.

    void endArray(StructParser & /*parser*/) override {
        throw std::runtime_error("inconvesible");
    }
    /// The parser has read a ], meaning the array is read.

    void key(StructParser & /*parser*/, const std::string & /*k*/) override {
        throw std::runtime_error("inconvesible");
    }
    /// A key of an object is read.

    void null(StructParser & /*parser*/) override { ptrdata->emplace_back(); }
    /// A null value is read.

    void value(StructParser & /*parser*/, int v) override { set(v); }
    /// An integer value is read.

    void value(StructParser & /*parser*/, unsigned v) override { set(v); }
    /// An unsigned value is read. This will only be triggered if the
    /// value cannot fit into a signed int.

    void value(StructParser & /*parser*/, int64_t v) override { set(v); }
    /// A 64-bit integer value is read.

    void value(StructParser & /*parser*/, uint64_t v) override { set(v); }

    void value(StructParser & /*parser*/, const std::string &value) override {
        set(value);
    }
    /// A string value is read.

    void value(StructParser & /*parser*/, double d) override { set(d); }
    /// A double value is read.

    void value(StructParser & /*parser*/, bool b) override { set(b); }

    std::vector<vecdata_t> *ptrdata{};

    Filter() = default;
    explicit Filter(std::vector<vecdata_t> &data) : ptrdata(&data) {}
    ~Filter() override = default;
};

template <class ndata_t>
inline auto move_data(Poco::Dynamic::VarHolder &val, std::true_type /**/)
    -> ndata_t {
    if (val.type() == typeid(ndata_t)) {
        auto &pHolderImpl =
            static_cast<Poco::Dynamic::VarHolderImpl<ndata_t> &>(val);
        return std::move(pHolderImpl.value());
    }

    ndata_t result;
    val.convert(result);
    return result;
}

template <class ndata_t>
inline auto move_data(Poco::Dynamic::VarHolder &val, std::false_type /**/)
    -> ndata_t {
    setField<ndata_t> data;
    ndata_t result;
    data(result, val);

    return result;
}

template <class Key, class Tp>
struct Filter<std::unordered_map<Key, Tp>> : public StructFiller {
    void reset() override { ptrdata->clear(); }
    /// Resets the handler state.

    template <class T> void set(StructParser &parser, const T &data) {
        Poco::Dynamic::VarHolderImpl<T> val(data);
        ptrdata->emplace(std::make_pair(
            parser.currentKey, move_data<Tp>(val, has_complete_overl<Tp>{})));
    }

    auto startObject(StructParser &parser) -> ptr_t override {
        auto data = ptrdata->emplace(std::pair<Key, Tp>{parser.currentKey, {}});
        startObjectFor<Tp> maker;
        return maker(data.first->second);
    }
    /// The parser has read a {, meaning a new object will be read.

    void endObject(StructParser & /*parser*/) override {
        throw std::runtime_error("inconvesible");
    }
    /// The parser has read a }, meaning the object is read.

    auto startArray(StructParser &parser) -> ptr_t override {
        auto data = ptrdata->emplace(std::pair<Key, Tp>{parser.currentKey, {}});
        startArrayFor<Tp> maker;
        return maker(data.first->second);
    }
    /// The parser has read a [, meaning a new array will be read.

    void endArray(StructParser & /*parser*/) override {
        throw std::runtime_error("inconvesible");
    }
    /// The parser has read a ], meaning the array is read.

    void key(StructParser & /*parser*/, const std::string & /*k*/) override {
        throw std::runtime_error("inconvesible");
    }
    /// A key of an object is read.

    void null(StructParser &parser) override {
        ptrdata->emplace(std::pair<Key, Tp>(parser.currentKey, {}));
    }
    /// A null value is read.

    void value(StructParser &parser, int v) override { set(parser, v); }
    /// An integer value is read.

    void value(StructParser &parser, unsigned v) override { set(parser, v); }
    /// An unsigned value is read. This will only be triggered if the
    /// value cannot fit into a signed int.

    void value(StructParser &parser, int64_t v) override { set(parser, v); }
    /// A 64-bit integer value is read.

    void value(StructParser &parser, uint64_t v) override { set(parser, v); }

    void value(StructParser &parser, const std::string &value) override {
        set(parser, value);
    }
    /// A string value is read.

    void value(StructParser &parser, double d) override { set(parser, d); }
    /// A double value is read.

    void value(StructParser &parser, bool b) override { set(parser, b); }

    std::unordered_map<Key, Tp> *ptrdata{};

    Filter() = default;
    explicit Filter(std::unordered_map<Key, Tp> &data) : ptrdata(&data) {}
    ~Filter() override = default;
};

template <class Key, class Tp> struct setField<std::unordered_map<Key, Tp>> {
    void operator()(std::unordered_map<Key, Tp> & /*field*/,
                    Poco::Dynamic::VarHolder & /*val*/) {
        throw std::runtime_error("Unavailable");
    }
};

template <class Key, class Tp>
struct startObjectFor<std::unordered_map<Key, Tp>> {
    auto operator()(std::unordered_map<Key, Tp> &ref) -> StructFiller::ptr_t {
        return std::make_unique<Filter<std::unordered_map<Key, Tp>>>(ref);
    }
};

template <class vec_t> struct startArrayFor<std::vector<vec_t>> {
    auto operator()(std::vector<vec_t> &ref) -> StructFiller::ptr_t {
        return std::make_unique<Filter<std::vector<vec_t>>>(ref);
    }
};

template <class T> struct FieldList {};

template <class T> struct TemplateStructFiller : public StructFiller {
    using struct_type = T;
    static inline auto find(const std::string &k)
        -> const InitializeCallbacks * {
        return FieldList<struct_type>::find(k);
    }

    template <class Holder_t>
    void setHolder(StructParser & /*parser*/, const std::string &k,
                   Poco::Dynamic::VarHolderImpl<Holder_t> &&val) {
        const auto *res = find(k);

        if (!res) {
            throw std::runtime_error("invalid key " + k);
        }

        if (!res->set) {
            throw std::runtime_error("invalid key " + k);
        }

        res->set(ptrdata, val);
    }

    void reset() override {}
    /// Resets the handler state.

    auto startObject(StructParser &parser) -> ptr_t override {
        const auto *res = find(parser.currentKey);

        if (res == nullptr) {
            throw std::runtime_error("invalid key " + parser.currentKey);
        }

        if (res->makeObject == nullptr) {
            throw std::runtime_error("invalid key for object");
        }

        return res->makeObject(ptrdata);
    }
    /// The parser has read a {, meaning a new object will be read.

    void endObject(StructParser & /*parser*/) override {}
    /// The parser has read a }, meaning the object is read.

    auto startArray(StructParser &parser) -> ptr_t override {
        const auto *res = find(parser.currentKey);

        if (res == nullptr) {
            throw std::runtime_error("invalid key " + parser.currentKey);
        }

        if (res->makeArray == nullptr) {
            throw std::runtime_error("invalid key for array");
        }

        return res->makeArray(ptrdata);
    }
    /// The parser has read a [, meaning a new array will be read.

    void endArray(StructParser & /*parser*/) override {}
    /// The parser has read a ], meaning the array is read.

    void key(StructParser & /*parser*/, const std::string & /*k*/) override {}
    /// A key of an object is read.

    void null(StructParser & /*parser*/) override {}
    /// A null value is read.

    void value(StructParser &parser, int v) override {
        setHolder<decltype(v)>(parser, parser.currentKey, v);
    }
    /// An integer value is read.

    void value(StructParser &parser, unsigned v) override {
        setHolder<decltype(v)>(parser, parser.currentKey, v);
    }
    /// An unsigned value is read. This will only be triggered if the
    /// value cannot fit into a signed int.

    void value(StructParser &parser, int64_t v) override {
        setHolder<decltype(v)>(parser, parser.currentKey, v);
    }
    /// A 64-bit integer value is read.

    void value(StructParser &parser, uint64_t v) override {
        setHolder<decltype(v)>(parser, parser.currentKey, v);
    }

    void value(StructParser &parser, const std::string &value) override {
        setHolder<std::string>(parser, parser.currentKey, value);
    }
    /// A string value is read.

    void value(StructParser &parser, double d) override {
        setHolder<decltype(d)>(parser, parser.currentKey, d);
    }
    /// A double value is read.

    void value(StructParser &parser, bool b) override {
        setHolder<decltype(b)>(parser, parser.currentKey, b);
    }

    struct_type *ptrdata{};

    TemplateStructFiller() = default;
    explicit TemplateStructFiller(struct_type &data) : ptrdata(&data) {}
    ~TemplateStructFiller() override = default;
};

} // namespace JSONStructParser

/**
 * @file PocoJsonStringify.hpp
 * @brief Objetivo desse arquivo é prover funções de stringify de JSON da Poco
 * Library usando pouca ou nenhuma alocação em heap. Funções desse arquivo NÃO
 possuem funcionamento idêntico às originais da Poco Library.
 * This file objective is to provide stringify functions with low or maybe none
 heap allocations, this functions don't have the exactly behavior of the Poco
 Library original functions, some things are missing. In case of problem use the
 original functions.
 * @date 2022-01-30
 *
    Boost Software License - Version 1.0 - August 17th, 2003

    Permission is hereby granted, free of charge, to any person or organization
    obtaining a copy of the software and accompanying documentation covered by
    this license (the "Software") to use, reproduce, display, distribute,
    execute, and transmit the Software, and to prepare derivative works of the
    Software, and to permit third-parties to whom the Software is furnished to
    do so, all subject to the following:

    The copyright notices in the Software and this entire statement, including
    the above license grant, this restriction and the following disclaimer,
    must be included in all copies of the Software, in whole or in part, and
    all derivative works of the Software, unless such copies or derivative
    works are solely in the form of machine-executable object code generated by
    a source language processor.

    THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
    IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
    FITNESS FOR A PARTICULAR PURPOSE, TITLE AND NON-INFRINGEMENT. IN NO EVENT
    SHALL THE COPYRIGHT HOLDERS OR ANYONE DISTRIBUTING THE SOFTWARE BE LIABLE
    FOR ANY DAMAGES OR OTHER LIABILITY, WHETHER IN CONTRACT, TORT OR OTHERWISE,
    ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
    DEALINGS IN THE SOFTWARE.

    ---------------------------------------------------------------------------
    Note:
    Individual files contain the following tag instead of the full license text.

        SPDX-License-Identifier:	BSL-1.0

    This enables machine processing of license information based on the SPDX
    License Identifiers that are here available: http://spdx.org/licenses/
 *
 */


class PocoJsonStringify {

  public:
    std::string str;
    int indent = 0, step = -1;
    bool strictJSON = true;
    bool escapeAllUnicode = false;

    template <class T> static auto JsonToString(const T &json) -> std::string {
        PocoJsonStringify stringifier;
        stringifier.stringify(json);
        return stringifier.str;
    }

    /**
     * @brief função de stringify Poco::JSON::Object
     * https://github.com/pocoproject/poco/blob/master/JSON/include/Poco/JSON/Object.h
     *
     //
    // Object.h
    //
    // Library: JSON
    // Package: JSON
    // Module:  Object
    //
    // Definition of the Object class.
    //
    // Copyright (c) 2012, Applied Informatics Software Engineering GmbH.
    // and Contributors.
    //
    // SPDX-License-Identifier:	BSL-1.0
    //
     */
    void stringify(const Poco::JSON::Object &obj) {
        append('{');
        bool first = true;
        for (const auto &item : obj) {
            if (!first) {
                append(',');
            }
            first = false;
            formatString(item.first);
            append(":");
            stringify(item.second);
        }
        append('}');
    }

    void stringify(const Poco::JSON::Object::Ptr &arr) {
        if (arr.isNull()) {
            append("null");
            return;
        }

        stringify(*arr);
    }

    /**
     * @brief função de stringify baseada em Poco::JSON::Array
     * https://github.com/pocoproject/poco/blob/master/JSON/include/Poco/JSON/Array.h
     *
     //
    // Array.h
    //
    // Library: JSON
    // Package: JSON
    // Module:  Array
    //
    // Definition of the Array class.
    //
    // Copyright (c) 2012, Applied Informatics Software Engineering GmbH.
    // and Contributors.
    //
    // SPDX-License-Identifier:	BSL-1.0
    //
     */
    void stringify(const Poco::JSON::Array &arr) {
        append('[');
        bool first = true;
        for (const auto &item : arr) {
            if (!first) {
                append(',');
            }
            first = false;
            stringify(item);
        }
        append(']');
    }

    void stringify(const Poco::JSON::Array::Ptr &arr) {
        if (arr.isNull()) {
            append("null");
            return;
        }

        stringify(*arr);
    }

    /**
     * @brief função de stringify baseada em Poco::Dynamic::Var
     * https://github.com/pocoproject/poco/blob/master/JSON/src/Stringifier.cpp
     *
     //
    // Stringifier.cpp
    //
    // Library: JSON
    // Package: JSON
    // Module:  Stringifier
    //
    // Copyright (c) 2012, Applied Informatics Software Engineering GmbH.
    // and Contributors.
    //
    // SPDX-License-Identifier:	BSL-1.0
    //
     */
    void stringify(const Poco::Dynamic::Var &any) {
        using Object = Poco::JSON::Object;
        using Array = Poco::JSON::Array;

        const auto &type = any.type();
        if (type == typeid(Object)) {
            stringify(any.extract<Object>());
        } else if (type == typeid(Array)) {
            stringify(any.extract<Array>());
        } else if (type == typeid(Object::Ptr)) {
            stringify(any.extract<Object::Ptr>());
        } else if (type == typeid(Array::Ptr)) {
            stringify(any.extract<Array::Ptr>());
        } else if (any.isEmpty()) {
            append("null");
        } else if (any.isNumeric() || any.isBoolean()) {
            auto value = any.convert<std::string>();
            if (type == typeid(char)) {
                formatString(value);
            } else {
                append(value);
            }
        } else if (any.isString()) {
            formatString(any.extract<std::string>());
        } else if (any.isString() || any.isDateTime() || any.isDate() ||
                   any.isTime()) {
            formatString(any.convert<std::string>());
        } else {
            formatString(any.convert<std::string>());
        }
    }

    /**
     * @brief Format string para JSON, fonte base: Poco Library
     *
     //
    // String.h
    //
    // Library: Foundation
    // Package: Core
    // Module:  String
    //
    // Copyright (c) 2004-2006, Applied Informatics Software Engineering GmbH.
    // and Contributors.
    //
    // SPDX-License-Identifier:	BSL-1.0
    //
     */
    void formatString(const std::string &value) noexcept {
        append("\"");

        if (escapeAllUnicode) {
            escapeJSONUTF8(value.begin(), value.end());
        } else {
            for (std::string::const_iterator it = value.begin(),
                                             end = value.end();
                 it != end; ++it) {
                if ((*it >= 0 && *it <= 31) || (*it == '"') || (*it == '\\')) {
                    escapeJSONUTF8(it, it + 1);
                } else {
                    append(*it);
                }
            }
        }

        append("\"");
    }

    /**
     * @brief Escape string UTF8 JSON. Fonte: Poco Library
     * https://github.com/pocoproject/poco/blob/fac2437fabf24ff56df7ded9f468d3d855058221/Foundation/src/UTF8String.cpp#L181
     *
     //
    // UTF8String.cpp
    //
    // Library: Foundation
    // Package: Text
    // Module:  UTF8String
    //
    // Copyright (c) 2007, Applied Informatics Software Engineering GmbH.
    // and Contributors.
    //
    // SPDX-License-Identifier:	BSL-1.0
    //
     */
    // NOLINTNEXTLINE
    void escapeJSONUTF8(const std::string::const_iterator &begin,
                        const std::string::const_iterator &end) noexcept {
        constexpr std::array<std::uint32_t, 6> offsetsFromUTF8{
            0x00000000UL, 0x00003080UL, 0x000E2080UL,
            0x03C82080UL, 0xFA082080UL, 0x82082080UL};

        std::string::const_iterator itstr = begin;

        while (itstr != end) {
            std::uint32_t curCh = 0;
            unsigned int sizeutf = 0;

            do {
                curCh <<= 6U;
                curCh += static_cast<unsigned char>(*itstr++);
                sizeutf++;
            } while (itstr != end &&
                     (static_cast<unsigned char>(*itstr) & 0xC0U) == 0x80U &&
                     sizeutf < 6);
            curCh -= offsetsFromUTF8[sizeutf - 1];

            if (curCh == '\n') {
                append("\\n");
            } else if (curCh == '\t') {
                append("\\t");
            } else if (curCh == '\r') {
                append("\\r");
            } else if (curCh == '\b') {
                append("\\b");
            } else if (curCh == '\f') {
                append("\\f");
            } else if (curCh == '\v') {
                append((strictJSON ? "\\u000B" : "\\v"));
            } else if (curCh == '\a') {
                append((strictJSON ? "\\u0007" : "\\a"));
            } else if (curCh == '\\') {
                append("\\\\");
            } else if (curCh == '\"') {
                append("\\\"");
            } else if (curCh == '/') {
                append("\\/");
            } else if (curCh == '\0') {
                append("\\u0000");
            } else if (curCh < 32 || curCh == 0x7f) {
                append("\\u");
                std::string tmp;
                Poco::NumberFormatter::appendHex(
                    tmp, static_cast<unsigned char>(curCh), 4);
                append(tmp);
            } else if (curCh > 0xFFFF) {
                curCh -= 0x10000;
                append("\\u");
                std::string tmp;
                Poco::NumberFormatter::appendHex(
                    tmp,
                    static_cast<unsigned char>((curCh >> 10U) & 0x03ffU) +
                        0xd800U,
                    4);
                append(tmp);
                append("\\u");
                tmp.clear();
                Poco::NumberFormatter::appendHex(
                    tmp, static_cast<unsigned char>(curCh & 0x03ffU) + 0xdc00,
                    4);
                append(tmp);
            } else if (curCh >= 0x80 && curCh <= 0xFFFF) {
                append("\\u");
                std::string tmp;
                Poco::NumberFormatter::appendHex(
                    tmp, static_cast<unsigned char>(curCh), 4);
                append(tmp);
            } else {
                append(static_cast<char>(curCh));
            }
        }
    }

    void append(unsigned char inval) noexcept {
        str += static_cast<char>(inval);
    }

    void append(char inval) noexcept { str += inval; }

    void append(std::string_view inval) noexcept { str += inval; }

    template <class input_t>
    void append(std::ostream &out, const input_t &inval) noexcept {
        out << inval;
    }
};

/**
 * @file PocoJsonStringify.hpp
 * @brief Objetivo desse arquivo é prover funções de stringify de JSON da Poco
 * Library usando pouca ou nenhuma alocação em heap. Funções desse arquivo NÃO
 possuem funcionamento idêntico às originais da Poco Library.
 * This file objective is to provide stringify functions with low or maybe none
 heap allocations, this functions don't have the exactly behavior of the Poco
 Library original functions, some things are missing. In case of problem use the
 original functions.
 * @date 2022-01-30
 *
    Boost Software License - Version 1.0 - August 17th, 2003

    Permission is hereby granted, free of charge, to any person or organization
    obtaining a copy of the software and accompanying documentation covered by
    this license (the "Software") to use, reproduce, display, distribute,
    execute, and transmit the Software, and to prepare derivative works of the
    Software, and to permit third-parties to whom the Software is furnished to
    do so, all subject to the following:

    The copyright notices in the Software and this entire statement, including
    the above license grant, this restriction and the following disclaimer,
    must be included in all copies of the Software, in whole or in part, and
    all derivative works of the Software, unless such copies or derivative
    works are solely in the form of machine-executable object code generated by
    a source language processor.

    THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
    IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
    FITNESS FOR A PARTICULAR PURPOSE, TITLE AND NON-INFRINGEMENT. IN NO EVENT
    SHALL THE COPYRIGHT HOLDERS OR ANYONE DISTRIBUTING THE SOFTWARE BE LIABLE
    FOR ANY DAMAGES OR OTHER LIABILITY, WHETHER IN CONTRACT, TORT OR OTHERWISE,
    ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
    DEALINGS IN THE SOFTWARE.

    ---------------------------------------------------------------------------
    Note:
    Individual files contain the following tag instead of the full license text.

        SPDX-License-Identifier:	BSL-1.0

    This enables machine processing of license information based on the SPDX
    License Identifiers that are here available: http://spdx.org/licenses/
 *
 */

class PocoJsonStringifyBorrowed {

  public:
    std::string *str{};
    int indent = 0, step = -1;
    bool strictJSON = true;
    bool escapeAllUnicode = false;

    template <class T> static auto JsonToString(const T &json) -> std::string {
        PocoJsonStringifyBorrowed stringifier;
        stringifier.stringify(json);
        return *stringifier.str;
    }

    PocoJsonStringifyBorrowed() = default;

    explicit PocoJsonStringifyBorrowed(std::string &borrowed)
        : str(&borrowed) {}

    /**
     * @brief função de stringify Poco::JSON::Object
     * https://github.com/pocoproject/poco/blob/master/JSON/include/Poco/JSON/Object.h
     *
     //
    // Object.h
    //
    // Library: JSON
    // Package: JSON
    // Module:  Object
    //
    // Definition of the Object class.
    //
    // Copyright (c) 2012, Applied Informatics Software Engineering GmbH.
    // and Contributors.
    //
    // SPDX-License-Identifier:	BSL-1.0
    //
     */
    void stringify(const Poco::JSON::Object &obj) const {
        append('{');
        bool first = true;
        for (const auto &item : obj) {
            if (!first) {
                append(',');
            }
            first = false;
            formatString(item.first);
            append(":");
            stringify(item.second);
        }
        append('}');
    }

    void stringify(const Poco::JSON::Object::Ptr &arr) const {
        if (arr.isNull()) {
            append("null");
            return;
        }

        stringify(*arr);
    }

    /**
     * @brief função de stringify baseada em Poco::JSON::Array
     * https://github.com/pocoproject/poco/blob/master/JSON/include/Poco/JSON/Array.h
     *
     //
    // Array.h
    //
    // Library: JSON
    // Package: JSON
    // Module:  Array
    //
    // Definition of the Array class.
    //
    // Copyright (c) 2012, Applied Informatics Software Engineering GmbH.
    // and Contributors.
    //
    // SPDX-License-Identifier:	BSL-1.0
    //
     */
    void stringify(const Poco::JSON::Array &arr) const {
        append('[');
        bool first = true;
        for (const auto &item : arr) {
            if (!first) {
                append(',');
            }
            first = false;
            stringify(item);
        }
        append(']');
    }

    void stringify(const Poco::JSON::Array::Ptr &arr) const {
        if (arr.isNull()) {
            append("null");
            return;
        }

        stringify(*arr);
    }

    /**
     * @brief função de stringify baseada em Poco::Dynamic::Var
     * https://github.com/pocoproject/poco/blob/master/JSON/src/Stringifier.cpp
     *
     //
    // Stringifier.cpp
    //
    // Library: JSON
    // Package: JSON
    // Module:  Stringifier
    //
    // Copyright (c) 2012, Applied Informatics Software Engineering GmbH.
    // and Contributors.
    //
    // SPDX-License-Identifier:	BSL-1.0
    //
     */
    void stringify(const Poco::Dynamic::Var &any) const {
        using Object = Poco::JSON::Object;
        using Array = Poco::JSON::Array;

        const auto &type = any.type();
        if (type == typeid(Object)) {
            stringify(any.extract<Object>());
        } else if (type == typeid(Array)) {
            stringify(any.extract<Array>());
        } else if (type == typeid(Object::Ptr)) {
            stringify(any.extract<Object::Ptr>());
        } else if (type == typeid(Array::Ptr)) {
            stringify(any.extract<Array::Ptr>());
        } else if (any.isEmpty()) {
            append("null");
        } else if (any.isNumeric() || any.isBoolean()) {
            auto value = any.convert<std::string>();
            if (type == typeid(char)) {
                formatString(value);
            } else {
                append(value);
            }
        } else if (any.isString()) {
            formatString(any.extract<std::string>());
        } else if (any.isString() || any.isDateTime() || any.isDate() ||
                   any.isTime()) {
            formatString(any.convert<std::string>());
        } else {
            formatString(any.convert<std::string>());
        }
    }

    /**
     * @brief Format string para JSON, fonte base: Poco Library
     *
     //
    // String.h
    //
    // Library: Foundation
    // Package: Core
    // Module:  String
    //
    // Copyright (c) 2004-2006, Applied Informatics Software Engineering GmbH.
    // and Contributors.
    //
    // SPDX-License-Identifier:	BSL-1.0
    //
     */
    void formatString(const std::string &value) const noexcept {
        append("\"");

        if (escapeAllUnicode) {
            escapeJSONUTF8(value.begin(), value.end());
        } else {
            for (std::string::const_iterator it = value.begin(),
                                             end = value.end();
                 it != end; ++it) {
                if ((*it >= 0 && *it <= 31) || (*it == '"') || (*it == '\\')) {
                    escapeJSONUTF8(it, it + 1);
                } else {
                    append(*it);
                }
            }
        }

        append("\"");
    }

    /**
     * @brief Escape string UTF8 JSON. Fonte: Poco Library
     * https://github.com/pocoproject/poco/blob/fac2437fabf24ff56df7ded9f468d3d855058221/Foundation/src/UTF8String.cpp#L181
     *
     //
    // UTF8String.cpp
    //
    // Library: Foundation
    // Package: Text
    // Module:  UTF8String
    //
    // Copyright (c) 2007, Applied Informatics Software Engineering GmbH.
    // and Contributors.
    //
    // SPDX-License-Identifier:	BSL-1.0
    //
     */
    // NOLINTNEXTLINE
    void escapeJSONUTF8(const std::string::const_iterator &begin,
                        const std::string::const_iterator &end) const noexcept {
        constexpr std::array<uint32_t, 6> offsetsFromUTF8{
            0x00000000UL, 0x00003080UL, 0x000E2080UL,
            0x03C82080UL, 0xFA082080UL, 0x82082080UL};

        std::string::const_iterator itstr = begin;

        while (itstr != end) {
            uint32_t curCh = 0;
            unsigned int sizeutf = 0;

            do {
                curCh <<= 6U;
                curCh += static_cast<unsigned char>(*itstr++);
                sizeutf++;
            } while (itstr != end &&
                     (static_cast<unsigned char>(*itstr) & 0xC0U) == 0x80U &&
                     sizeutf < 6);
            curCh -= offsetsFromUTF8[sizeutf - 1];

            if (curCh == '\n') {
                append("\\n");
            } else if (curCh == '\t') {
                append("\\t");
            } else if (curCh == '\r') {
                append("\\r");
            } else if (curCh == '\b') {
                append("\\b");
            } else if (curCh == '\f') {
                append("\\f");
            } else if (curCh == '\v') {
                append((strictJSON ? "\\u000B" : "\\v"));
            } else if (curCh == '\a') {
                append((strictJSON ? "\\u0007" : "\\a"));
            } else if (curCh == '\\') {
                append("\\\\");
            } else if (curCh == '\"') {
                append("\\\"");
            } else if (curCh == '/') {
                append("\\/");
            } else if (curCh == '\0') {
                append("\\u0000");
            } else if (curCh < 32 || curCh == 0x7f) {
                append("\\u");
                std::string tmp;
                Poco::NumberFormatter::appendHex(
                    tmp, static_cast<unsigned char>(curCh), 4);
                append(tmp);
            } else if (curCh > 0xFFFF) {
                curCh -= 0x10000;
                append("\\u");
                std::string tmp;
                Poco::NumberFormatter::appendHex(
                    tmp,
                    static_cast<unsigned char>((curCh >> 10U) & 0x03ffU) +
                        0xd800U,
                    4);
                append(tmp);
                append("\\u");
                tmp.clear();
                Poco::NumberFormatter::appendHex(
                    tmp, static_cast<unsigned char>(curCh & 0x03ffU) + 0xdc00,
                    4);
                append(tmp);
            } else if (curCh >= 0x80 && curCh <= 0xFFFF) {
                append("\\u");
                std::string tmp;
                Poco::NumberFormatter::appendHex(
                    tmp, static_cast<unsigned char>(curCh), 4);
                append(tmp);
            } else {
                append(static_cast<char>(curCh));
            }
        }
    }

    void append(unsigned char inval) const noexcept {
        (*str) += static_cast<char>(inval);
    }

    void append(char inval) const noexcept { (*str) += inval; }

    void append(std::string_view inval) const noexcept { (*str) += inval; }

    template <class input_t>
    void append(std::ostream &out, const input_t &inval) noexcept {
        out << inval;
    }
};
}
