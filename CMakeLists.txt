# Real-time chat in C - main CMake file
#
#   cmake -S . -B build          configure
#   cmake --build build          compile
#   ctest --test-dir build       run the tests

cmake_minimum_required(VERSION 3.16)

# C for the program, C++ (CXX) for the GoogleTest tests
project(RealtimeChat VERSION 2.0 LANGUAGES C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

# Debug by default, so we can use the debugger
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug)
endif()

# Show all warnings for our C code
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Wall -Wextra")

# Optional: AddressSanitizer + UndefinedBehaviorSanitizer (dynamic analysis)
#   cmake -S . -B build -DENABLE_SANITIZERS=ON
option(ENABLE_SANITIZERS "Build with AddressSanitizer and UBSan" OFF)
if(ENABLE_SANITIZERS)
    message(STATUS "Sanitizers enabled")
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -g3 -fno-omit-frame-pointer -fsanitize=address,undefined")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fsanitize=address,undefined")
    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -fsanitize=address,undefined")
endif()

# Optional: cppcheck while compiling (static analysis)
#   cmake -S . -B build -DENABLE_CPPCHECK=ON
option(ENABLE_CPPCHECK "Run cppcheck on every C file while building" OFF)
if(ENABLE_CPPCHECK)
    find_program(CPPCHECK_PROGRAM NAMES cppcheck)
    if(NOT CPPCHECK_PROGRAM)
        message(FATAL_ERROR "cppcheck not found (install it: brew/apt install cppcheck)")
    endif()
    message(STATUS "cppcheck found: ${CPPCHECK_PROGRAM}")
    set(CMAKE_C_CPPCHECK "${CPPCHECK_PROGRAM}"
        --enable=warning,performance,portability
        --error-exitcode=1 --force --quiet --inline-suppr)
endif()

add_subdirectory(src)

enable_testing()
add_subdirectory(tests)
