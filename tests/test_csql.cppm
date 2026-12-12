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




// NOLINTNEXTLINE
TEST(TestCSQL, sql_date_add_now_seconds) {
    auto now = std::chrono::system_clock::now();
    now += std::chrono::seconds(10);
    now += std::chrono::milliseconds(10);
    EXPECT_EQ(CSql::sql_date_add_now_seconds(CSql::time_point_to_seconds(now)),
              "DATE_ADD(NOW(), INTERVAL 10 SECOND)");
}
