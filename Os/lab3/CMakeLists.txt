cmake_minimum_required(VERSION 3.14)
project(marker_lab CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(MSVC)
  add_compile_options(/utf-8)  
endif()

add_executable(lab main.cpp marker.cpp)

include(FetchContent)
FetchContent_Declare(
  googletest
  URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

enable_testing()
add_executable(lab_tests tests.cpp marker.cpp)
target_link_libraries(lab_tests GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(lab_tests)