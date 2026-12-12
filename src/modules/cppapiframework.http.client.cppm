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

export module cppapiframework.http.client;

export import cppapiframework.deps.poco;
import cppapiframework.core;

export {
namespace SSLUtils {
inline void initNetwork() {
    Poco::Net::initializeNetwork();
    Poco::Net::initializeSSL();
}

inline void initClient(bool loadDefaultCAs = true) {
    initNetwork();

    auto &conf = CConfig::config();

    const std::string customCaBundle = "CUSTOM_CA_BUNDLE";
    if (auto ca_certificates = conf.at(customCaBundle);
        !ca_certificates.empty()) {
        using namespace Poco;
        using namespace Poco::Net;
        using PrivateKeyPassHandlerPtr = SharedPtr<PrivateKeyPassphraseHandler>;
        using InvalidCertHandlerPtr = SharedPtr<InvalidCertificateHandler>;

        PrivateKeyPassHandlerPtr pConsoleHandler = new KeyConsoleHandler(false);
        InvalidCertHandlerPtr pInvalidCertHandler =
            new ConsoleCertificateHandler(false);
        Context::Ptr pContext =
            new Context(Context::CLIENT_USE, "", "", ca_certificates,
                        Context::VERIFY_RELAXED, 9, loadDefaultCAs,
                        "ALL:!ADH:!LOW:!EXP:!MD5:@STRENGTH");
        SSLManager::instance().initializeClient(pConsoleHandler,
                                                pInvalidCertHandler, pContext);
    }
}
} // namespace SSLUtils

class CHttpPool {
    using inst_t = std::shared_ptr<Poco::Net::HTTPClientSession>;
    using pool_t = BorrowPool<inst_t>;
    using sessionid_t = std::pair<std::string, unsigned int>;

    std::mutex sessionmtx;
    std::unordered_map<sessionid_t, pool_t, primitivepairhash> sessions;

  public:
    auto setupSession(const Poco::URI &uri) -> BorrowedObject<inst_t>;

    static auto default_inst() -> CHttpPool &;

    CHttpPool() = default;
};
}
