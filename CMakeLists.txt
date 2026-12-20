cmake_minimum_required(VERSION 3.15)

project(search_engine LANGUAGES CXX)

include(FetchContent)

if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()

find_package(rapidcsv CONFIG QUIET)
if(NOT TARGET rapidcsv::rapidcsv AND NOT TARGET rapidcsv)
    # A standalone rapidcsv installation may provide only the header.
    find_path(RAPIDCSV_INCLUDE_DIR NAMES rapidcsv.h PATH_SUFFIXES rapidcsv)
    if(RAPIDCSV_INCLUDE_DIR)
        add_library(rapidcsv INTERFACE)
        target_include_directories(rapidcsv SYSTEM INTERFACE "${RAPIDCSV_INCLUDE_DIR}")
    else()
        FetchContent_Declare(rapidcsv
            URL https://codeload.github.com/d99kris/rapidcsv/tar.gz/refs/tags/v8.90
            URL_HASH SHA256=b827881309111ef25bc03123d57c73e169cbc64ed3037588fb175e44ee8eb40f
        )
        FetchContent_MakeAvailable(rapidcsv)
    endif()
endif()
if(NOT TARGET rapidcsv::rapidcsv)
    add_library(rapidcsv::rapidcsv ALIAS rapidcsv)
endif()

find_package(OpenXLSX CONFIG QUIET)
if(NOT TARGET OpenXLSX::OpenXLSX)
    # OpenXLSX pulls in miniz 3.0.2, which declares CMake 3.0.
    if(CMAKE_VERSION VERSION_GREATER_EQUAL 4.0 AND NOT DEFINED CMAKE_POLICY_VERSION_MINIMUM)
        set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
    endif()
    set(OPENXLSX_CREATE_DOCS OFF CACHE BOOL "Build OpenXLSX documentation")
    set(OPENXLSX_BUILD_SAMPLES OFF CACHE BOOL "Build OpenXLSX examples")
    FetchContent_Declare(OpenXLSX
        URL https://codeload.github.com/troldal/OpenXLSX/tar.gz/refs/tags/v0.5.1
        URL_HASH SHA256=ad31b3774772c163472ec016020df66743879cbe3eaac770be3e198d950286b9
    )
    FetchContent_MakeAvailable(OpenXLSX)
endif()

find_package(nlohmann_json CONFIG QUIET)
if(NOT TARGET nlohmann_json::nlohmann_json)
    FetchContent_Declare(nlohmann_json
        URL https://codeload.github.com/nlohmann/json/tar.gz/refs/tags/v3.12.0
        URL_HASH SHA256=4b92eb0c06d10683f7447ce9406cb97cd4b453be18d7279320f7b2f025c10187
    )
    FetchContent_MakeAvailable(nlohmann_json)
endif()

file(GLOB_RECURSE SEARCH_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
)
add_library(search_lib STATIC ${SEARCH_SOURCES})
target_compile_features(search_lib PUBLIC cxx_std_17)
target_include_directories(search_lib PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_link_libraries(search_lib PRIVATE
    rapidcsv::rapidcsv
    OpenXLSX::OpenXLSX
    nlohmann_json::nlohmann_json
)

add_executable(search apps/main.cpp)
target_link_libraries(search PRIVATE search_lib)
set_target_properties(search PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/apps"
)

if(MSVC)
    target_compile_options(search_lib PRIVATE /W4)
    target_compile_options(search PRIVATE /W4)
elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(search_lib PRIVATE -Wall -Wextra)
    target_compile_options(search PRIVATE -Wall -Wextra)
endif()