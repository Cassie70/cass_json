cmake_minimum_required(VERSION 3.31)

project(cassJson
    VERSION 1.0.0
    LANGUAGES CXX
)

# ========================
# Library
# ========================

add_library(cass_json)

add_library(cass::json ALIAS cass_json)

# Cada componente es un módulo propio: la interfaz vive en el .cppm y la
# implementación en el .cpp (unidad de implementación, `module nombre;`).
#
#   include/cass/json.cppm  -> cass.json           (interfaz pública)
#   src/json.cpp            -> cass.json           (implementación)
#   src/token_type.cppm     -> cass.json.token_type
#   src/token.cppm          -> cass.json.token
#   src/lexer.cppm          -> cass.json.lexer     (interfaz)
#   src/lexer.cpp           -> cass.json.lexer     (implementación)
#   src/parser.cppm         -> cass.json.parser    (interfaz)
#   src/parser.cpp          -> cass.json.parser    (implementación)
#
# Las unidades de implementación se listan como fuentes PRIVATE normales.
target_sources(cass_json
    PUBLIC
        FILE_SET CXX_MODULES FILES
            include/cass/json.cppm
            src/token_type.cppm
            src/token.cppm
            src/lexer.cppm
            src/parser.cppm
    PRIVATE
        src/json.cpp
        src/lexer.cpp
        src/parser.cpp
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
