cmake_minimum_required(VERSION 3.15)
project(MiniDB CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Collect all sources except main files
file(GLOB_RECURSE ALL_SOURCES "src/*.cpp")
list(REMOVE_ITEM ALL_SOURCES
    "${CMAKE_SOURCE_DIR}/src/main.cpp"
    "${CMAKE_SOURCE_DIR}/src/server_main.cpp"
)

# CLI executable
add_executable(minidb ${ALL_SOURCES} src/main.cpp)
target_include_directories(minidb PRIVATE include lib)
target_link_libraries(minidb stdc++fs readline pthread)

# Server executable
add_executable(minidb-server ${ALL_SOURCES} src/server.cpp src/server_main.cpp)
target_include_directories(minidb-server PRIVATE include lib)
target_link_libraries(minidb-server stdc++fs pthread)