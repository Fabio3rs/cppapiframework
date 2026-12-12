# CPP API Framework

![Build Status](https://github.com/Fabio3rs/cppapiframework/actions/workflows/Test%2C%20Build%20and%20Test-main.yml/badge.svg)
![CodeQL](https://github.com/Fabio3rs/cppapiframework/actions/workflows/codeql.yml/badge.svg)
![License](https://img.shields.io/github/license/Fabio3rs/cppapiframework)
![C++](https://img.shields.io/badge/C%2B%2B-20-blue.svg)

A C++20 framework for building REST APIs with job processing, metrics callbacks, and WebSocket support.

## 🚀 Features

### Web Framework
- **REST API Development**: Built on top of [Pistache](https://github.com/pistacheio/pistache) HTTP library
- **OpenAPI Documentation**: `DocAPI` helpers record request/response examples and export `openapi.json`
- **Input Validation**: Validators for request fields, types, and formats
- **WebSocket Support**: Real-time bidirectional communication
- **HTTP Wrappers**: Simplified request/response handling
- **HTTPS Client Utilities**: Poco HTTP/HTTPS connection pooling and SSL client initialization

### Job Processing System
- **Queueable Jobs**: Asynchronous job processing with serialization support
- **Job Execution**: Worker loop with optional execution in a forked process
- **Metrics Collection**: Job lifecycle callbacks and a console metrics implementation
- **Job Retry Logic**: Automatic retry mechanisms for failed jobs
- **Queue Management**: Named queues and scheduled jobs with in-memory and Redis backends

### Storage & Database
- **MySQL Integration**: Native MySQL C++ Connector support
- **Redis Support**: Caching and job queues via Poco Redis
- **Storage Controllers**: File and data storage abstractions
- **Database Migrations**: Schema management utilities

### Development Tools
- **Code Generation**: Automatic job class generation (`newjob.sh`)
- **Testing Framework**: Google Test integration
- **Code Quality**: Clang-tidy and clang-format support

## ⚠️ Project Status

**Important Notice**: This is a personal project currently under development and is provided without any warranties or guarantees. The framework is experimental and should not be used in production environments without thorough testing and evaluation. Features may change, and compatibility is not guaranteed across versions.

This project serves primarily as a learning exercise and concept exploration for modern C++20 API development patterns.

## 📋 Requirements

### Dependencies
- **Compiler**: C++20 support required; the CI configuration uses Clang 18
- **Build System**: CMake 3.28+ and Ninja 1.11+
- **Libraries**:
  - [Poco C++ Libraries](https://pocoproject.org/) (JSON, Net, NetSSL, Redis, Crypto)
  - [Pistache HTTP](https://github.com/pistacheio/pistache) 
  - [MySQL C++ Connector](https://dev.mysql.com/downloads/connector/cpp/)
  - [Google Test](https://github.com/google/googletest) (for testing)
  - OpenSSL

### System Requirements
- Linux (CI runs on `ubuntu-latest`)
- Redis Server (for Redis-backed caching, queues, and Redis integration tests)
- MySQL Server (optional, for database features)

## 🔧 Installation

### Ubuntu/Debian
```bash
# Install build tools
sudo apt-get update && sudo apt-get install build-essential cmake ninja-build

# Install Clang (recommended)
sudo apt install clang-18 clang-tidy-18 clang-format

# Install Pistache
sudo add-apt-repository ppa:pistache+team/unstable
sudo apt update && sudo apt install libpistache-dev

# Install other dependencies  
sudo apt-get install libpoco-dev libmysqlcppconn-dev libgtest-dev libssl-dev pkg-config
sudo apt-get install redis-server redis-tools  # Required for Redis integration tests
```

### Build from Source
```bash
# Clone the repository
git clone https://github.com/Fabio3rs/cppapiframework.git
cd cppapiframework

# Configure build
mkdir build && cd build
export CC=$(which clang-18)    # Optional: use Clang
export CXX=$(which clang++-18)
cmake .. -G Ninja -DCMAKE_BUILD_TYPE=Debug

# Build
cmake --build . --config Debug --target all -j $(nproc)

# Run tests
ctest -j 20 -C Debug -T test --output-on-failure
```

## 🚦 Quick Start

### Creating a Simple API

```cpp
#include <iostream>

import cppapiframework.http;

void hello(httpwrappers::Req, httpwrappers::Resp response) {
    response.send(httpwrappers::Code::Ok,
                  R"({"message":"Hello, World!"})",
                  httpwrappers::jsonMimeType());
}

int main() {
    webapp::WebApp app;
    app.init(Pistache::Address("127.0.0.1", 8080), 4);
    app.get("/hello", hello);
    app.start([]() {
        std::cout << "Server running on http://127.0.0.1:8080" << std::endl;
    });
}
```

For controller-based routing, implement `CController::register_routes` and
attach the controller with `CPistacheEndpoint::register_controller`.

### Creating Background Jobs

```cpp
#include <chrono>
#include <iostream>
#include <memory>
#include <string>
#include <thread>
#include <utility>
#include <cppapiframework/jobs.inc>

import cppapiframework.jobs;
import cppapiframework.queues;

// Define a job class
class EmailJob : public job::QueueableJob {
    std::string recipient;
    std::string subject;
    std::string body;

public:
    QUEUEABLE_SERIALIZE(recipient, subject, body)

    [[nodiscard]] auto getName() const -> std::string override {
        return getTypeNameByInst(*this);
    }

    void handle() override {
        // Send email logic here
        std::cout << "Sending email to: " << recipient << std::endl;
        std::cout << "Subject: " << subject << std::endl;
        
        // Simulate processing time
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    EmailJob() = default;
    EmailJob(std::string to, std::string subj, std::string content)
        : recipient(std::move(to)), subject(std::move(subj)), body(std::move(content)) {}
};

int main() {
    // Create job handler and worker
    auto handler = std::make_shared<job::JobsHandler>();
    handler->register_job_handler<EmailJob>();
    auto queue = std::make_shared<StdQueue>();
    job::QueueWorker worker(handler, queue);
    
    // Queue some jobs
    worker.push("email_queue", EmailJob("user@example.com", "Welcome!", "Welcome to our service"));
    worker.push("email_queue", EmailJob("admin@example.com", "Alert", "System status update"));
    
    // Process jobs
    while (worker.do_one("email_queue")) {}
    
    return 0;
}
```

### Job Metrics Collection

Use the provided console callback with the worker from the previous example,
before queuing jobs:

```cpp
import cppapiframework.jobs;

// Inside main(), after constructing worker:
worker.setMetricsCallback(std::make_shared<job::SimpleConsoleMetrics>());
```

Custom collectors can derive from `job::WorkerMetricsCallback`.
See [the callback interface](src/modules/cppapiframework.jobs.cppm) and
[its tests](tests/test_worker_metrics.cppm) for the supported events and signatures.

## 🏗️ Architecture

### Modules

Use the static library from your CMake project:

```cmake
set(CMAKE_CXX_STANDARD 23)
add_subdirectory(vendor/cppapiframework)
target_link_libraries(my_api PRIVATE cppapiframework::cppapiframework)
```

The standalone build defaults to C++20. A parent may set C++23 or C++26
before adding the framework. Build the library and its consumers with the
same compiler and language mode so they can share the generated module interfaces.

`import cppapiframework;` exposes the full API. Import domains such as
`cppapiframework.http`, `cppapiframework.jobs`, or
`cppapiframework.database` for narrower access. Public preprocessor macros
are available through `<cppapiframework/jobs.inc>`, `json.inc`, `openapi.inc`,
`logging.inc`, and `result.inc`. The early-return macros in `result.inc`
use GNU statement expressions.

Run `newjob.sh MyJob` and then `scripts/genjoblist.sh` from the application
root. Add the generated job and registry sources to the application's
`CXX_MODULES` file set. Import `app.jobs.registry` to call
`autogen::registerJobs(handler)`. Set `JOB_MODULE_PREFIX` for both scripts
to use an application-specific prefix.

### Design Patterns
- **Controllers**: `CController` subclasses register HTTP routes with `CPistacheEndpoint`
- **Observer Pattern**: Metrics collection via callbacks
- **Template Metaprogramming**: Job serialization system
- **RAII**: Resource management throughout
- **Factory Pattern**: Job creation and handling

## 🧪 Testing

Run the test suite:
```bash
cd build
ctest -j 20 -C Debug -T test --output-on-failure
```

Individual test categories:
```bash
# Run specific tests
./bin/apiframework_test --gtest_filter='InputValidatorTest.*'
./bin/apiframework_test --gtest_filter='TestWorkerMetrics.*'
```

## 📚 Documentation

- **[Metrics System](METRICS.md)**: Comprehensive guide to job metrics collection
- **[Implementation Summary](IMPLEMENTATION_SUMMARY.md)**: Recent feature implementations
- **API Documentation**: `DocAPI` recording macros are enabled when `NDEBUG` is not defined; call `DocAPI::singleton().dump()` to write `openapi.json`

## 🛠️ Development

### Code Generation
Generate new job classes:
```bash
mkdir -p src/jobs
./newjob.sh MyNewJob
```

### Code Style
The project uses enhanced security-focused static analysis tools:
```bash
# Format code
clang-format -i src/modules/*.cppm

# Run enhanced security-focused static analysis
clang-tidy src/modules/*.cppm --checks='-*,cert-*,bugprone-*,clang-analyzer-security*,cppcoreguidelines-*' -- -std=c++20

# Run additional security analysis
cppcheck --enable=all --std=c++20 src/
```

## 🛡️ Security

The repository includes static analysis configuration and CI workflows for security checks:

### Security Scanning Tools
- **[CodeQL](https://codeql.github.com/)**: GitHub's semantic code analysis engine
- **Enhanced clang-tidy**: Security-focused static analysis with cert-*, bugprone-*, and security rules
- **cppcheck**: Additional static analysis for memory safety and undefined behavior
- **Dependabot**: Weekly update checks for GitHub Actions dependencies
- **SBOM Generation**: The security workflow invokes Syft to generate an SBOM and Grype to scan it

### Validation and Database Helpers
- **Input Validation**: Field validators in `InputValidators` and request validation through `WebInputValidator`
- **SQL Helpers**: MySQL string escaping in `CSql` and prepared statements in migration lookup

### Security Policy
For security vulnerabilities, please refer to our [Security Policy](SECURITY.md). **DO NOT** create public issues for security vulnerabilities.

### Security Build Features
The CI workflows pass additional compiler and linker hardening flags explicitly. To use similar flags locally:
```bash
# Security-hardened build
cmake .. -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_CXX_FLAGS="-Wall -Wextra -fstack-protector-strong -D_FORTIFY_SOURCE=3 -fPIE" \
  -DCMAKE_EXE_LINKER_FLAGS="-pie -Wl,-z,relro,-z,now"
```

### Building with Different Compilers
```bash
# GCC
export CC=gcc CXX=g++

# Clang (recommended)
export CC=clang-18 CXX=clang++-18

cmake .. -G Ninja
```

## 🤝 Contributing

1. Fork the repository
2. Create a feature branch: `git checkout -b feature/amazing-feature`
3. Make your changes following the existing code style
4. Add tests for new functionality
5. Ensure all tests pass: `ctest`
6. Commit your changes: `git commit -m 'Add amazing feature'`
7. Push to the branch: `git push origin feature/amazing-feature`
8. Open a Pull Request

### Code Style Guidelines
- Use C++20 features when appropriate
- Follow RAII principles
- Add comprehensive tests for new features
- Document public APIs with Doxygen comments
- Use `clang-format` for consistent formatting

## 📄 License

This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.

## 🙏 Acknowledgments

- [Pistache HTTP Library](https://github.com/pistacheio/pistache)
- [Poco C++ Libraries](https://pocoproject.org/)
- [Google Test Framework](https://github.com/google/googletest)

## 📞 Support

- **Issues**: [GitHub Issues](https://github.com/Fabio3rs/cppapiframework/issues)
- **Discussions**: [GitHub Discussions](https://github.com/Fabio3rs/cppapiframework/discussions)

---

**Note**: This framework is actively developed and some features may be experimental. Please check the issues and documentation for the latest information.
