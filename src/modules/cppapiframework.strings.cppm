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

export module cppapiframework.strings;


export {
namespace Strutils {
    inline void to_upper(std::string &str) {
        std::transform(str.begin(), str.end(), str.begin(),
                       [](unsigned char c) -> unsigned char {
                           return static_cast<unsigned char>(std::toupper(c));
                       });
    }

    inline void to_lower(std::string &str) {
        std::transform(str.begin(), str.end(), str.begin(),
                       [](unsigned char c) -> unsigned char {
                           return static_cast<unsigned char>(std::tolower(c));
                       });
    }

    inline void replace_chr(std::string &str, char chin, char chout) {
        for (auto &ch : str) {
            if (ch == chin) {
                ch = chout;
            }
        }
    }

    inline constexpr auto constexpr_strlen(const char *str) -> std::size_t {
        return std::string_view(str).size();
    }

    inline constexpr auto constexpr_strncpy(char *dest, const char *src,
                                                   const std::size_t n) -> char * {
        for (std::size_t i = 0; i < n; i++) {
            dest[i] = src[i];
        }
        dest[n] = 0;
        return dest;
    }

    inline constexpr auto constexpr_strncat(char *dest,
                                                   const std::size_t start,
                                                   const char *src,
                                                   const std::size_t n) -> char * {
        for (std::size_t i = start; i < n; i++) {
            dest[i] = src[i];
        }
        dest[n] = 0;
        return dest;
    }

    inline auto getCNPJNumbers(const std::string &cnpj) -> std::string {
        return std::regex_replace(cnpj, std::regex("[^A-Za-z0-9]*"), "");
    }

    inline auto join(const std::span<const std::string> &vec,
                            std::string_view term) -> std::string {
        std::string result;
        result.reserve(vec.size() * term.size());

        bool first = true;
        for (const auto &str : vec) {
            if (!first) {
                result += term;
            }
            result += str;
            first = false;
        }

        return result;
    }

    template <typename R>
        requires std::ranges::input_range<const R> &&
                 std::convertible_to<std::ranges::range_reference_t<const R>,
                                     std::string_view>
    [[nodiscard]] auto join(const R &vec, std::string_view term)
        -> std::string {
        std::string result;

#if defined(__cpp_lib_ranges_join_with) && __cpp_lib_ranges_join_with >= 202202L
        const auto string_views =
            vec | std::views::transform(
                      [](const auto &str) { return std::string_view{str}; });

        for (const char chr : string_views | std::views::join_with(term)) {
            result += chr;
        }
#else
        bool first = true;
        for (const auto &str : vec) {
            if (!first) {
                result += term;
            }

            result += std::string_view{str};
            first = false;
        }
#endif

        return result;
    }

    template <class StrType = std::string>
    auto explode(std::string_view strview, std::string_view term)
        -> std::vector<StrType> {
        std::size_t current = 0;
        std::vector<StrType> result;

        if (strview.empty()) {
            return result;
        }

        if (term.empty()) {
            result.emplace_back(strview);
            return result;
        }

        do {
            auto sep = strview.find(term, current);

            result.emplace_back(strview.substr(
                current,
                (sep == std::string_view::npos) ? sep : (sep - current)));

            if (sep == std::string_view::npos) {
                break;
            }

            current = sep + term.size();
        } while (current < strview.size());

        return result;
    }

    auto url_decode(const std::string &str) -> std::string {
        std::string result;
        result.reserve(str.size());

        std::unordered_map<char, int> arrmap = {
            std::pair<char, int>('0', 0),   std::pair<char, int>('1', 1),
            std::pair<char, int>('2', 2),   std::pair<char, int>('3', 3),
            std::pair<char, int>('4', 4),   std::pair<char, int>('5', 5),
            std::pair<char, int>('6', 6),   std::pair<char, int>('7', 7),
            std::pair<char, int>('8', 8),   std::pair<char, int>('9', 9),
            std::pair<char, int>('A', 0xA), std::pair<char, int>('B', 0xB),
            std::pair<char, int>('C', 0xC), std::pair<char, int>('D', 0xD),
            std::pair<char, int>('E', 0xE), std::pair<char, int>('F', 0xF),
        };

        int chrsize = 0;
        unsigned int tempchchr = 0;
        bool inchr = false;

        for (const auto &c : str) {
            if (chrsize == 2) {
                result.append(1U, static_cast<char>(tempchchr));
                inchr = false;
                chrsize = 0;
                tempchchr = 0;
            }

            if (c == '%') {
                inchr = true;
                chrsize = 0;
                tempchchr = 0;
                continue;
            }

            if (inchr) {
                if (chrsize == 0) {
                    tempchchr = 0;
                    tempchchr |= static_cast<unsigned>(arrmap[c]) << 4U;
                    ++chrsize;
                } else {
                    tempchchr |= static_cast<unsigned>(arrmap[c]);
                    ++chrsize;
                }
            } else {
                result.append(1U, c);
            }
        }

        if (chrsize == 2) {
            result.append(1U, static_cast<char>(tempchchr));
        }

        return result;
    }

    template <class... Types>
    auto multi_concat(const Types &...args) -> std::string {
        const std::array<std::string_view,
                         std::tuple_size<std::tuple<Types...>>::value>
            // NOLINTNEXTLINE(hicpp-no-array-decay)
            values = {std::forward<const std::string_view>(args)...};
        std::string result;
        std::size_t sizes = 0;
        for (const auto &str : values) {
            sizes += str.size();
        }

        result.reserve(sizes);

        for (const auto &str : values) {
            result += str;
        }
        return result;
    }

    template <class StrType = std::string>
    auto split(std::string_view strview, std::string_view term)
        -> std::vector<StrType> {
        std::size_t current = 0;
        std::vector<StrType> result;

        if (strview.empty()) {
            return result;
        }

        if (term.empty()) {
            result.emplace_back(strview);
            return result;
        }

        do {
            auto sep = strview.find(term, current);

            result.emplace_back(strview.substr(
                current,
                (sep == std::string_view::npos) ? sep : (sep - current)));

            if (sep == std::string_view::npos) {
                break;
            }

            current = sep + term.size();
        } while (current < strview.size());

        return result;
    }
};

// UTF-8 decoder conforme Unicode Standard §3.9 "Best Practices for Using
// U+FFFD"
//
// Política de erro: 1 byte consumido por byte inválido, U+FFFD emitido.
// Isso segue a recomendação de "substitution of maximal subparts" do padrão
// Unicode — nunca engole bytes que poderiam iniciar um codepoint válido.
//
// Rejeita:
//   - continuação bytes soltos
//   - sequências truncadas (boundary check obrigatório via parâmetro 'end')
//   - overlong encodings
//   - surrogates (U+D800–U+DFFF)
//   - valores acima de U+10FFFF

namespace utf8 {

#ifndef INDEXADOR_LIFETIMEBOUND
#if defined(__clang__) || defined(__EMSCRIPTEN__)
#define INDEXADOR_LIFETIMEBOUND [[clang::lifetimebound]]
#else
#define INDEXADOR_LIFETIMEBOUND
#endif
#endif

inline constexpr uint32_t REPLACEMENT_CHAR = 0xFFFD;
inline constexpr uint32_t UNICODE_MAX = 0x10FFFF;

struct CodepointResult {
    uint32_t codepoint; // valor Unicode decodificado, ou REPLACEMENT_CHAR
    unsigned size;      // bytes avançados no buffer (sempre >= 1)
};

// 'end' é obrigatório — não existe versão sem boundary check.
inline auto decode(const char *p, const char *end) noexcept -> CodepointResult {
    auto byte = [](const char *c) -> unsigned char {
        return static_cast<unsigned char>(*c);
    };
    auto isCont = [&](const char *c) -> bool {
        return (byte(c) & 0xC0U) == 0x80U;
    };

    if ((p == nullptr) || p >= end) {
        return {0, 0};
    }

    unsigned char const c = byte(p);

    // ── ASCII ────────────────────────────────────────────────────────────────
    if (c < 0x80U) {
        return {c, 1};
    }

    // ── 2-byte: 110xxxxx 10xxxxxx ────────────────────────────────────────────
    if ((c & 0xE0U) == 0xC0U) {
        if (p + 1 >= end || !isCont(p + 1)) {
            return {REPLACEMENT_CHAR, 1};
        }
        uint32_t const cp = ((c & 0x1FU) << 6) | (byte(p + 1) & 0x3FU);
        if (cp < 0x80U) {
            return {REPLACEMENT_CHAR, 1}; // overlong → avança 1 byte
        }
        return {cp, 2};
    }

    // ── 3-byte: 1110xxxx 10xxxxxx 10xxxxxx ───────────────────────────────────
    if ((c & 0xF0U) == 0xE0U) {
        if (p + 1 >= end || !isCont(p + 1)) {
            return {REPLACEMENT_CHAR, 1};
        }
        if (p + 2 >= end || !isCont(p + 2)) {
            return {REPLACEMENT_CHAR, 1};
        }
        uint32_t const cp = ((c & 0x0FU) << 12) | ((byte(p + 1) & 0x3FU) << 6) |
                            (byte(p + 2) & 0x3FU);
        if (cp < 0x0800U) {
            return {REPLACEMENT_CHAR, 1}; // overlong
        }
        if (cp >= 0xD800U && cp <= 0xDFFFU) {
            return {REPLACEMENT_CHAR, 1}; // surrogate
        }
        return {cp, 3};
    }

    // ── 4-byte: 11110xxx 10xxxxxx 10xxxxxx 10xxxxxx
    // ───────────────────────────
    if ((c & 0xF8U) == 0xF0U) {
        if (p + 1 >= end || !isCont(p + 1)) {
            return {REPLACEMENT_CHAR, 1};
        }
        if (p + 2 >= end || !isCont(p + 2)) {
            return {REPLACEMENT_CHAR, 1};
        }
        if (p + 3 >= end || !isCont(p + 3)) {
            return {REPLACEMENT_CHAR, 1};
        }
        uint32_t const cp =
            ((c & 0x07U) << 18) | ((byte(p + 1) & 0x3FU) << 12) |
            ((byte(p + 2) & 0x3FU) << 6) | (byte(p + 3) & 0x3FU);
        if (cp < 0x10000U) {
            return {REPLACEMENT_CHAR, 1}; // overlong
        }
        if (cp > UNICODE_MAX) {
            return {REPLACEMENT_CHAR, 1}; // fora do Unicode
        }
        return {cp, 4};
    }

    // Byte inválido (continuation byte solto, 0xFE ou 0xFF)
    return {REPLACEMENT_CHAR, 1};
}

// ─────────────────────────────────────────────────────────────────────────────

struct iterator {
    const char *ptr;
    const char *end_ptr;

    constexpr iterator(INDEXADOR_LIFETIMEBOUND const char *p,
                       INDEXADOR_LIFETIMEBOUND const char *e) noexcept
        : ptr(p), end_ptr(e) {}

    explicit iterator(INDEXADOR_LIFETIMEBOUND std::string_view sv) noexcept
        : iterator(sv.data(), sv.data() + sv.size()) {}

    explicit iterator(INDEXADOR_LIFETIMEBOUND const std::string &s) noexcept
        : iterator(s.data(), s.data() + s.size()) {}

    constexpr iterator(const iterator &) = default;
    constexpr auto operator=(const iterator &) -> iterator & = default;

    [[nodiscard]] constexpr auto begin() const noexcept -> iterator {
        return *this;
    }
    [[nodiscard]] constexpr auto end() const noexcept -> iterator {
        return {end_ptr, end_ptr};
    }

    // Retorna a string_view dos bytes crus do codepoint atual.
    [[nodiscard]] auto raw_bytes() const noexcept -> std::string_view {
        if (ptr >= end_ptr) {
            return {ptr, 0};
        }
        auto [cp, sz] = decode(ptr, end_ptr);
        return {ptr, sz};
    }

    // ── Iterator traits (input iterator) ─────────────────────────────────────
    using difference_type = std::ptrdiff_t;
    using value_type = uint32_t;
    using pointer = const uint32_t *;
    using reference = uint32_t; // retornado por valor — sem referência pendente
    using iterator_category = std::input_iterator_tag;

    // Conta codepoints. O(n) — não chame em loop crítico.
    // [[nodiscard]] para evitar chamada acidental sem uso do resultado.
    [[nodiscard]] auto
    count_codepoints() const noexcept -> std::ptrdiff_t { // O(n)
        return std::distance(begin(), end());
    }

    constexpr iterator &operator++() noexcept INDEXADOR_LIFETIMEBOUND {
        if (ptr < end_ptr) {
            auto [cp, sz] = decode(ptr, end_ptr);
            ptr += sz; // sz >= 1 garantido por decode()
        }
        return *this;
    }

    constexpr iterator operator++(int) noexcept INDEXADOR_LIFETIMEBOUND {
        auto copy = *this;
        ++(*this);
        return copy;
    }

    // Contrato: só compare iteradores do mesmo range.
    // Compara apenas ptr (semantica de input_iterator, igual a
    // std::istream_iterator). Dois end() de ranges distintos com mesmo end_ptr
    // são iguais — comportamento correto para o uso pretendido (loops range-for
    // e std::distance).
    constexpr auto operator==(const iterator &o) const noexcept -> bool {
        return ptr == o.ptr;
    }
    constexpr auto operator!=(const iterator &o) const noexcept -> bool {
        return ptr != o.ptr;
    }

    constexpr auto operator*() const noexcept -> uint32_t {
        if (ptr >= end_ptr) {
            return 0;
        }
        return decode(ptr, end_ptr).codepoint;
    }
};

// Retorna uma string_view dos bytes correspondentes a
// 'count' codepoints a partir do índice 'pos' (base 0).
// Complexidade: O(pos + count) — percorre o range uma vez.
// Retorna string_view vazia se pos >= tamanho total.
[[nodiscard]] inline auto substr(
    std::string_view utf8str, std::size_t pos,
    std::size_t count = std::string_view::npos) noexcept -> std::string_view {
    const char *base = utf8str.data();
    const char *end = base + utf8str.size();

    // Avança até 'pos'
    const char *start_ptr = base;
    for (std::size_t i = 0; i < pos; ++i) {
        if (start_ptr >= end) {
            return {end, 0}; // pos além do fim
        }
        auto [cp, sz] = decode(start_ptr, end);
        start_ptr += sz;
    }

    // Avança 'count' codepoints a partir de start_ptr
    const char *end_ptr = start_ptr;
    for (std::size_t i = 0; i < count; ++i) {
        if (end_ptr >= end) {
            break; // trunca no fim da string
        }
        auto [cp, sz] = decode(end_ptr, end);
        end_ptr += sz;
    }

    return {start_ptr, static_cast<std::size_t>(end_ptr - start_ptr)};
}

// ─────────────────────────────────────────────────────────────────────────────

// View UTF-8 com cache lazy de contagem de codepoints.
// SIZE_MAX é o sentinel "ainda não calculado": distingue string vazia
// (count==0) de string não calculada.
struct string_view_utf8 {
    std::string_view internalstr;
    mutable std::size_t cached_count{SIZE_MAX}; // SIZE_MAX = não calculado
    // Cache de offsets (em bytes) para cada codepoint — construído lazy.
    mutable std::vector<std::size_t> cached_offsets;

    explicit string_view_utf8(
        INDEXADOR_LIFETIMEBOUND std::string_view sv) noexcept
        : internalstr(sv) {}
    explicit string_view_utf8(
        INDEXADOR_LIFETIMEBOUND const std::string &s) noexcept
        : internalstr(s) {}

    explicit operator std::string_view() const noexcept { return internalstr; }

    auto begin() const noexcept -> iterator {
        return {internalstr.data(), internalstr.data() + internalstr.size()};
    }
    auto end() const noexcept -> iterator {
        const auto *e = internalstr.data() + internalstr.size();
        return {e, e};
    }

    // O(n) na primeira chamada, O(1) depois.
    // String vazia retorna 0 corretamente sem recalcular.
    [[nodiscard]] auto
    count_codepoints() const noexcept -> std::size_t { // O(1) amortizado
        if (cached_count == SIZE_MAX) {
            // Construir cache de offsets e definir cached_count.
            if (cached_offsets.empty() && !internalstr.empty()) {
                const char *base = internalstr.data();
                const char *end = base + internalstr.size();
                const char *p = base;
                while (p < end) {
                    cached_offsets.push_back(
                        static_cast<std::size_t>(p - base));
                    auto [cp, sz] = decode(p, end);
                    p += sz;
                }
            }
            cached_count = cached_offsets.size();
        }
        return cached_count;
    }

    // Tamanho em bytes (barato, sempre O(1))
    [[nodiscard]] constexpr auto byte_size() const noexcept -> std::size_t {
        return internalstr.size();
    }

    [[nodiscard]] auto substr(std::size_t pos,
                              std::size_t count = std::string_view::npos)
        const noexcept -> std::string_view {
        // Usar cache de offsets para tornar substr amortizado O(1).
        if (internalstr.empty()) {
            return {internalstr.data(), 0};
        }

        // Assegura cache
        if (cached_count == SIZE_MAX) {
            (void)count_codepoints();
        }

        if (pos >= cached_count) {
            return {internalstr.data() + internalstr.size(), 0};
        }
        const char *base = internalstr.data();

        std::size_t const start_byte = cached_offsets[pos];
        std::size_t end_byte = 0;
        if (count == std::string_view::npos) {
            end_byte = static_cast<std::size_t>(internalstr.size());
        } else {
            std::size_t const last_index = pos + count;
            if (last_index >= cached_count) {
                end_byte = static_cast<std::size_t>(internalstr.size());
            } else {
                end_byte = cached_offsets[last_index];
            }
        }

        return {base + start_byte, end_byte - start_byte};
    }

    auto empty() const noexcept -> bool { return internalstr.empty(); }

    auto find(uint32_t codepoint) const noexcept -> size_t {
        if (internalstr.empty()) {
            return std::string_view::npos;
        }

        if (cached_count == SIZE_MAX) {
            (void)count_codepoints();
        }
        const char *base = internalstr.data();
        const char *end = base + internalstr.size();

        for (std::size_t i = 0; i < cached_count; ++i) {
            const char *p = base + cached_offsets[i];
            if (decode(p, end).codepoint == codepoint) {
                return i;
            }
        }
        return std::string_view::npos;
    }

    auto find_first_of(const string_view_utf8 &chars,
                       size_t current = 0) const noexcept -> size_t {
        if (internalstr.empty()) {
            return std::string_view::npos;
        }

        if (cached_count == SIZE_MAX) {
            (void)count_codepoints();
        }
        if (current >= cached_count) {
            return std::string_view::npos;
        }

        const char *base = internalstr.data();
        const char *end = base + internalstr.size();

        for (std::size_t i = current; i < cached_count; ++i) {
            const char *p = base + cached_offsets[i];
            uint32_t const cpoint = decode(p, end).codepoint;
            if (chars.find(cpoint) != std::string_view::npos) {
                return i;
            }
        }
        return std::string_view::npos;
    }

    auto find_first_not_of(const string_view_utf8 &chars,
                           size_t current = 0) const noexcept -> size_t {
        if (internalstr.empty()) {
            return std::string_view::npos;
        }

        if (cached_count == SIZE_MAX) {
            (void)count_codepoints();
        }

        if (current >= cached_count) {
            return std::string_view::npos;
        }

        const char *base = internalstr.data();
        const char *end = base + internalstr.size();

        for (std::size_t i = current; i < cached_count; ++i) {
            const char *p = base + cached_offsets[i];
            uint32_t const cpoint = decode(p, end).codepoint;
            if (chars.find(cpoint) == std::string_view::npos) {
                return i;
            }
        }
        return std::string_view::npos;
    }

    /*auto find_last_not_of(string_view_utf8 chars, size_t current = 0) const
    noexcept
        -> size_t {
        auto it = end();
        std::advance(it, -static_cast<ptrdiff_t>(current));
        for (; it != begin(); --it) {
            if (chars.find(*it) == std::string_view::npos) {
                return static_cast<size_t>(
                    std::abs(std::distance(begin(), it)));
            }
        }
        return std::string_view::npos;
    }*/
};

template <class StrType = string_view_utf8>
inline auto multisplit(const string_view_utf8 &strview,
                       const string_view_utf8 &charlist)
    -> std::vector<StrType> {
    std::vector<StrType> result;

    if (strview.empty()) {
        return result;
    }

    if (charlist.empty()) {
        result.emplace_back(strview);
        return result;
    }

    // Tabela de separadores: monta uma vez, consulta em O(1) médio.
    std::unordered_set<uint32_t> separators;
    separators.reserve(charlist.count_codepoints());
    for (uint32_t const cp : charlist) {
        separators.insert(cp);
    }

    const char *base = strview.internalstr.data();
    const char *end = base + strview.internalstr.size();

    const char *segment_begin = base;
    const char *p = base;

    while (p < end) {
        auto [cp, sz] = decode(p, end);

        if (separators.find(cp) != separators.end()) {
            auto len = static_cast<std::size_t>(p - segment_begin);

            if (len > 0) {
                result.emplace_back(std::string_view(segment_begin, len));
            }

            p += sz;
            segment_begin = p;
        } else {
            p += sz;
        }
    }

    // Mantém o comportamento atual: não cria item vazio no final
    // quando a string termina com separador.
    if (segment_begin < end && (end - segment_begin) > 0) {
        result.emplace_back(std::string_view(
            segment_begin, static_cast<std::size_t>(end - segment_begin)));
    }

    return result;
}

template <class StrType = string_view_utf8>
inline auto multisplit(const string_view_utf8 &strview,
                       const std::unordered_set<uint32_t> &separators)
    -> std::vector<StrType> {
    std::vector<StrType> result;

    if (strview.empty()) {
        return result;
    }

    if (separators.empty()) {
        result.emplace_back(strview);
        return result;
    }

    const char *base = strview.internalstr.data();
    const char *end = base + strview.internalstr.size();

    const char *segment_begin = base;
    const char *p = base;

    while (p < end) {
        auto [cp, sz] = decode(p, end);

        if (separators.find(cp) != separators.end()) {
            auto len = static_cast<std::size_t>(p - segment_begin);

            if (len > 0) {
                result.emplace_back(std::string_view(segment_begin, len));
            }

            p += sz;
            segment_begin = p;
        } else {
            p += sz;
        }
    }

    // Mantém o comportamento atual: não cria item vazio no final
    // quando a string termina com separador.
    if (segment_begin < end && (end - segment_begin) > 0) {
        result.emplace_back(std::string_view(
            segment_begin, static_cast<std::size_t>(end - segment_begin)));
    }

    return result;
}

/*inline auto trim(string_view_utf8 strview,
                 string_view_utf8 trim_chars =
string_view_utf8{std::string_view(" \t\n\r\f\v")})
    -> string_view_utf8 {
    const auto strBegin = strview.find_first_not_of(trim_chars);
    if (strBegin == std::string_view::npos) {
        return {}; // String is all whitespace
    }

    const auto strEnd = strview.find_last_not_of(trim_chars);
    const auto strRange = strEnd - strBegin + 1;

    return strview.substr(strBegin, strRange);
}*/

} // namespace utf8

#undef INDEXADOR_LIFETIMEBOUND
}
