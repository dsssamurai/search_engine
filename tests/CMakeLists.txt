file(GLOB TEST_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp"
)

add_executable(search_tests
    ${TEST_SOURCES}
)

target_link_libraries(search_tests
    PRIVATE
        search_lib
        GTest::gtest_main
)

target_compile_definitions(search_tests
    PRIVATE TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data"
)

include(GoogleTest)
gtest_discover_tests(search_tests)