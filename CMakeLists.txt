cmake_minimum_required(VERSION 3.20)
project(SIOMS VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(SIOMS_BUILD_TESTS "Build GoogleTest unit tests" ON)
option(SIOMS_BUILD_BENCHMARKS "Build performance and stress benchmarks" ON)
option(SIOMS_ENABLE_COVERAGE "Enable gcov coverage instrumentation (MinGW/GCC)" OFF)
option(SIOMS_ENABLE_ASAN "Enable AddressSanitizer if supported" OFF)

# Strict warning flags
add_library(sioms_warnings INTERFACE)
if(MSVC)
    target_compile_options(sioms_warnings INTERFACE /W4 /permissive- /EHsc)
    target_compile_definitions(sioms_warnings INTERFACE _CRT_SECURE_NO_WARNINGS NOMINMAX WIN32_LEAN_AND_MEAN)
else()
    target_compile_options(sioms_warnings INTERFACE -Wall -Wextra -Wpedantic -Wshadow -Wconversion)
    if(WIN32)
        target_compile_definitions(sioms_warnings INTERFACE NOMINMAX WIN32_LEAN_AND_MEAN)
        if(MINGW)
            target_link_options(sioms_warnings INTERFACE -static)
        endif()
    endif()
    if(SIOMS_ENABLE_COVERAGE)
        target_compile_options(sioms_warnings INTERFACE --coverage -O0 -g)
        target_link_options(sioms_warnings INTERFACE --coverage)
    endif()
    if(SIOMS_ENABLE_ASAN)
        target_compile_options(sioms_warnings INTERFACE -fsanitize=address -fno-omit-frame-pointer)
        target_link_options(sioms_warnings INTERFACE -fsanitize=address)
    endif()
endif()

# Core library (will hold domain, repository, service, ui, util)
file(GLOB_RECURSE SIOMS_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/domain/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/repository/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/service/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ui/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/util/*.cpp"
)

add_library(sioms_core STATIC ${SIOMS_SOURCES})
target_include_directories(sioms_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_link_libraries(sioms_core PUBLIC sioms_warnings)

# Ensure at least one translation unit exists during Phase 0 skeleton
if(NOT SIOMS_SOURCES)
    target_sources(sioms_core PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src/core_placeholder.cpp")
endif()

# Main console executable
add_executable(sioms "${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp")
target_link_libraries(sioms PRIVATE sioms_core sioms_warnings)

# Tests via GoogleTest FetchContent
if(SIOMS_BUILD_TESTS)
    include(CTest)
    enable_testing()
    include(FetchContent)
    if(NOT DEFINED FETCHCONTENT_SOURCE_DIR_GOOGLETEST AND
       EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/build/mingw-debug/_deps/googletest-src/CMakeLists.txt")
        set(FETCHCONTENT_SOURCE_DIR_GOOGLETEST
            "${CMAKE_CURRENT_SOURCE_DIR}/build/mingw-debug/_deps/googletest-src"
            CACHE PATH "Cached GoogleTest source")
    endif()
    FetchContent_Declare(
        googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG v1.15.2
    )
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)

    file(GLOB_RECURSE SIOMS_TEST_SOURCES CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/*.cpp"
    )
    if(SIOMS_TEST_SOURCES)
        add_executable(sioms_tests ${SIOMS_TEST_SOURCES})
        target_link_libraries(sioms_tests PRIVATE sioms_core sioms_warnings GTest::gtest_main)
        include(GoogleTest)
        gtest_discover_tests(sioms_tests)
    endif()
endif()

# Benchmarks & Stress Executables
if(SIOMS_BUILD_BENCHMARKS)
    add_executable(sioms_benchmark "${CMAKE_CURRENT_SOURCE_DIR}/benchmarks/sioms_benchmark.cpp")
    target_link_libraries(sioms_benchmark PRIVATE sioms_core sioms_warnings)

    add_executable(sioms_stress "${CMAKE_CURRENT_SOURCE_DIR}/benchmarks/sioms_stress.cpp")
    target_link_libraries(sioms_stress PRIVATE sioms_core sioms_warnings)
endif()
