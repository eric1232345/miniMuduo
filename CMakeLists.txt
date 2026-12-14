cmake_minimum_required(VERSION 3.16)

project(
    miniMuduo
    VERSION 0.1.0
    LANGUAGES CXX
)

# Configure the C++ standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Generate compilation database for development tools
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Enable compiler warnings
add_compile_options(-Wall -Wextra -Wpedantic)

# Build the hello example
add_executable(
    hello
    examples/hello.cpp
)

# Build the TCP server example
add_executable(
    tcp_server
    examples/tcp_server.cpp
)

# Build the TCP client example
add_executable(
    tcp_client
    examples/tcp_client.cpp
)

add_executable(nonblocking_server examples/nonblocking_server.cpp)

find_package(Threads REQUIRED)
target_link_libraries(nonblocking_server PRIVATE Threads::Threads)

# Build the select-based server
add_executable(
    select_server
    examples/select_server.cpp
)

# Build the poll-based server
add_executable(
    poll_server
    examples/poll_server.cpp
)

# Build the epoll-based server
add_executable(
    epoll_server
    examples/epoll_server.cpp
)