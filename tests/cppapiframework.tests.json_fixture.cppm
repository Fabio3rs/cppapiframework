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

export module cppapiframework.tests.json_fixture;
import cppapiframework;


export {


namespace Json2StructTest {


struct AnotherStruct {
    std::string name;
    std::string lastname;
};

struct TestJs {
    std::string val;
    std::string anotherval;

    std::vector<std::string> dataarr;

    int64_t intvalue;

    AnotherStruct userdata;

    std::vector<AnotherStruct> otherUsers;

    std::unordered_map<std::string, AnotherStruct> multikeyvalue;

    bool algumacoisa{};
};

struct Helper {

static auto makeParserForTestJs(TestJs &) -> Poco::SharedPtr<JSONStructParser::StructParser>;

};

}

}
