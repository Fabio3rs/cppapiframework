set(projectname cppapiframework)

cmake_minimum_required(VERSION 3.28...4.5)
project(${projectname} VERSION 0.1.0 LANGUAGES CXX C)

if ("${CMAKE_CURRENT_SOURCE_DIR}" STREQUAL "${CMAKE_SOURCE_DIR}")
    message(STATUS "Configuring ${projectname} as a standalone project")
    # Quando usado como projeto standalone, ativar testes por padrão
    set(_DEFAULT_PROJECT_BUILD_TESTS ON)
else()
    set(_DEFAULT_PROJECT_BUILD_TESTS OFF)
endif()

# --- Test options: nova e legada (retrocompatibilidade) --------------------
# opção legada para compatibilidade com projetos que ainda usam o nome antigo
option(CompileTestsApiFramework "Legacy: build tests for ${projectname} (deprecated)" OFF)

# opção nomeada pelo projeto, recomendada para controle a partir do CMake superior
# o valor padrão depende se estamos no topo (standalone) ou como subprojeto
option(${projectname}_BUILD_TESTS "Build tests for ${projectname}" ${_DEFAULT_PROJECT_BUILD_TESTS})

# Somente inclua CTest se ainda não estiver definido e se alguma opção de teste for requerida
if(NOT DEFINED BUILD_TESTING)
    if(CompileTestsApiFramework OR ${${projectname}_BUILD_TESTS})
        include(CTest)
    endif()
else()
    # BUILD_TESTING já foi definido pelo projeto superior; nada a fazer
endif()


if(NOT DEFINED CMAKE_CXX_STANDARD OR CMAKE_CXX_STANDARD MATCHES "^(98|11|14|17)$")
    set(CMAKE_CXX_STANDARD 20)
endif()
set(CMAKE_CXX_STANDARD_REQUIRED ON)
option(cppapiframework_TEST_STD_MODULE "Test the bundled std module fallback" OFF)

set(CPACK_PROJECT_NAME ${PROJECT_NAME})
set(CPACK_PROJECT_VERSION ${PROJECT_VERSION})
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

if(NOT DEFINED DISABLE_MANUAL_FIND_PACKAGES)
    if (BUILD_TESTING AND cppapiframework_BUILD_TESTS)
        find_package(GTest REQUIRED)
        include(GoogleTest)
    endif()
    find_package(Git)
    find_package(OpenSSL REQUIRED)
    find_package(PkgConfig)
    find_package(SQLite3)

    if(SQLite3_FOUND)
        include_directories(${SQLite3_INCLUDE_DIRS})
    endif()
endif()

if(NOT DEFINED Poco_LIBRARIES)
    message("Finding poco")
    find_package(Poco REQUIRED COMPONENTS Crypto JSON Net NetSSL Redis)
endif()

if(NOT DEFINED PISTACHE_LIBRARY)
    message("Finding pistache")
    pkg_check_modules(Pistache REQUIRED IMPORTED_TARGET libpistache)
    set(PISTACHE_LIBRARY PkgConfig::Pistache)
endif()

if (NOT DEFINED CURRENT_SHORT_MAIN_GIT_COMMIT)
    execute_process(COMMAND ${GIT_EXECUTABLE} rev-parse --short HEAD
        WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
        RESULTS_VARIABLE GIT_REV_PARSE_SHORT_HEAD_RES
        OUTPUT_VARIABLE CURRENT_SHORT_MAIN_GIT_COMMIT_TMP
        OUTPUT_STRIP_TRAILING_WHITESPACE)
    message("Commit short ${CURRENT_SHORT_MAIN_GIT_COMMIT}")
    set(CURRENT_SHORT_MAIN_GIT_COMMIT ${CURRENT_SHORT_MAIN_GIT_COMMIT_TMP}
        CACHE STRING "CURRENT_SHORT_MAIN_GIT_COMMIT")
endif()

