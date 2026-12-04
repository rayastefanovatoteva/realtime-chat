# Unit tests with GoogleTest (written in C++, testing our C code)

# Use GoogleTest if it is installed (conda, vcpkg, apt, brew...),
# otherwise download it once from GitHub.
find_package(GTest QUIET)
if(NOT GTest_FOUND)
    message(STATUS "GoogleTest not installed, downloading it")
    include(FetchContent)
    FetchContent_Declare(googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG v1.15.2
        GIT_SHALLOW TRUE)
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)
endif()

include(GoogleTest)

add_executable(unit_tests test_common.cpp)

target_link_libraries(unit_tests PRIVATE common GTest::gtest_main)

# Registers every TEST() with CTest
gtest_discover_tests(unit_tests)

# End-to-end test: a real server and client chatting (needs bash)
find_program(BASH_PROGRAM bash)
if(BASH_PROGRAM)
    add_test(NAME integration_test
        COMMAND ${BASH_PROGRAM} ${CMAKE_CURRENT_SOURCE_DIR}/integration_test.sh
                $<TARGET_FILE:server> $<TARGET_FILE:client> $<TARGET_FILE:adduser>)
    set_tests_properties(integration_test PROPERTIES TIMEOUT 60)
endif()
