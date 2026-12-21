cmake_minimum_required(VERSION 3.15)

project(search_engine LANGUAGES CXX)

include(FetchContent)

if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()

# RapidCSV

find_package(rapidcsv CONFIG QUIET)

if(NOT TARGET rapidcsv::rapidcsv AND NOT TARGET rapidcsv)
    find_path(RAPIDCSV_INCLUDE_DIR
        NAMES rapidcsv.h
        PATH_SUFFIXES rapidcsv
    )

    if(RAPIDCSV_INCLUDE_DIR)
        add_library(rapidcsv INTERFACE)
        target_include_directories(rapidcsv SYSTEM INTERFACE
            "${RAPIDCSV_INCLUDE_DIR}"
        )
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

# RapidFuzz

find_package(rapidfuzz CONFIG QUIET)

if(NOT TARGET rapidfuzz::rapidfuzz)
    FetchContent_Declare(rapidfuzz
        URL https://codeload.github.com/rapidfuzz/rapidfuzz-cpp/tar.gz/refs/tags/v3.3.3
    )
    FetchContent_MakeAvailable(rapidfuzz)
endif()


# OpenXLSX


find_package(OpenXLSX CONFIG QUIET)

if(NOT TARGET OpenXLSX::OpenXLSX)

    if(CMAKE_VERSION VERSION_GREATER_EQUAL 4.0
       AND NOT DEFINED CMAKE_POLICY_VERSION_MINIMUM)
        set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
    endif()

    set(OPENXLSX_CREATE_DOCS OFF CACHE BOOL "" FORCE)
    set(OPENXLSX_BUILD_SAMPLES OFF CACHE BOOL "" FORCE)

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


# FAISS (CPU)

find_package(OpenMP REQUIRED COMPONENTS CXX)

find_package(faiss CONFIG QUIET)

if(NOT TARGET faiss)

    # Настройки сборки FAISS
    set(FAISS_ENABLE_GPU OFF CACHE BOOL "" FORCE)
    set(FAISS_ENABLE_PYTHON OFF CACHE BOOL "" FORCE)
    set(FAISS_ENABLE_C_API OFF CACHE BOOL "" FORCE)
    set(FAISS_ENABLE_EXTRAS OFF CACHE BOOL "" FORCE)
    set(FAISS_ENABLE_MKL OFF CACHE BOOL "" FORCE)

    # Используем CPU-версию FAISS 1.11.0
    FetchContent_Declare(faiss
        GIT_REPOSITORY https://github.com/facebookresearch/faiss.git
        GIT_TAG v1.11.0
        GIT_SHALLOW TRUE
    )

    # Отключаем тесты и perf-тесты только на время подключения FAISS.
    # Обычная переменная перекрывает кэш, unset возвращает значение проекта.
    set(BUILD_TESTING OFF)
    FetchContent_MakeAvailable(faiss)
    unset(BUILD_TESTING)
endif()

# =========================
# Библиотека проекта
# =========================

file(GLOB_RECURSE SEARCH_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
)

add_library(search_lib STATIC ${SEARCH_SOURCES})

target_compile_features(search_lib PUBLIC cxx_std_17)

target_include_directories(search_lib PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

target_link_libraries(search_lib
    PRIVATE
        faiss
        OpenMP::OpenMP_CXX
        rapidcsv::rapidcsv
        rapidfuzz::rapidfuzz
        OpenXLSX::OpenXLSX
        nlohmann_json::nlohmann_json
)

target_compile_options(search_lib PRIVATE
    -Wall
    -Wextra
)

# =========================
# Основная программа
# =========================

add_executable(search apps/main.cpp)

target_link_libraries(search PRIVATE search_lib)

target_compile_options(search PRIVATE
    -Wall
    -Wextra
)

set_target_properties(search PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/apps"
)

# =========================
# Google Test
# =========================

include(CTest)

if(BUILD_TESTING)

    FetchContent_Declare(googletest
        URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip
    )

    FetchContent_MakeAvailable(googletest)

    add_subdirectory(tests)
endif()