if (NOT DEFINED CURRENT_FULL_MAIN_GIT_COMMIT)
    execute_process(COMMAND ${GIT_EXECUTABLE} rev-parse HEAD
        WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
        RESULTS_VARIABLE GIT_REV_PARSE_FULL_HEAD_RES
        OUTPUT_VARIABLE CURRENT_FULL_MAIN_GIT_COMMIT_TMP
        OUTPUT_STRIP_TRAILING_WHITESPACE)
    message("Commit full ${CURRENT_FULL_MAIN_GIT_COMMIT}")
    set(CURRENT_FULL_MAIN_GIT_COMMIT ${CURRENT_FULL_MAIN_GIT_COMMIT_TMP}
        CACHE STRING "CURRENT_FULL_MAIN_GIT_COMMIT")
endif()

if (NOT DEFINED CURRENT_JOB_VERSION)
    set(CURRENT_JOB_VERSION "@${CURRENT_SHORT_MAIN_GIT_COMMIT}" CACHE STRING "CURRENT_JOB_VERSION")
endif()

set(framework_interfaces
    src/modules/cppapiframework.cache.cppm
    src/modules/cppapiframework.core.cppm
    src/modules/cppapiframework.cppm
    src/modules/cppapiframework.database.cppm
    src/modules/cppapiframework.deps.mysql.cppm
    src/modules/cppapiframework.deps.pistache.cppm
    src/modules/cppapiframework.deps.poco.cppm
    src/modules/cppapiframework.http.client.cppm
    src/modules/cppapiframework.http.cppm
    src/modules/cppapiframework.http.storage.cppm
    src/modules/cppapiframework.jobs.cppm
    src/modules/cppapiframework.json.cppm
    src/modules/cppapiframework.logging.cppm
    src/modules/cppapiframework.mail.cppm
    src/modules/cppapiframework.openapi.cppm
    src/modules/cppapiframework.queues.cppm
    src/modules/cppapiframework.redis.cppm
    src/modules/cppapiframework.storage.cppm
    src/modules/cppapiframework.strformat.cppm
    src/modules/cppapiframework.strings.cppm
    src/modules/cppapiframework.validation.cppm
    src/modules/cppapiframework.websocket.cppm
)
set(framework_implementations
    src/modules/cppapiframework.cache-cache.impl.cppm
    src/modules/cppapiframework.core-boot.impl.cppm
    src/modules/cppapiframework.core-c_config.impl.cppm
    src/modules/cppapiframework.core-process_helper.impl.cppm
    src/modules/cppapiframework.database-c_sql.impl.cppm
    src/modules/cppapiframework.database-db_migrate.impl.cppm
    src/modules/cppapiframework.database-migration.impl.cppm
    src/modules/cppapiframework.http-c_controller.impl.cppm
    src/modules/cppapiframework.http-c_pistache_endpoint.impl.cppm
    src/modules/cppapiframework.http-httpwrappers.impl.cppm
    src/modules/cppapiframework.http-json_response.impl.cppm
    src/modules/cppapiframework.http-last_modified.impl.cppm
    src/modules/cppapiframework.http-time_handler.impl.cppm
    src/modules/cppapiframework.http-web_app.impl.cppm
    src/modules/cppapiframework.http-web_input_validator.impl.cppm
    src/modules/cppapiframework.http.client-c_http_pool.impl.cppm
    src/modules/cppapiframework.http.storage-c_storage_controller.impl.cppm
    src/modules/cppapiframework.jobs-jobs_handler.impl.cppm
    src/modules/cppapiframework.jobs-queue_worker.impl.cppm
    src/modules/cppapiframework.jobs-queueable_job.impl.cppm
    src/modules/cppapiframework.jobs-simple_console_metrics.impl.cppm
    src/modules/cppapiframework.jobs-worker_metrics_callback.impl.cppm
    src/modules/cppapiframework.json-struct_parser.impl.cppm
    src/modules/cppapiframework.logging-c_log.impl.cppm
    src/modules/cppapiframework.openapi-docapi.impl.cppm
    src/modules/cppapiframework.queues-generic_queue.impl.cppm
    src/modules/cppapiframework.queues-redis_queue.impl.cppm
    src/modules/cppapiframework.queues-std_queue.impl.cppm
    src/modules/cppapiframework.redis-redis_service.impl.cppm
    src/modules/cppapiframework.storage-storage.impl.cppm
    src/modules/cppapiframework.validation-input_validators.impl.cppm
    src/modules/cppapiframework.validation-validator.impl.cppm
    src/modules/cppapiframework.websocket-handshake_web_socket.impl.cppm
    src/modules/cppapiframework.websocket-router_handler.impl.cppm
    src/modules/cppapiframework.websocket-web_socket_handler.impl.cppm
)
if(SQLite3_FOUND)
    list(APPEND framework_interfaces src/modules/cppapiframework.database.sqlite.cppm)
    list(APPEND framework_implementations src/modules/cppapiframework.database.sqlite-sqlite3raii.impl.cppm)
