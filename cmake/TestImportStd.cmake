include_guard(GLOBAL)

function(test_import_std RESULT)
    set(CMAKE_TRY_COMPILE_TARGET_TYPE EXECUTABLE)

    try_compile(${RESULT}
        SOURCE_FROM_CONTENT test_import_std.cpp [=[
            import std;

            int main() {
                std::vector<int> values{1, 2, 3};
                std::string text{"Hello, world!"};

                return values.size() == 3 && !text.empty()
                    ? 0 : 1;
            }
        ]=]

        CMAKE_FLAGS
            "-DCMAKE_CXX_SCAN_FOR_MODULES:BOOL=ON"

        OUTPUT_VARIABLE TEST_OUTPUT
        NO_CACHE
    )

    set(${RESULT} "${${RESULT}}" PARENT_SCOPE)
    set(${RESULT}_OUTPUT "${TEST_OUTPUT}" PARENT_SCOPE)
endfunction()
