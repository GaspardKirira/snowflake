cmake_minimum_required(VERSION 3.20)
project(snowflake LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(snowflake INTERFACE)
add_library(snowflake::snowflake ALIAS snowflake)

target_include_directories(snowflake INTERFACE
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
)

if (MSVC)
  target_compile_options(snowflake INTERFACE /W4 /permissive-)
else()
  target_compile_options(snowflake INTERFACE -Wall -Wextra -Wpedantic)
endif()

include(CTest)
enable_testing()

add_executable(snowflake_basic_test tests/test_basic.cpp)
target_link_libraries(snowflake_basic_test PRIVATE snowflake::snowflake)
add_test(NAME snowflake.basic COMMAND snowflake_basic_test)
