#include <gtest/gtest.h>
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

import cppapiframework;




TEST(ExceptUnwindTest, ExceptUnwindExec) {
    int calledTimes = 0;
    auto callbackfn = [&]() -> void { ++calledTimes; };

    {
        ExceptUnwindExec exec(callbackfn);
        EXPECT_EQ(calledTimes, 0);
    }

    EXPECT_EQ(calledTimes, 0);
}

[[noreturn]] static void someErrorFun(int &counter) {
    ExceptUnwindExec exec([&counter]() -> void {
        ++counter;
        std::cerr << "someErrorFun" << std::endl;
    });

    throw std::runtime_error("Test");
}

TEST(ExceptUnwindTest, ExceptUnwindExecInFunc) {
    int counter = 0;
    try {
        someErrorFun(counter);
    } catch (const std::exception &e) {
        std::cerr << __FILE__ << "   " << e.what() << std::endl;
    }

    EXPECT_EQ(counter, 1);
}

TEST(ExceptUnwindTest, ExceptUnwindExecThrow) {
    int calledTimes = 0;
    auto callbackfn = [&]() -> void { ++calledTimes; };

    try {
        ExceptUnwindExec exec(callbackfn);
        EXPECT_EQ(calledTimes, 0);

        throw std::runtime_error("Test");
    } catch (const std::exception &e) {
        std::cerr << __FILE__ << "   " << e.what() << std::endl;
    }

    EXPECT_EQ(calledTimes, 1);
}
