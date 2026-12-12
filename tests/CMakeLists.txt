include(GoogleTest)

# The allocation-counting tests stay out of this target until the global
# operator new/delete replacements are migrated.
set(test_sources
    Json2StructTest.impl.cppm
    test_ExceptUnwindExec.cppm
    test_borrowpool.cppm
    test_cacheutils.cppm
    test_csql.cppm
    test_httpwrappers.cppm
    test_inputvalidators.cppm
    test_jobs.cppm
    test_nestedjsonget.cppm
    test_redisqueue.cppm
    test_redisservice.cppm
    test_result.cppm
    test_strformat.cppm
    test_strutils.cppm
    test_strutils_cnpj.cppm
    test_worker_metrics.cppm
    test_wsinput.cppm
)
set_source_files_properties(${test_sources} PROPERTIES LANGUAGE CXX)
add_executable(apiframework_test ${test_sources})
target_sources(apiframework_test PRIVATE FILE_SET CXX_MODULES FILES
    cppapiframework.tests.json_fixture.cppm)
target_link_libraries(apiframework_test PRIVATE GTest::GTest GTest::Main cppapiframework::cppapiframework)
gtest_discover_tests(apiframework_test PROPERTIES
    ENVIRONMENT "LLVM_PROFILE_FILE=apiframework_test-%p.profraw")

if(cppapiframework_TEST_STD_MODULE)
    target_compile_definitions(apiframework_test PRIVATE CPPAPIFRAMEWORK_TEST_STD_MODULE)
    target_link_libraries(apiframework_test PRIVATE std::module)
    set_source_files_properties(std_module/inventory.cppm std_module/headers_first.cppm
        std_module/import_first.cppm PROPERTIES LANGUAGE CXX)
    add_executable(std_module_inventory std_module/inventory.cppm)
    target_link_libraries(std_module_inventory PRIVATE std::module)
    add_test(NAME std_module_inventory COMMAND std_module_inventory)
    add_executable(std_module_coexistence std_module/headers_first.cppm std_module/import_first.cppm)
    target_link_libraries(std_module_coexistence PRIVATE std::module ${Poco_LIBRARIES})
    add_test(NAME std_module_coexistence COMMAND std_module_coexistence)
endif()
