cmake_minimum_required(VERSION 3.20)
project(exchange LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(POLICY CMP0167)
    cmake_policy(SET CMP0167 NEW)
endif()

if(APPLE)
    foreach(_prefix IN ITEMS /opt/homebrew /usr/local)
        if(EXISTS "${_prefix}")
            list(APPEND CMAKE_PREFIX_PATH "${_prefix}")
        endif()
    endforeach()
endif()

find_package(Boost REQUIRED)
find_package(Threads REQUIRED)

if(TARGET Boost::headers)
    set(EXCHANGE_BOOST_HEADERS Boost::headers)
elseif(TARGET Boost::boost)
    set(EXCHANGE_BOOST_HEADERS Boost::boost)
else()
    add_library(exchange_boost_headers INTERFACE)
    target_include_directories(exchange_boost_headers INTERFACE ${Boost_INCLUDE_DIRS})
    set(EXCHANGE_BOOST_HEADERS exchange_boost_headers)
endif()

add_library(exchange_common INTERFACE)
target_sources(exchange_common INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include/protocol.hpp)
target_include_directories(exchange_common INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(exchange_common INTERFACE ${EXCHANGE_BOOST_HEADERS} Threads::Threads)

if(NOT MSVC)
    target_compile_options(exchange_common INTERFACE
        -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wold-style-cast)
endif()

add_executable(server source/server.cpp)
target_link_libraries(server PRIVATE exchange_common)

add_executable(client source/client.cpp)
target_link_libraries(client PRIVATE exchange_common)
