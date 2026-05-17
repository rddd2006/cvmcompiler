# Prefer system-installed GTest (e.g. libgtest-dev on Ubuntu/WSL).
# Falls back to FetchContent if the package isn't found.
find_package(GTest QUIET)

if(NOT GTest_FOUND)
    message(STATUS "System GTest not found — falling back to FetchContent")
    include(FetchContent)
    FetchContent_Declare(
        googletest
        URL      https://github.com/google/googletest/archive/v1.14.0.zip
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    )
    set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)
else()
    message(STATUS "Using system GTest ${GTest_VERSION}")
endif()

add_executable(cvm_tests
    test_bytecode.cpp
    test_lexer.cpp
    test_parser.cpp
    test_compiler.cpp
    test_vm.cpp
    test_integration.cpp
)

target_link_libraries(cvm_tests
    PRIVATE
        cvm_lexer
        cvm_ast
        cvm_parser
        cvm_compiler
        cvm_bytecode
        cvm_vm
        GTest::gtest_main
)

target_include_directories(cvm_tests PRIVATE ${CMAKE_SOURCE_DIR}/include)

include(GoogleTest)
gtest_discover_tests(cvm_tests)
