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

export module cppapiframework.core;


export {
/**
 *@file CConfig.hpp
 * @author Fabio Rossini Sluzala ()
 * @brief Configuration with environment variables
 * @version 0.1
 *
 *
 */


class CConfig {
    std::unordered_map<std::string, std::string> data;

  public:
    /**
     *@brief Configuration singleton instance
     *
     * @return CConfig&
     */
    static auto config() -> CConfig &;

    /**
     *@brief Searches a variable in the config and if it is not exists return a
     *empty string
     *
     * @param key The variable name
     * @return std::string
     */
    auto operator[](const std::string &key) const noexcept -> std::string;

    /**
     *@brief Searches a variable in the config and if it is not exists return a
     *custom default value
     *
     * @param key The variable name
     * @param default_ret The default return
     * @return std::string
     */
    auto at(const std::string &key,
            std::string &&default_ret = "") const noexcept -> std::string;

    void set(const std::string &key, const std::string &value) {
        data[key] = value;
    }

    /**
     *@brief Reads and parses envp variable
     *
     * @param envp environment variables received in the third parameter of the
     *main function
     */
    void load_from_envp(const char *const *envp);

    auto operator=(const CConfig &) -> CConfig& = delete;
    CConfig(const CConfig &) = delete;

    auto operator=(CConfig &&) -> CConfig& = default;
    CConfig(CConfig &&) = default;

    ~CConfig() = default;

  private:
    CConfig() noexcept = default;
};

using cstringref = const std::string &;
using stringref = std::string &;

/**
 * @file BorrowPool.hpp
 * @author Fabio R. Sluzala ()
 * @brief Pool para manter objetos alocados e emprestar os recursos para threads
 * que o necessitem https://github.com/Fabio3rs/BorrowPool
 * @version 0.1
 * @date 2021-12-10
 *
 * @copyright Copyright (c) 2021
 *
 */








#ifndef CPU_COMMON_CACHELINE_SIZE
#define CPU_COMMON_CACHELINE_SIZE 64
#endif

template <class T> class BorrowPool;

template <class T> struct cachelinevar {
    T a;
} __attribute__((aligned(CPU_COMMON_CACHELINE_SIZE)));

template <class T> class BorrowedObject {
    friend BorrowPool<T>;
    BorrowPool<T> *originpool{nullptr};
    cachelinevar<T> *bobject{nullptr};
    size_t pos{0};

    BorrowedObject() = default;

  public:
    auto operator->() -> T * { return &bobject->a; }
    auto operator->() const -> const T * { return &bobject->a; }

    auto operator*() -> T & { return bobject->a; }
    auto operator*() const -> const T & { return *bobject->a; }

    [[nodiscard]] auto get() -> T * { return &bobject->a; }
    [[nodiscard]] auto get() const -> const T * { return &bobject->a; }

    [[nodiscard]] auto getId() const -> size_t { return pos; }

    explicit operator bool() const { return bobject != nullptr; }

    auto operator=(const BorrowedObject &) -> BorrowedObject & = delete;

    auto operator=(BorrowedObject &&n) noexcept -> BorrowedObject & {
        if (std::addressof(n) == this) {
            return *this;
        }

        originpool = n.originpool;
        bobject = n.bobject;
        pos = n.pos;

        n.originpool = nullptr;
        n.bobject = nullptr;

        return *this;
    }

    BorrowedObject(const BorrowedObject &) = delete;

    BorrowedObject(BorrowedObject &&n) noexcept { *this = std::move(n); }

    ~BorrowedObject() {
        if (originpool && bobject) {
            originpool->disownBorrowed(*this);
        }
    }
};

template <class poolobject_t> class BorrowPool {
    friend BorrowedObject<poolobject_t>;
    
    std::atomic<size_t> firstFreeElement{};
    std::atomic<size_t> borrowedElements{};

    std::deque<std::atomic<bool>> bits;

    std::deque<cachelinevar<poolobject_t>> tmp;

    std::mutex waitmtx;
    std::condition_variable waitcmd;

    void disownBorrowed(BorrowedObject<poolobject_t> &borrowed) {
        bits[borrowed.pos] = false;
        firstFreeElement = borrowed.pos;

        --borrowedElements;

        waitcmd.notify_one();
    }

    [[nodiscard]] auto findFreeElement() const -> size_t {
        size_t result = INVALIDPOS;
        for (size_t i = 0, size = bits.size(); i < size; ++i) {
            if (!bits[i]) {
                return i;
            }
        }

        return result;
    }

    auto getValidPos() -> size_t {
        size_t result = INVALIDPOS;

        result = firstFreeElement.exchange(INVALIDPOS);

        if (result != INVALIDPOS) {
            bool val = false;
            if (!bits[result].compare_exchange_strong(val, true)) {
                result = INVALIDPOS;
            } else {
                ++borrowedElements;
                return result;
            }
        }

        if (borrowedElements == bits.size()) {
            return INVALIDPOS;
        }

        result = INVALIDPOS;

        for (size_t i = 0, size = bits.size(); i < size; ++i) {
            bool val = false;
            if (bits[i].compare_exchange_strong(val, true)) {
                result = i;
                break;
            }
        }

        if (result != INVALIDPOS) {
            ++borrowedElements;
        }

        return result;
    }

  public:
    constexpr static std::size_t INVALIDPOS{~std::size_t(0UL)};

    auto borrow(std::chrono::seconds timeout = std::chrono::hours(2))
        -> BorrowedObject<poolobject_t> {
        std::size_t pos = getValidPos();

        while (pos == INVALIDPOS) {
            std::unique_lock<std::mutex> lck(waitmtx);

            if (waitcmd.wait_for(lck, timeout) == std::cv_status::no_timeout) {

                pos = getValidPos();

                if (pos == INVALIDPOS) {
                    continue;
                }
            } else {
                BorrowedObject<poolobject_t> nobject;

                nobject.pos = INVALIDPOS;
                nobject.originpool = nullptr;
                nobject.bobject = nullptr;

                return nobject;
            }
        }

        BorrowedObject<poolobject_t> nobject;

        nobject.pos = pos;
        nobject.originpool = this;
        nobject.bobject = &tmp[pos];

        return nobject;
    }

    explicit BorrowPool(size_t ELEMENTS) {
        firstFreeElement = 0;
        borrowedElements = 0;
        tmp.resize(ELEMENTS);
        for (size_t i = 0; i < ELEMENTS; i++) {
            bits.emplace_back(false);
        }
    }
};

class ChronoUtils {
  public:
    static auto
    GetDateAndTime(std::chrono::high_resolution_clock::time_point now =
                       std::chrono::high_resolution_clock::now())
        -> std::string {
        std::time_t tt = std::chrono::high_resolution_clock::to_time_t(now);

        auto mksec = std::chrono::duration_cast<std::chrono::microseconds>(
                         now.time_since_epoch())
                         .count();
        mksec %= 1000000;

        std::string str;

        {
            std::array<char, 32> buf{};

            std::tm tmLocal{};

            size_t strft_res_sz =
                strftime(buf.data(), buf.size(), "%Y/%m/%d %H:%M:%S.",
                         localtime_r(&tt, &tmLocal));

            str.reserve(28);
            str.append(buf.data(), strft_res_sz);
        }

        {
            std::string mksecstr = std::to_string(mksec);
            size_t mksecsz = mksecstr.size();

            if (mksecsz < 6) {
                str.append(6 - mksecsz, '0');
            }

            str += mksecstr;
        }

        return str;
    }
};

template <class T> struct __attribute__((aligned(64))) singlevarnofsh { T a; };

template <size_t num, class T> class __attribute__((aligned(64))) CircleMTIO {
    std::array<T, num> elements;
    std::array<singlevarnofsh<std::atomic<int>>, num> elements_state;

    std::atomic<size_t> reading_point{};
    std::atomic<size_t> writing_point{};
    // std::atomic<size_t> read_point;
    std::mutex mtx;

  public:
    using value_type = T;
    using pair_t = std::pair<value_type, size_t>;

    auto new_write() -> std::pair<T *, size_t> {
        size_t a = writing_point.fetch_add(1);

        if (a >= num) {
            std::lock_guard<std::mutex> lck(mtx);
            a = writing_point.fetch_add(1);

            if (a >= num)
            {
                a = 0;
                writing_point = 1;
            }
        }

        if (elements_state[a].a != 0) {
            return std::pair<T *, size_t>(nullptr, 0);
        }

        elements_state[a].a = 1;

        return std::pair<T *, size_t>(&elements[a], a);
    }

    auto next() -> std::pair<T *, size_t> {
        size_t r = reading_point;

        if (elements_state[r].a != 2) {
            return std::pair<T *, size_t>(nullptr, ~std::size_t(0));
        }

        if (r == writing_point) {
            return std::pair<T *, size_t>(nullptr, ~std::size_t(0));
        }

        reading_point++;

        if (reading_point >= num) {
            reading_point = 0;
        }

        // read_point = r;

        return std::pair<T *, size_t>(&elements[r], r);
    }

    void set_free(size_t a) {
        elements_state[a].a = 0;
        // read_point = ~std::size_t(0);
    }

    void set_ready(size_t a) { elements_state[a].a = 2; }

    CircleMTIO() {
        reading_point = 0;
        writing_point = 0;
        // read_point = ~std::size_t(0);

        for (auto &b : elements_state) {
            b.a = 0;
        }
    }
};

/**
 * @brief Execute a callback when an exception is thrown and not caught.
 */




struct ExceptUnwindExec {
    std::function<void()> cb;

    explicit ExceptUnwindExec(std::function<void()> callback)
        : cb(std::move(callback)) {}

    ExceptUnwindExec(const ExceptUnwindExec &other) = default;

    auto operator=(const ExceptUnwindExec &other)
        -> ExceptUnwindExec & = default;

    ExceptUnwindExec(ExceptUnwindExec &&other) noexcept = default;

    auto operator=(ExceptUnwindExec &&other) noexcept
        -> ExceptUnwindExec & = default;

    ~ExceptUnwindExec() noexcept {
        if (std::uncaught_exceptions() == 0) {
            return;
        }

        try {
            cb();
        } catch (const std::exception &e) {
            std::cerr << __FILE__ << ": " << e.what() << '\n';
        } catch (...) {
            std::cerr << "Unknown exception\n";
        }
    }
};

class ProcessHelper {
  private:
    /* data */
  public:
    enum waitStatuses { exited, signaled, stopped, continued, unknown };

    virtual auto fork() -> pid_t;
    virtual auto wait(pid_t pid, int flags = 0) -> std::pair<waitStatuses, int>;

    virtual auto operator=(const ProcessHelper &) -> ProcessHelper & = default;
    virtual auto operator=(ProcessHelper &&) -> ProcessHelper & = default;

    ProcessHelper(const ProcessHelper &) = default;
    ProcessHelper(ProcessHelper &&) = default;

    ProcessHelper(/* args */);
    virtual ~ProcessHelper();
};

/*
 * @brief Result similar to Rust
 */



namespace utils {
enum State { OkState, ErrorState };

template <class T> struct Ok : public T {
    auto get() -> T & { return *this; }

    auto get() const -> const T & { return *this; }

    template <class fnrtn_t> auto or_else(const fnrtn_t & /**/) -> auto & {
        return *this;
    }

    template <class fnrtn_t>
    auto or_else(const fnrtn_t & /**/) const -> const auto & {
        return *this;
    }
};

template <class T> struct Err : public T {
    auto get() -> T & { return *this; }

    auto get() const -> const T & { return *this; }

    template <class fnrtn_t>
    auto or_else(const std::function<fnrtn_t()> &fun) const {
        return fun();
    }
};

template <class OkType_t, class ErrorType_t>
class Result : public std::variant<Ok<OkType_t>, Err<ErrorType_t>> {

  public:
    using error_t = Err<ErrorType_t>;
    using ok_t = Ok<OkType_t>;

    Result() = default;

    // NOLINTNEXTLINE
    Result(error_t &&errVal)
        : std::variant<ok_t, error_t>(std::forward<error_t>(errVal)) {}

    // NOLINTNEXTLINE
    Result(ok_t &&okVal)
        : std::variant<ok_t, error_t>(std::forward<ok_t>(okVal)) {}

    // NOLINTNEXTLINE
    Result(const error_t &errVal) : std::variant<ok_t, error_t>(errVal) {}

    // NOLINTNEXTLINE
    Result(const ok_t &okVal) : std::variant<ok_t, error_t>(okVal) {}

    [[nodiscard]] explicit operator bool() const {
        return std::holds_alternative<ok_t>(*this);
    }

    [[nodiscard]] auto state() const -> State {
        return std::holds_alternative<ok_t>(*this) ? State::OkState
                                                   : State::ErrorState;
    }

    auto or_else(const std::function<OkType_t()> &fun) {
        if (state() == ErrorState) {
            return fun();
        }

        return unwrap();
    }

    auto operator*() -> auto & { return std::get<0>(*this); }
    auto operator*() const -> const auto & { return std::get<0>(*this); }

    auto operator->() -> auto & { return std::get<0>(*this); }
    auto operator->() const -> const auto & { return std::get<0>(*this); }

    auto unwrap_error() -> auto & { return std::get<1>(*this); }
    auto unwrap_error() const -> const auto & { return std::get<1>(*this); }

    auto unwrap() -> OkType_t & { return std::get<0>(*this); }
    auto unwrap() const -> const OkType_t & { return std::get<0>(*this); }

    auto unwrap_or_ref(const ok_t &defaultVal) -> auto & {
        return state() == OkState ? unwrap()
                                  : std::forward<OkType_t>(defaultVal);
    }

    auto unwrap_or(ok_t &&defaultVal) -> OkType_t {
        return state() == OkState ? unwrap()
                                  : std::forward<OkType_t>(defaultVal);
    }

    auto variant() -> std::variant<ok_t, error_t> & { return *this; }

    auto variant() const -> const std::variant<ok_t, error_t> & {
        return *this;
    }
};

} // namespace utils

class ScopedStreamRedirect {
    std::ostream &originalStream;
    std::streambuf *originalBuffer;

  public:
    ScopedStreamRedirect(const ScopedStreamRedirect &) = delete;
    auto operator=(const ScopedStreamRedirect &) -> ScopedStreamRedirect & = delete;
    ScopedStreamRedirect(ScopedStreamRedirect &&) = delete;
    auto operator=(ScopedStreamRedirect &&) -> ScopedStreamRedirect & = delete;

    inline ScopedStreamRedirect(std::ostream &srcStream,
                                std::ostream &destStream)
        : originalStream(srcStream),
          originalBuffer(srcStream.rdbuf(destStream.rdbuf())) {}

    inline ~ScopedStreamRedirect() { originalStream.rdbuf(originalBuffer); }
};

struct primitivepairhash {
  public:
    template <typename T, typename U>
    auto operator()(const std::pair<T, U> &pair) const -> std::size_t {
        return std::hash<T>()(pair.first) ^ std::hash<U>()(pair.second);
    }
};

template <typename CharT, typename Traits = std::char_traits<CharT>>
class basic_stringviewbuf : public std::basic_streambuf<CharT, Traits> {
  public:
    // Types:
    using char_type = CharT;
    using traits_type = Traits;
    using int_type = typename traits_type::int_type;
    using pos_type = typename traits_type::pos_type;
    using off_type = typename traits_type::off_type;
    using streambuf_type = std::basic_streambuf<char_type, traits_type>;
    using stringview_type = std::basic_string_view<char_type, traits_type>;
    using size_type = typename stringview_type::size_type;

  private:
    std::ios_base::openmode MMode;
    stringview_type M_string; // Backing string_view buffer

  public:
    // Constructors:
    constexpr basic_stringviewbuf()
        : streambuf_type(), MMode(std::ios_base::in), M_string() {}

    explicit constexpr basic_stringviewbuf(std::ios_base::openmode mode)
        : streambuf_type(), MMode(mode), M_string() {}

    explicit constexpr basic_stringviewbuf(
        const stringview_type &in_str,
        std::ios_base::openmode inMode = std::ios_base::in)
        : streambuf_type(), MMode(inMode), M_string(in_str) {
        M_initialize_buffer(inMode);
    }

    // Move constructor and assignment
    constexpr basic_stringviewbuf(basic_stringviewbuf &&other) noexcept
        : streambuf_type(std::move(other)), MMode(other.MMode),
          M_string(std::move(other.M_string)) {
        swap(other);
    }

    constexpr auto operator=(basic_stringviewbuf &&other) noexcept
        -> basic_stringviewbuf & {
        if (this != &other) {
            swap(other);
        }
        return *this;
    }

    void swap(basic_stringviewbuf &other) noexcept {
        std::swap(MMode, other.MMode);
        std::swap(M_string, other.M_string);
        streambuf_type::swap(other);
    }

    // Deleted copy constructor and assignment operator
    basic_stringviewbuf(const basic_stringviewbuf &) = delete;
    auto operator=(const basic_stringviewbuf &)
        -> basic_stringviewbuf & = delete;

    ~basic_stringviewbuf() override = default;

    // Getters and setters:
    [[nodiscard]] auto str() const -> stringview_type {
        return M_string.substr(0, this->pptr() - this->pbase());
    }

    void str(const stringview_type &new_str) {
        M_string = new_str;
        M_initialize_buffer(MMode);
    }

  protected:
    void M_initialize_buffer(std::ios_base::openmode mode) {
        MMode = mode;
        const char_type *data = M_string.data();
        size_type len = M_string.size();

        if ((MMode & (std::ios_base::ate | std::ios_base::app)) != 0) {
            this->setp(const_cast<char_type *>(data),
                       const_cast<char_type *>(data + len));
        }

        if ((MMode & std::ios_base::in) != 0) {
            this->setg(const_cast<char_type *>(data),
                       const_cast<char_type *>(data),
                       const_cast<char_type *>(data + len));
        }
    }

    constexpr auto overflow([[maybe_unused]] int_type ch = traits_type::eof())
        -> int_type override {
        return traits_type::eof();
    }

    auto underflow() -> int_type override {
        if ((MMode & std::ios_base::in) != 0 && this->gptr() < this->egptr()) {
            return traits_type::to_int_type(*this->gptr());
        }
        return traits_type::eof();
    }

    auto pbackfail([[maybe_unused]] int_type ch = traits_type::eof())
        -> int_type override {
        if (this->eback() < this->gptr()) {
            this->gbump(-1);
            if (!traits_type::eq_int_type(ch, traits_type::eof())) {
                *this->gptr() = traits_type::to_char_type(ch);
            }
            return ch;
        }
        return traits_type::eof();
    }

    auto seekoff(off_type off, std::ios_base::seekdir way,
                 std::ios_base::openmode mode) -> pos_type override {
        if ((mode & MMode) == 0) {
            return pos_type(off_type(-1));
        }

        char_type *base =
            (mode & std::ios_base::in) != 0 ? this->eback() : this->pbase();
        char_type *current =
            (mode & std::ios_base::in) != 0 ? this->gptr() : this->pptr();
        char_type *end =
            (mode & std::ios_base::in) != 0 ? this->egptr() : this->epptr();

        off_type newpos = (way == std::ios_base::cur)   ? (current - base + off)
                          : (way == std::ios_base::beg) ? off
                          : (way == std::ios_base::end) ? (end - base + off)
                                                        : -1;

        if (newpos < 0 || newpos > (end - base)) {
            return pos_type(off_type(-1));
        }

        if ((mode & std::ios_base::in) != 0) {
            this->setg(this->eback(), this->eback() + newpos, this->egptr());
        }

        if ((mode & std::ios_base::out) != 0) {
            this->setp(this->pbase(), this->epptr());
            this->pbump(static_cast<int>(newpos));
        }

        return pos_type(newpos);
    }

    auto seekpos(pos_type sp, std::ios_base::openmode mode)
        -> pos_type override {
        return seekoff(off_type(sp), std::ios_base::beg, mode);
    }
};

using stringstream_view = basic_stringviewbuf<char>;
using wstringstream_view = basic_stringviewbuf<wchar_t>;

namespace apiframework {
// NOLINTNEXTLINE(hicpp-avoid-c-arrays, modernize-avoid-c-arrays)
auto mainboot(int argc, char *argv[], char **envp) -> int;
}
}
