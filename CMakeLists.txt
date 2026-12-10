cmake_minimum_required(VERSION 3.20)
project(vyom_stream VERSION 0.3.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(CURL REQUIRED)
find_package(nlohmann_json REQUIRED)

add_executable(vyom-stream
    src/main.cpp
    src/config.cpp
    src/telegram.cpp
    src/http_server.cpp
)
target_include_directories(vyom-stream PRIVATE include)
target_link_libraries(vyom-stream PRIVATE CURL::libcurl nlohmann_json::nlohmann_json)
target_compile_options(vyom-stream PRIVATE $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic;-Wconversion>)
if(UNIX)
  target_link_libraries(vyom-stream PRIVATE pthread)
endif()
