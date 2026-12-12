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





TEST(StrutilsCNPJ, RemovesPunctuationAndKeepsDigits) {
    const std::string input = "12.345.678/0001-95";
    const std::string out = Strutils::getCNPJNumbers(input);
    EXPECT_EQ(out, "12345678000195");
}

TEST(StrutilsCNPJ, KeepsLettersAndDigitsForFutureFormat) {
    const std::string input = "AB12.CD34/EF56-78";
    const std::string out = Strutils::getCNPJNumbers(input);
    EXPECT_EQ(out, "AB12CD34EF5678");
}

TEST(StrutilsCNPJ, RemovesSpacesAndSymbols) {
    const std::string input = " A B . 1 2 - 3 4 ";
    const std::string out = Strutils::getCNPJNumbers(input);
    EXPECT_EQ(out, "AB1234");
}

TEST(StrutilsCNPJ, EmptyStringReturnsEmpty) {
    const std::string input;
    const std::string out = Strutils::getCNPJNumbers(input);
    EXPECT_EQ(out, "");
}
