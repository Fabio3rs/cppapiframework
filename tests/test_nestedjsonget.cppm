#include <gtest/gtest.h>
#include <iterator>
#include <new>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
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
#include <thread>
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




namespace {
std::string_view json = R"json({
            "Tx": {
                "OrgnlTx": {
                    "InitrTxId": "00000000000000000000",
                    "RcptTxId": "12345678900001"
                }
            }
        })json";

std::string_view jsonComArray = R"json({
            "Tx": {
                "SomeThing": [
                    {
                        "OrgnlTx": {
                            "InitrTxId": "00000000000000000000",
                            "RcptTxId": "12345678900000"
                        }
                    },
                    {
                        "OrgnlTx": {
                            "InitrTxId": "1234567891011123456",
                            "RcptTxId": "0000000000000",

                            "thing": [
                                10, 20, 30, 40
                            ]
                        }
                    }
                ]
            }
        })json";
} // namespace

// NOLINTNEXTLINE(hicpp-special-member-functions)
TEST(JsonNestedGetValue, getnested) {
    using parser = Poco::JSON::Parser;
    using pObject_t = Poco::JSON::Object::Ptr;
    using namespace NestedJson;
    auto obj = parser().parse(std::string(json)).extract<pObject_t>();

    auto objCArray =
        parser().parse(std::string(jsonComArray)).extract<pObject_t>();

    EXPECT_EQ(getNestedValue<std::string>(obj, "Tx", "OrgnlTx", "RcptTxId"),
              "12345678900001");

    EXPECT_EQ(getArrObjNestedValue<std::string>(objCArray, "Tx", "SomeThing", 1,
                                                "OrgnlTx", "thing", 1),
              "20");
    EXPECT_EQ(getArrObjNestedValue<std::string>(objCArray, "Tx", "SomeThing", 1,
                                                "OrgnlTx", "thing", 1),
              "20");
    EXPECT_EQ(getArrObjNestedValue<int64_t>(objCArray, "Tx", "SomeThing", 1,
                                            "OrgnlTx", "thing", 1),
              20);
}
