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




namespace {
constexpr std::array DATA_TWO_WS_FRM{'\0', '\x01', 'A', '\0', '\x02', 'A', 'B'};
}

// NOLINTNEXTLINE(hicpp-special-member-functions)
TEST(TestWsInput, TestParseBaseMsg) {
    WebSocketHandler::frame frm;
    auto receiveState =
        frm.receiveData(DATA_TWO_WS_FRM.data(), DATA_TWO_WS_FRM.size());

    EXPECT_EQ(receiveState.first, 3);
    EXPECT_EQ(frm.payload, "A");
    EXPECT_TRUE(receiveState.second);

    const char *bufferit = &(DATA_TWO_WS_FRM[receiveState.first]);

    receiveState =
        frm.receiveData(bufferit, DATA_TWO_WS_FRM.size() - receiveState.first);

    EXPECT_EQ(receiveState.first, 4);
    EXPECT_EQ(frm.payload, "AB");
    EXPECT_TRUE(receiveState.second);
}

// NOLINTNEXTLINE
TEST(TestWsInput, TestHandler) {
    WebSocketHandler handler;

    size_t receivedFrames = 0;

    handler.onMessage = [&](const WebSocketHandler::frame &frame) {
        switch (receivedFrames++) {
        case 0: {
            EXPECT_EQ(frame.payload, "A");
            break;
        }

        case 1: {
            EXPECT_EQ(frame.payload, "AB");
            break;
        }

        default:
            EXPECT_TRUE(false) << receivedFrames;
            break;
        }
    };

    handler.onInput(DATA_TWO_WS_FRM.data(), DATA_TWO_WS_FRM.size(), {});
    EXPECT_EQ(receivedFrames, 2);
}