endif()

add_library(cppapiframework STATIC)
add_library(cppapiframework::cppapiframework ALIAS cppapiframework)
target_compile_features(cppapiframework PUBLIC cxx_std_20)
target_include_directories(cppapiframework PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
set_source_files_properties(${framework_implementations} PROPERTIES LANGUAGE CXX)
target_sources(cppapiframework
    PUBLIC FILE_SET CXX_MODULES FILES ${framework_interfaces}
    PRIVATE ${framework_implementations})
if(SQLite3_FOUND)
    target_compile_definitions(cppapiframework PRIVATE CPPAPIFRAMEWORK_HAS_SQLITE)
endif()

add_compile_definitions("CUR_JOB_FRAMEWORK_VERSION=\"${CURRENT_JOB_VERSION}\"")
add_compile_definitions("FULL_COMMIT_HASH=\"${CURRENT_FULL_MAIN_GIT_COMMIT}\"")
target_compile_definitions(${projectname} PRIVATE "PROJECT_NAME=\"cppapiframework\"")

# Compiler-specific compile flags
if (NOT DEFINED USING_COMPILER_FLAGS)
    add_compile_definitions(_FORTIFY_SOURCE=3)

    if (${CMAKE_CXX_COMPILER_ID} STREQUAL "GNU")
        message(STATUS "Setting G++ flags")
        # G++
        target_compile_options(${projectname} PRIVATE -Wall -Wextra -Wformat-security -Wconversion -Wsign-conversion  -Wno-gnu -Wno-gnu-statement-expression)
    elseif(${CMAKE_CXX_COMPILER_ID} STREQUAL "MSVC")
        message(STATUS "Setting MSVC flags")
        # MSVC
        target_compile_options(${projectname} PRIVATE /EHsc /W2 /c)
    elseif(${CMAKE_CXX_COMPILER_ID} STREQUAL "Clang")
        message(STATUS "Setting Clang flags")
        set(USING_COMPILER_FLAGS -Weverything  -Wno-unused-macros -Wno-unsafe-buffer-usage -Wno-disabled-macro-expansion -Wpedantic -Wno-padded -Wno-constant-conversion -Wno-c++98-compat -Wno-padded -Wno-date-time -Wno-c++98-compat-pedantic -Wno-exit-time-destructors -Wno-global-constructors -Wno-gnu -Wno-gnu-statement-expression)
        target_compile_options(${PROJECT_NAME} PRIVATE ${USING_COMPILER_FLAGS})
        # Clang-tidy
        if ("${CMAKE_BUILD_TYPE}" STREQUAL "Debug")
            message(STATUS "Setting clang-tidy flags")
            #set(CMAKE_CXX_CLANG_TIDY "clang-tidy;-header-filter=${CMAKE_CURRENT_SOURCE_DIR}/src;--warnings-as-errors=\"*\";-extra-arg=-std=gnu++20;-extra-arg=-Wno-gnu;-export-fixes=clang-tidy-sugested-fixes.txt")
        endif()
    endif()
endif()

# target_precompile_headers(${projectname} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src/projstdafx.hpp")

# verifica se o poco foi encontrado e faz o link com a lib
if(Poco_FOUND)
    message("-- Lib Poco encontrada!")
    target_link_libraries(${projectname} PUBLIC ${Poco_LIBRARIES})
else()
    message(FATAL_ERROR "-- Biblioteca poco não encontrada")
endif(Poco_FOUND)

if(DEFINED PISTACHE_LIBRARY OR Pistache_FOUND)
    message("-- Pistache encontrado!")
    target_link_libraries(${projectname} PUBLIC ${PISTACHE_LIBRARY})
else()
    message(FATAL_ERROR "-- Pistache is not found in your system.")
endif()

if(NOT DEFINED MYSQLCPPCONN_LIBRARY)
    set(MYSQLCPPCONN_LIBRARY mysqlcppconn)
endif()

target_link_libraries(${projectname} PUBLIC ${MYSQLCPPCONN_LIBRARY} ${SQLite3_LIBRARIES})



if(cppapiframework_TEST_STD_MODULE)
    if(NOT PROJECT_IS_TOP_LEVEL OR CMAKE_VERSION VERSION_LESS 4.5
       OR NOT CMAKE_CXX_COMPILER_ID STREQUAL "Clang"
       OR NOT BUILD_TESTING OR NOT cppapiframework_BUILD_TESTS)
        message(FATAL_ERROR "std fallback tests require standalone tests with Clang and CMake 4.5+")
    endif()
    add_library(std_module INTERFACE)
    add_library(std::module ALIAS std_module)
    target_compile_features(std_module INTERFACE cxx_std_20)
    configure_file(cmake/std.cppm "${CMAKE_CURRENT_BINARY_DIR}/std_modules/std.cppm" COPYONLY)
    file(CONFIGURE
        OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/std_modules/libstdc++.modules.json"
        CONTENT [=[
{
    "version": 1,
    "revision": 1,
    "modules": [
        {
            "logical-name": "std",
            "source-path": "std.cppm",
            "is-interface": true,
            "is-std-library": true,
            "local-arguments": {
                "vendor": {
                    "compile-options": ["-Wno-reserved-module-identifier"]
                }
            }
        }
    ]
}
]=]
    )
    set(CMAKE_CXX_STDLIB_MODULES_JSON
        "${CMAKE_CURRENT_BINARY_DIR}/std_modules/libstdc++.modules.json"
    )
    set(CMAKE_CXX_COMPILER_IMPORT_STD_ERROR_MESSAGE "")

    # The manifest builds a BMI only. Link the module initializer separately.
    add_library(std_module_initializer STATIC cmake/std.cppm)
    set_target_properties(std_module_initializer PROPERTIES
        CXX_SCAN_FOR_MODULES OFF
        CXX_MODULE_STD OFF
        POSITION_INDEPENDENT_CODE ON
    )
    target_compile_features(std_module_initializer PRIVATE cxx_std_20)
    target_compile_options(std_module_initializer PRIVATE
        "SHELL:-x c++"
        -stdlib=libstdc++
        -Wno-reserved-module-identifier
    )
    if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
        # Match the large-file ABI used by the framework's Poco dependencies.
        target_compile_definitions(std_module_initializer PRIVATE _FILE_OFFSET_BITS=64)
        target_compile_options(std_module INTERFACE -D_FILE_OFFSET_BITS=64)
    endif()
    target_link_libraries(std_module INTERFACE std_module_initializer)

    target_compile_options(std_module INTERFACE -stdlib=libstdc++)
    target_link_options(std_module INTERFACE -stdlib=libstdc++)
endif()

if (BUILD_TESTING AND cppapiframework_BUILD_TESTS)
    message("-- Compilando testes para ${projectname}")
    add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/tests)
endif()

