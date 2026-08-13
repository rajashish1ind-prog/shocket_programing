cmake_minimum_required(VERSION 3.15)
project(SystemResourceMonitor CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include_directories(${CMAKE_CURRENT_SOURCE_DIR}/include)

set(SOURCES
    src/main.cpp
    src/system_metrics.cpp
    src/websocket_server.cpp
)

add_executable(system_monitor ${SOURCES})

if(APPLE)
    find_library(COREFOUNDATION_FRAMEWORK CoreFoundation)
    find_library(IOKIT_FRAMEWORK IOKit)
    target_link_libraries(system_monitor ${COREFOUNDATION_FRAMEWORK} ${IOKIT_FRAMEWORK})
endif()
