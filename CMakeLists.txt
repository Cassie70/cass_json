cmake_minimum_required(VERSION 3.20)

project(cassJson
    VERSION 1.0.0
    LANGUAGES CXX
)

# ========================
# Library
# ========================

add_library(cass_json
    src/json.cpp
    src/parser.cpp
    src/lexer.cpp
)

add_library(cass::json ALIAS cass_json)

target_include_directories(cass_json
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include

    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_compile_features(cass_json
    PUBLIC
        cxx_std_23
)

# ========================
# Options
# ========================

option(BUILD_TESTS "Build tests" OFF)
option(BUILD_EXAMPLES "Build examples" OFF)


# ========================
# Tests
# ========================

if(BUILD_TESTS)

    enable_testing()

    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/dependencies/catch2/CMakeLists.txt")
        add_subdirectory(dependencies/catch2)
    else()
        find_package(Catch2 3 REQUIRED)
    endif()

    set(TEST_FILES
        test/json.cpp
    )

    foreach(TEST_SRC ${TEST_FILES})

        get_filename_component(TEST_NAME ${TEST_SRC} NAME_WE)

        add_executable(${TEST_NAME} ${TEST_SRC})

        target_link_libraries(${TEST_NAME}
            PRIVATE
                cass::json
                Catch2::Catch2WithMain
        )

        add_test(
            NAME ${TEST_NAME}
            COMMAND ${TEST_NAME}
        )

    endforeach()

endif()


# ========================
# Examples
# ========================

if(BUILD_EXAMPLES)

    add_executable(cass_json_example
        examples/main.cpp
    )

    target_link_libraries(cass_json_example
        PRIVATE
            cass::json
    )

endif()