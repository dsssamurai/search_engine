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
        )
        FetchContent_MakeAvailable(rapidcsv)
    endif()
endif()
if(NOT TARGET rapidcsv::rapidcsv)
    add_library(rapidcsv::rapidcsv ALIAS rapidcsv)
endif()

find_package(rapidfuzz CONFIG QUIET)
if(NOT TARGET rapidfuzz::rapidfuzz)
    FetchContent_Declare(rapidfuzz
        URL https://codeload.github.com/rapidfuzz/rapidfuzz-cpp/tar.gz/refs/tags/v3.3.3
    )
    FetchContent_MakeAvailable(rapidfuzz)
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
    )
    FetchContent_MakeAvailable(OpenXLSX)
endif()

find_package(nlohmann_json CONFIG QUIET)
if(NOT TARGET nlohmann_json::nlohmann_json)
    FetchContent_Declare(nlohmann_json
        URL https://codeload.github.com/nlohmann/json/tar.gz/refs/tags/v3.12.0
    )
    FetchContent_MakeAvailable(nlohmann_json)
endif()

find_package(OpenMP REQUIRED COMPONENTS CXX)
find_package(faiss CONFIG QUIET)
if(NOT TARGET faiss)
    if(CMAKE_VERSION VERSION_LESS 3.24)
        message(FATAL_ERROR "Building FAISS 1.13.2 requires CMake 3.24 or newer. Alternatively, install the FAISS package.")
    endif()

    # Keep FAISS build options local so the project's CTest tests stay enabled.
    function(fetch_cpu_faiss)
        set(FAISS_ENABLE_GPU OFF)
        set(FAISS_ENABLE_PYTHON OFF)
        set(FAISS_ENABLE_EXTRAS OFF)
        set(FAISS_ENABLE_MKL OFF)
        set(BUILD_TESTING OFF)
        FetchContent_Declare(faiss
            URL https://codeload.github.com/facebookresearch/faiss/tar.gz/refs/tags/v1.13.2
        )
        FetchContent_MakeAvailable(faiss)
    endfunction()
    fetch_cpu_faiss()
endif()

file(GLOB_RECURSE SEARCH_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
)
add_library(search_lib STATIC ${SEARCH_SOURCES})
target_compile_features(search_lib PUBLIC cxx_std_17)
target_include_directories(search_lib PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_link_libraries(search_lib PRIVATE
    faiss
    rapidcsv::rapidcsv
    rapidfuzz::rapidfuzz
    OpenXLSX::OpenXLSX
    nlohmann_json::nlohmann_json
)

add_executable(search apps/main.cpp)
target_link_libraries(search PRIVATE search_lib)
set_target_properties(search PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/apps"
)