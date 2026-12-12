import std;

using namespace std::string_literals;
using namespace std::string_view_literals;
namespace chrono = std::chrono;

namespace {
template <class T>
using Copy = std::enable_if_t<std::is_arithmetic_v<T>, std::decay_t<T>>;

static_assert(std::is_arithmetic<int>::value);
static_assert(std::is_same_v<Copy<const int>, int>);
static_assert(std::true_type::value && !std::false_type::value);
static_assert(std::is_void<void>::value);
static_assert(std::convertible_to<std::uint8_t, int>);
static_assert(std::numeric_limits<std::uint32_t>::digits == 32);
static_assert(std::is_same_v<std::invoke_result_t<int(*)(int), int>,
                            std::invoke_result<int(*)(int), int>::type>);
static_assert(std::is_same_v<decltype(std::declval<int>()), int&&>);
static_assert(std::tuple_size<std::tuple<int, int>>::value == 2);
static_assert(std::numeric_limits<std::size_t>::max() > 0);
static_assert(std::string::npos == std::string_view::npos);
static_assert("text"sv.size() == 4);
static_assert(std::is_same_v<std::basic_string_view<char, std::char_traits<char>>,
                            std::string_view>);
static_assert(std::ranges::input_range<std::span<int>>);
static_assert(std::is_same_v<std::ranges::range_reference_t<std::span<int>>, int&>);
static_assert(std::is_same_v<std::istream_iterator<int>::iterator_category,
                            std::input_iterator_tag>);

struct Base {
    virtual ~Base() = default;
};
struct Derived : Base {};

bool containers_and_algorithms() {
    std::array input{1, 2, 3};
    std::vector<int> values;
    std::copy(input.begin(), std::end(input), std::back_insert_iterator(values));
    std::copy_n(input.begin(), 2, values.begin());
    auto it = values.begin();
    std::advance(it, 1);
    if (std::distance(values.begin(), it) != std::ptrdiff_t{1} ||
        std::find(values.begin(), values.end(), 2) != it ||
        std::find_if(values.begin(), values.end(), [](int n) { return n == 2; }) != it)
        return false;

    std::span span(values);
    std::transform(span.begin(), span.end(), span.begin(), [](int n) { return std::abs(-n); });
    auto doubled = span | std::views::transform([](int n) { return n * 2; });
    std::deque<int> deque(doubled.begin(), doubled.end());
    std::forward_list<int> list{1, 2, 3};
    std::priority_queue<int> priority(deque.begin(), deque.end());
    std::stack<int> stack;
    stack.push(priority.top());

    std::map<int, int> map{{1, stack.top()}};
    std::unordered_map<int, int, std::hash<int>> unordered(map.begin(), map.end());
    std::unordered_set<int> set{unordered.at(1)};
    return std::accumulate(values.begin(), values.end(), 0) == 6 &&
           set.contains(std::max(6, 1)) &&
           std::all_of(list.begin(), list.end(), [](int n) { return n > 0; });
}

template <class T>
std::decay_t<T> forward_value(T&& value) {
    return std::forward<T>(value);
}

bool values_and_rtti() {
    std::string text = "12"s;
    std::string::const_iterator first = text.cbegin();
    if (*first != '1') return false;
    std::pair pair = std::make_pair(std::stoi(text), std::stoll(text));
    auto tuple = std::tuple(std::stoul(text), std::stoull(text));
    auto [a, b] = tuple;
    std::tie(a, b) = tuple;
    auto swapped = a;
    std::swap(a, swapped);

    std::optional<int> optional = std::nullopt;
    optional = std::get<0>(pair);
    std::variant<int, std::string> variant = std::to_string(*optional);
    std::function<int(const std::string&)> parse = [](const std::string& s) { return std::stoi(s); };
    auto parsed = std::visit([&](const auto& value) -> int {
        if constexpr (std::is_same_v<std::decay_t<decltype(value)>, int>)
            return value;
        else
            return std::ref(parse)(value);
    }, variant);

    std::unique_ptr<int> unique = std::make_unique<int>(parsed);
    std::shared_ptr<Base> shared = std::make_shared<Derived>();
    std::weak_ptr<Base> weak = shared;
    auto derived = std::dynamic_pointer_cast<Derived>(weak.lock());
    auto base = std::static_pointer_cast<Base>(derived);
    auto bytes = std::reinterpret_pointer_cast<unsigned char>(base);
    const Base& object = *base;
    const std::type_info& info = typeid(object);
    [[maybe_unused]] const auto* nothrow_tag = std::addressof(std::nothrow);
    static_assert(std::is_same_v<decltype(std::nothrow), const std::nothrow_t>);
    [[maybe_unused]] std::bad_alloc allocation_error;
    [[maybe_unused]] std::bad_cast cast_error;
    [[maybe_unused]] std::bad_typeid type_error;

    try {
        throw std::invalid_argument("argument");
    } catch (const std::exception&) {
        const std::exception_ptr captured = std::current_exception();
        try {
            std::rethrow_exception(captured);
        } catch (const std::runtime_error&) {
            return false;
        } catch (const std::invalid_argument&) {
            return std::uncaught_exceptions() == 0 && info == typeid(Derived) &&
                   bytes && std::holds_alternative<std::string>(variant) &&
                   std::apply([](auto x, auto y) { return x + y; }, tuple) == a + b &&
                   *unique == 12 && forward_value(std::move(text)) == "12";
        }
    }
    return false;
}

bool streams_and_format() {
    constexpr auto mode = std::ios::app | std::ios::binary | std::ios::in |
                          std::ios::out | std::ios::trunc;
    constexpr std::ios_base::openmode other = std::ios_base::app | std::ios_base::ate |
                                             std::ios_base::in | std::ios_base::out;
    constexpr std::ios_base::seekdir direction = std::ios_base::cur;
    static_assert(std::ios::beg == std::ios_base::beg && std::ios::end == std::ios_base::end);
    [[maybe_unused]] std::fstream file;
    [[maybe_unused]] std::ifstream input_file;

    std::stringstream buffer(mode | other);
    std::ostream& output = buffer;
    std::istream& input = buffer;
    std::streambuf* raw = buffer.rdbuf();
    std::basic_streambuf<char>* standard_buffer = raw;
    const std::streamsize available = standard_buffer->in_avail();
    output << std::format("{}", std::toupper('a') == 'A' ? 42 : 0) << std::endl;
    input.seekg(std::streampos(0));
    input.seekg(0, direction);
    std::string line;
    std::getline(input, line);

    std::ostringstream result;
    std::ostream_iterator<char> characters(result);
    *characters = static_cast<char>(std::tolower('A'));
    std::istreambuf_iterator<char> remaining(input);
    std::istringstream date("2025-01-02");
    std::tm parts{};
    date >> std::get_time(&parts, "%Y-%m-%d");
    const std::time_t time = std::mktime(&parts);
    auto stripped = std::regex_replace(line, std::regex("[^0-9]"), "");
    [[maybe_unused]] std::ostream& stdout_stream = std::cout;
    [[maybe_unused]] std::ostream& stderr_stream = std::cerr;
    return available >= 0 && remaining == std::istreambuf_iterator<char>{} &&
           stripped == "42" && result.str() == "a" && time != std::time_t{-1};
}

bool clocks_threads_and_files() {
    const std::chrono::steady_clock::time_point steady = std::chrono::steady_clock::now();
    const std::chrono::high_resolution_clock::time_point fast =
        std::chrono::high_resolution_clock::now();
    const std::chrono::system_clock::time_point wall = std::chrono::system_clock::now();
    const auto epoch = std::chrono::system_clock::to_time_t(wall);
    const auto fast_epoch = std::chrono::high_resolution_clock::to_time_t(fast);
    const auto seconds = std::chrono::duration_cast<std::chrono::seconds>(
        std::chrono::hours(1) + std::chrono::milliseconds(1) +
        std::chrono::microseconds(1) + std::chrono::nanoseconds(1));
    const std::chrono::time_point<std::chrono::system_clock> rounded =
        std::chrono::system_clock::from_time_t(epoch);

    std::mutex mutex;
    std::condition_variable condition;
    std::atomic<int> value{0};
    const std::thread::id caller = std::this_thread::get_id();
    std::thread worker([&] {
        const std::lock_guard lock(mutex);
        value.store(std::this_thread::get_id() != caller, std::memory_order_relaxed);
        condition.notify_one();
    });
    worker.join();
    std::unique_lock lock(mutex);
    const auto status = condition.wait_until(lock, steady);
    std::this_thread::yield();
    std::this_thread::sleep_for(std::chrono::nanoseconds(0));

    std::error_code error;
    const auto temp = std::filesystem::temp_directory_path(error);
    if (error) return false;
    const std::filesystem::path dir = std::filesystem::absolute(temp / std::format("cppapi-std-test-{}", fast.time_since_epoch().count()));
    if (!std::filesystem::create_directories(dir, error) || error) return false;
    const auto file = dir / "stream";
    { std::ofstream stream(file); stream << 'x'; }
    const auto canonical = std::filesystem::canonical(file, error);
    const std::filesystem::file_time_type written = std::filesystem::last_write_time(canonical, error);
    const bool file_ok = !error && std::filesystem::exists(canonical) && std::filesystem::file_size(canonical) == 1 &&
                         written != std::filesystem::file_time_type::min();
    const bool removed = std::filesystem::remove(file, error) && std::filesystem::remove(dir, error);

    return file_ok && removed && rounded <= wall && fast_epoch > 0 &&
           seconds.count() == 3600 && value.load(std::memory_order_relaxed) == 1 &&
           (status == std::cv_status::timeout || status == std::cv_status::no_timeout);
}
// Cover families outside the framework inventory and dependent lookup in ADL.
bool additional_standard_apis() {
    using namespace std::literals;
    static_assert(1s == chrono::seconds{1});
    static_assert((2.0i).imag() == 2.0);
    static_assert(2025y / 1 / 2 == chrono::year_month_day(2025y, chrono::January, 2d));
    static_assert(std::numbers::pi > 3.0);
    static_assert(std::popcount(0b1010u) == 2);
    static_assert(std::is_execution_policy_v<std::execution::sequenced_policy>);
#if __has_builtin(__is_layout_compatible)
    static_assert(std::is_layout_compatible_v<int, int>);
#endif
#if __has_builtin(__is_pointer_interconvertible_base_of)
    static_assert(std::is_pointer_interconvertible_base_of_v<int, int> == false);
#endif
    static_assert(std::is_same_v<std::underlying_type_t<std::byte>, unsigned char>);
    static_assert(std::ranges::random_access_range<std::pmr::vector<int>>);

    std::pmr::monotonic_buffer_resource resource;
    std::pmr::vector<int> values({3, 1, 2}, &resource);
    const auto pipeline = std::views::filter([](int n) { return n > 1; }) |
                          std::views::transform([](int n) { return n + 1; });
    std::ranges::sort(values);
    auto transformed = values | pipeline;
    std::ranges::iter_swap(values.begin(), values.begin() + 1);
    const int moved = std::ranges::iter_move(values.begin());

    std::binary_semaphore semaphore(1);
    semaphore.acquire();
    semaphore.release();
    std::promise<int> promise;
    auto future = promise.get_future();
    promise.set_value(42);

    std::ostringstream output;
    { std::osyncstream sync(output); sync << *transformed.begin(); }
    char text[8]{};
    const auto result = std::to_chars(text, text + sizeof(text), future.get());
    const std::size_t length = std::strlen(text);
    const std::source_location location = std::source_location::current();
    const auto coroutine = std::noop_coroutine();
    const bool regex_match = std::regex_match("42", std::regex("42", std::regex_constants::icase));
    return moved == 2 && output.str() == "3" && coroutine &&
           result.ec == std::errc{} && length == 2 && location.line() > 0 && regex_match;
}
} // namespace

int main() {
    return containers_and_algorithms() && values_and_rtti() &&
           streams_and_format() && clocks_threads_and_files() &&
           additional_standard_apis() ? 0 : 1;
}
