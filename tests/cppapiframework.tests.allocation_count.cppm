module;

#include <atomic>
#include <cstdint>
#include <algorithm>
#include <array>
#include <chrono>
#include <condition_variable>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <memory>
#include <optional>
#include <ranges>
#include <sstream>
#include <string>
#include <string_view>
#include <thread>
#include <utility>
#include <vector>
#include <regex>
#include <format>
#include <numeric>
#include <random>
#include <Poco/JSON/Parser.h>
#include <Poco/Exception.h>
#include <Poco/UUIDGenerator.h>
#include <Poco/Redis/Command.h>
#include <pistache/router.h>
#include <cppapiframework/jobs.inc>
#include <cppapiframework/json.inc>
#include <cppapiframework/result.inc>
#include <cppapiframework/logging.inc>
#include <cppapiframework/openapi.inc>
#include <cppapiframework/stdlog.inc>

export module cppapiframework.tests.allocation_count;
import cppapiframework;


export {

class AllocationCount {

  public:
    static auto getAllocationCount() -> std::atomic<std::size_t> &;
    static auto getAllocationSize() -> std::atomic<std::size_t> &;
    static auto getDeallocationCount() -> std::atomic<std::size_t> &;

    static auto optimizationBarrier(void *ptr) -> void;
};
}
