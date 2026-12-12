module;

#include <cstddef>
#include <cstdlib>
#include <new>
#include <algorithm>
#include <array>
#include <atomic>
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

module cppapiframework.tests.allocation_count;
import cppapiframework;



void operator delete(void *ptr, size_t blksize) noexcept;

static std::atomic<std::size_t> allocations{0};
static std::atomic<std::size_t> allocationSize{0};
static std::atomic<std::size_t> deallocations{0};

auto operator new(std::size_t n) -> void * {
    ++allocations;
    allocationSize += n;
    if (void *ptr = malloc(n == 0 ? 1 : n)) { // NOLINT(hicpp-no-malloc)
        return ptr;
    }
    throw std::bad_alloc();
}

// Keep nothrow allocations on the same malloc/free path as throwing new.
// Otherwise ASan's nothrow new is paired with our free-based delete.
auto operator new(std::size_t n, const std::nothrow_t &) noexcept -> void * {
    try {
        return ::operator new(n);
    } catch (...) {
        return nullptr;
    }
}

void operator delete(void *ptr, const std::nothrow_t &) noexcept {
    ::operator delete(ptr);
}

void operator delete(void *ptr) noexcept {
    ++deallocations;
    free(ptr); // NOLINT(hicpp-no-malloc)
}

void operator delete(void *ptr, size_t /*blksize*/) noexcept {
    ++deallocations;
    free(ptr); // NOLINT(hicpp-no-malloc)
}

auto AllocationCount::getAllocationCount() -> std::atomic<std::size_t> & {
    return allocations;
}

auto AllocationCount::getAllocationSize() -> std::atomic<std::size_t> & {
    return allocationSize;
}

auto AllocationCount::getDeallocationCount() -> std::atomic<std::size_t> & {
    return deallocations;
}

auto AllocationCount::optimizationBarrier(void *ptr) -> void { (void)ptr; }
