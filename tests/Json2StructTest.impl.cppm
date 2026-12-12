module;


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

module cppapiframework.tests.json_fixture;
import cppapiframework;




namespace JSONStructParser {
MAKE_DISABLE_SET_STRUCT(Json2StructTest::AnotherStruct);
MAKE_START_OBJECT_SPECIALIZATION(Json2StructTest::AnotherStruct);
// NOLINTNEXTLINE
MAKE_FIELD_LIST_JS(Json2StructTest::AnotherStruct, name, lastname);
// NOLINTNEXTLINE
MAKE_FIELD_LIST_JS(Json2StructTest::TestJs, anotherval, val, dataarr, intvalue, userdata,
                   otherUsers, algumacoisa, multikeyvalue);
} // namespace JSONStructParser

auto Json2StructTest::Helper::makeParserForTestJs(TestJs &data)
    -> Poco::SharedPtr<JSONStructParser::StructParser> {
    return new JSONStructParser::StructParser(
        std::make_unique<JSONStructParser::TemplateStructFiller<TestJs>>(data));
}
