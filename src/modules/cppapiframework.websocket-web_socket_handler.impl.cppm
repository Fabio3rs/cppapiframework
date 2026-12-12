module;

#include <Poco/Base64Encoder.h>
#include <Poco/Crypto/DigestEngine.h>
#include <Poco/Dynamic/Var.h>
#include <Poco/Dynamic/VarHolder.h>
#include <Poco/HMACEngine.h>
#include <Poco/JSON/Array.h>
#include <Poco/JSON/JSON.h>
#include <Poco/JSON/Object.h>
#include <Poco/JSON/ParseHandler.h>
#include <Poco/JSON/Parser.h>
#include <Poco/Net/ConsoleCertificateHandler.h>
#include <Poco/Net/HTMLForm.h>
#include <Poco/Net/HTTPClientSession.h>
#include <Poco/Net/HTTPRequest.h>
#include <Poco/Net/HTTPRequestHandler.h>
#include <Poco/Net/HTTPResponse.h>
#include <Poco/Net/HTTPSClientSession.h>
#include <Poco/Net/KeyConsoleHandler.h>
#include <Poco/Net/MailMessage.h>
#include <Poco/Net/Net.h>
#include <Poco/Net/NetSSL.h>
#include <Poco/Net/SSLManager.h>
#include <Poco/Nullable.h>
#include <Poco/ObjectPool.h>
#include <Poco/Redis/Client.h>
#include <Poco/Redis/Command.h>
#include <Poco/Redis/Redis.h>
#include <Poco/Redis/Type.h>
#include <Poco/SHA1Engine.h>
#include <Poco/StreamCopier.h>
#include <Poco/URI.h>
#include <Poco/UUID.h>
#include <Poco/UUIDGenerator.h>
#include <algorithm>
#include <array>
#include <atomic>
#include <bitset>
#include <cctype>
#include <charconv>
#include <chrono>
#include <condition_variable>
#include <cppconn/driver.h>
#include <cppconn/exception.h>
#include <cppconn/prepared_statement.h>
#include <cppconn/resultset.h>
#include <cppconn/statement.h>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <deque>
#include <exception>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iomanip>
#include <ios>
#include <iostream>
#include <iterator>
#include <limits>
#include <map>
#include <memory>
#include <mutex>
#include <mysql_connection.h>
#include <mysql_driver.h>
#include <optional>
#include <ostream>
#include <pistache/endpoint.h>
#include <pistache/http.h>
#include <pistache/net.h>
#include <pistache/peer.h>
#include <pistache/router.h>
#include <queue>
#include <random>
#include <ranges>
#include <regex>
#include <sstream>
#include <stack>
#include <stdexcept>
#include <string>
#include <string_view>
#include <thread>
#include <tuple>
#include <type_traits>
#include <unistd.h>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <variant>
#include <vector>
#include <version>

module cppapiframework.websocket;


/*
 * @brief Test/dev code for websockets with pistache rest websever
 */


// NOLINTNEXTLINE
auto WebSocketHandler::frame::receiveData(const char *buffer, size_t lenraw)
    -> std::pair<size_t, bool> {
    const auto *bytesRaw = reinterpret_cast<const uint8_t *>(buffer);
    size_t inBufferOffset = 0;

    bool done = false;

    while (inBufferOffset < lenraw && !done) {
        switch (readingState) {
        case 0:
            flags = bytesRaw[inBufferOffset++];
            ++readingState;
            break;

        case 1:
            lenByte = bytesRaw[inBufferOffset++];
            useMask = (lenByte & 0x80) != 0; // NOLINT
            size = lenByte & 0x7F;           // NOLINT
            ++readingState;
            bufferPos = 0;
            break;

        case 2:
            if (size == 126 || size == 127) {
                bufferTmp[bufferPos++] = buffer[inBufferOffset++];

                if (bufferPos == 8 && size == 127) {
                    size = be64toh(
                        *reinterpret_cast<uint64_t *>(bufferTmp.data()));
                    ++readingState;
                    bufferPos = 0;
                } else if (bufferPos == 2 && size == 126) {
                    size = be16toh(
                        *reinterpret_cast<uint16_t *>(bufferTmp.data()));
                    ++readingState;
                    bufferPos = 0;
                }
            } else {
                ++readingState;
                bufferPos = 0;
            }
            break;

        case 3:
            if (useMask) {
                bufferTmp[bufferPos++] = buffer[inBufferOffset++];

                if (bufferPos == 4) {
                    std::copy_n(bufferTmp.begin(), 4, mask.begin());
                    ++readingState;
                    bufferPos = 0;
                }
            } else {
                ++readingState;
            }
            break;
        case 4:
            payload.resize(size);
            ++readingState;
            bufferPos = 0;
            break;

        default:
            assert(size == payload.size()); // NOLINT
            assert(bufferPos < payload.size()); // NOLINT
            payload[bufferPos++] = buffer[inBufferOffset++];

            if (bufferPos == size) {
                done = true;
            }
            break;
        }
    }

    if (!done) {
        return {inBufferOffset, false};
    }

    readingState = 0;
    bufferPos = 0;

    if (useMask) {
        for (size_t i = 0; i < payload.size(); i++) {
            // NOLINTNEXTLINE
            payload[i] ^= mask[i % 4];
        }
    }

    return {inBufferOffset, true};
}

void WebSocketHandler::onInput(
    const char *buffer, size_t lenraw,
    const std::shared_ptr<Pistache::Tcp::Peer> &inpeer) {

    size_t inBufferOffset = 0;

    do {
        bool done = false;
        const char *bufferit = buffer + inBufferOffset;
        size_t currentLen = lenraw - inBufferOffset;

        std::tie(inBufferOffset, done) =
            frameInst.receiveData(bufferit, currentLen);

        if (!done) {
            return;
        }

        frameInst.peer = &inpeer;

        if (onMessage) {
            onMessage(frameInst);
        }

        frameInst.flags = 0;
        frameInst.lenByte = 0;
    } while (inBufferOffset < lenraw);
}
