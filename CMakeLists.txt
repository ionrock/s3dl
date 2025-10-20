cmake_minimum_required(VERSION 3.10)
project(s3dl)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Try to find AWS SDK in common locations
if(NOT DEFINED CMAKE_PREFIX_PATH)
    set(CMAKE_PREFIX_PATH
        "${CMAKE_SOURCE_DIR}/../aws-sdk-cpp/build/install"
        "${CMAKE_SOURCE_DIR}/../aws-sdk-cpp/install"
        "/usr/local"
    )
endif()

find_package(AWSSDK REQUIRED COMPONENTS s3)

add_executable(s3dl main.cpp)

target_link_libraries(s3dl ${AWSSDK_LINK_LIBRARIES})

# Link pthread for parallel downloads
find_package(Threads REQUIRED)
target_link_libraries(s3dl Threads::Threads)
