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

module cppapiframework.jobs;

import cppapiframework.core;

auto job::JobsHandler::default_instance() -> std::shared_ptr<JobsHandler> {
    static std::shared_ptr<JobsHandler> instance(
        std::make_shared<JobsHandler>());
    return instance;
}

auto job::JobsHandler::handle(const std::shared_ptr<QueueableJob> &newjob,
                              std::ostream &outstream, std::ostream &errstream)
    -> jobStatus {
    jobStatus result = noerror;
    ScopedStreamRedirect red(std::cout, outstream);
    ScopedStreamRedirect redcerr(std::cerr, errstream);

    try {
        newjob->handle();
    } catch (const Poco::Exception &e) {
        std::cerr << __FILE__ << "@" << __LINE__
                  << ": Job exception: " << e.what() << "; " << e.displayText()
                  << '\n';
        result = errexcept;
    } catch (const std::exception &e) {
        std::cerr << __FILE__ << "@" << __LINE__
                  << ": Job exception: " << e.what() << '\n';
        result = errexcept;
    }

    std::cout.flush();
    std::cerr.flush();
    return result;
}

static auto putLogInDataMap(std::fstream &joblog, const std::string &key,
                            job::JobsHandler::datamap_t &datamap) {
    std::string line;
    std::string fullstrlog;
    joblog.seekg(0, std::ios::end);

    std::streampos printsize = joblog.tellg();
    fullstrlog.reserve((printsize > 0 ? static_cast<size_t>(printsize) : 0) +
                       8);
    joblog.seekg(0, std::ios::beg);

    while (std::getline(joblog, line)) {
        std::cout << "JOB LINE " << line << std::endl;
        fullstrlog += line;
        fullstrlog += "\n";
    }

    datamap[key] = fullstrlog;
}

void job::JobsHandler::saveJobLog(std::fstream &outstream,
                                  std::fstream &errstream, datamap_t &datamap) {
    try {
        putLogInDataMap(errstream, "JobStderr", datamap);
    } catch (const std::exception &e) {
        std::cerr << e.what() << '\n';
        datamap["LastException"] = e.what();
    }

    try {
        putLogInDataMap(outstream, "JobStdout", datamap);
    } catch (const std::exception &e) {
        std::cerr << e.what() << '\n';
        datamap["LastException"] = e.what();
    }
}

job::JobsHandler::~JobsHandler() = default;
