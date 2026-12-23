#          Copyright Dominic (DNKpp) Koepke 2025-2026.
# Distributed under the Boost Software License, Version 1.0.
#    (See accompanying file LICENSE_1_0.txt or copy at
#          https://www.boost.org/LICENSE_1_0.txt)

include(CTest)

function(read_compile_error_definitions SOURCE_FILE OUT_ERROR_DEFINITIONS)
    file(READ ${SOURCE_FILE} FILE_CONTENT)
    if (NOT FILE_CONTENT)
        message(FATAL_ERROR "${MESSAGE_PREFIX} Unable to read source-file: `${SOURCE_FILE}`")
    endif ()
    # matches everything between the tags and also newlines
    set(BEGIN_TOKEN "<begin-expected-compile-error>")
    string(LENGTH "${BEGIN_TOKEN}" BEGIN_TOKEN_LENGTH)
    string(FIND "${FILE_CONTENT}" "${BEGIN_TOKEN}" DEF_BEGIN)
    string(FIND "${FILE_CONTENT}" "<end-expected-compile-error>" DEF_END)
    math(EXPR ERROR_START "${DEF_BEGIN} + ${BEGIN_TOKEN_LENGTH}")
    math(EXPR ERROR_LENGTH "${DEF_END} - ${ERROR_START}")
    string(SUBSTRING "${FILE_CONTENT}" ${ERROR_START} ${ERROR_LENGTH} ERROR_DEFINITIONS)
    string(STRIP "${ERROR_DEFINITIONS}" ERROR_DEFINITIONS)
    string(REGEX REPLACE "[\r\n]+" ";" ERROR_DEFINITIONS ${ERROR_DEFINITIONS})

    if (NOT ERROR_DEFINITIONS)
        message(FATAL_ERROR "${MESSAGE_PREFIX} Could not read compile-error definition(s) from `${SOURCE_FILE}`.")
    endif ()
    message(DEBUG "${MESSAGE_PREFIX} Expected compile-errors for case `${SOURCE_FILE}` are:\n\t`${ERROR_DEFINITIONS}`")

    set(${OUT_ERROR_DEFINITIONS} ${ERROR_DEFINITIONS} PARENT_SCOPE)
endfunction()

function(check_compile_error TEST_PREFIX SOURCE_FILE)
    cmake_path(GET SOURCE_FILE STEM NAME)
    set(TARGET_NAME gimo-compile-error-${TEST_PREFIX}${NAME})
    set(TEST_NAME compile-error-${TEST_PREFIX}${NAME})
    read_compile_error_definitions(${SOURCE_FILE} EXPECTED_COMPILE_ERRORS)

    add_library(${TARGET_NAME} EXCLUDE_FROM_ALL
        ${SOURCE_FILE}
    )

    target_link_libraries(${TARGET_NAME} PRIVATE
        gimo::gimo
        mimicpp::mimicpp
    )

    target_include_directories(${TARGET_NAME} PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/../unit-tests"
    )

    add_test(NAME ${TEST_NAME}
        COMMAND ${CMAKE_COMMAND} -E env "INCLUDE=${CMAKE_CXX_STANDARD_INCLUDE_DIRECTORIES};$ENV{INCLUDE}"
                ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR} --target ${TARGET_NAME}
    )

    set_tests_properties(${TEST_NAME} PROPERTIES
        PASS_REGULAR_EXPRESSION "${EXPECTED_COMPILE_ERRORS}"
        # Ensure that the build-processes do not interfere with each other.
        RESOURCE_LOCK compile-error-test-lock
    )
endfunction()

check_compile_error("category-verify-" "category/verify/missing-category.cpp")
check_compile_error("category-verify-" "category/verify/foreign-tag.cpp")
check_compile_error("category-verify-" "category/verify/non-movable.cpp")
check_compile_error("category-nullable-" "category/nullable/void-value-type.cpp")
check_compile_error("category-nullable-" "category/nullable/qualified-value-type.cpp")
check_compile_error("category-nullable-" "category/nullable/missing-null.cpp")
check_compile_error("category-nullable-" "category/nullable/invalid-null.cpp")
check_compile_error("category-nullable-" "category/nullable/mismatching-value-type.cpp")
check_compile_error("category-optional_like-" "category/optional_like/broken-nullable.cpp")
check_compile_error("category-optional_like-" "category/optional_like/value-not-readable-in-every-category.cpp")
check_compile_error("category-optional_like-" "category/optional_like/missing-from-value.cpp")
check_compile_error("category-fallible-" "category/fallible/qualified-value-type.cpp")
check_compile_error("category-fallible-" "category/fallible/qualified-error-type.cpp")
check_compile_error("category-fallible-" "category/fallible/missing-has-value.cpp")
check_compile_error("category-fallible-" "category/fallible/mismatching-error-type.cpp")
check_compile_error("category-fallible-" "category/fallible/readable-void-value.cpp")
check_compile_error("category-fallible-" "category/fallible/mismatching-value-type.cpp")
check_compile_error("category-expected_like-" "category/expected_like/void-value-type.cpp")
check_compile_error("category-expected_like-" "category/expected_like/broken-fallible.cpp")
check_compile_error("category-expected_like-" "category/expected_like/value-not-readable-in-every-category.cpp")
check_compile_error("category-expected_like-" "category/expected_like/error-not-readable-in-every-category.cpp")
check_compile_error("category-expected_like-" "category/expected_like/missing-from-value.cpp")
check_compile_error("category-expected_like-" "category/expected_like/missing-from-error.cpp")
check_compile_error("category-status_like-" "category/status_like/broken-fallible.cpp")
check_compile_error("category-status_like-" "category/status_like/value-readable-in-some-category.cpp")
check_compile_error("category-status_like-" "category/status_like/error-not-readable-in-every-category.cpp")
check_compile_error("category-status_like-" "category/status_like/missing-from-value.cpp")
check_compile_error("category-status_like-" "category/status_like/missing-from-error.cpp")
check_compile_error("basic_algorithm-" "basic_algorithm/invalid-state-type.cpp")
check_compile_error("basic_algorithm-" "basic_algorithm/invalid-state-value.cpp")
check_compile_error("basic_algorithm-" "basic_algorithm/step-after-terminal.cpp")
check_compile_error("basic_algorithm-" "basic_algorithm/mismatching-paths.cpp")
check_compile_error("basic_algorithm-" "basic_algorithm/non-forwardable-result.cpp")
check_compile_error("basic_algorithm-" "basic_algorithm/non-observable-output.cpp")
check_compile_error("pipeline-" "pipeline/bound-inapplicable-action.cpp")
check_compile_error("pipeline-" "pipeline/operator-inapplicable-action.cpp")
check_compile_error("and_forward-" "and_forward/inapplicable-action.cpp")
check_compile_error("and_forward-" "and_forward/void-value.cpp")
check_compile_error("and_map-" "and_map/inapplicable-action.cpp")
check_compile_error("and_map-" "and_map/void-return.cpp")
check_compile_error("and_map-" "and_map/non-storable-return.cpp")
check_compile_error("and_map-" "and_map/non-rebindable-value.cpp")
check_compile_error("and_map-" "and_map/non-error-constructible-value.cpp")
check_compile_error("and_tap-" "and_tap/inapplicable-action.cpp")
check_compile_error("and_tap-" "and_tap/non-void-return.cpp")
check_compile_error("and_then-" "and_then/inapplicable-action.cpp")
check_compile_error("and_then-" "and_then/void-return.cpp")
check_compile_error("and_then-" "and_then/non-observable-return.cpp")
check_compile_error("and_then-" "and_then/non-nullable-return-on-nullable.cpp")
check_compile_error("and_then-" "and_then/non-storable-return.cpp")
check_compile_error("and_then-" "and_then/non-fallible-return-on-fallible.cpp")
check_compile_error("and_then-" "and_then/error-type-mismatch.cpp")
check_compile_error("and_then-" "and_then/non-error-constructible-return.cpp")
check_compile_error("or_else-" "or_else/inapplicable-action.cpp")
check_compile_error("or_else-" "or_else/action-return-mismatch.cpp")
check_compile_error("or_else-" "or_else/void-return.cpp")
check_compile_error("or_else-" "or_else/non-storable-return.cpp")
check_compile_error("or_else-" "or_else/non-observable-return.cpp")
check_compile_error("or_else-" "or_else/same-type-return-on-move-only-lvalue.cpp")
check_compile_error("or_else-" "or_else/unique-ptr-return-on-raw-pointer.cpp")
check_compile_error("or_else_error-" "or_else_error/inapplicable-action.cpp")
check_compile_error("or_else_error-" "or_else_error/action-return-mismatch.cpp")
check_compile_error("or_else_error-" "or_else_error/void-return.cpp")
check_compile_error("or_else_error-" "or_else_error/non-storable-return.cpp")
check_compile_error("or_else_error-" "or_else_error/non-observable-return.cpp")
check_compile_error("or_else_error-" "or_else_error/non-fallible-input.cpp")
check_compile_error("or_else_error-" "or_else_error/same-type-return-on-move-only-lvalue.cpp")
check_compile_error("or_map_error-" "or_map_error/inapplicable-action.cpp")
check_compile_error("or_map_error-" "or_map_error/void-return.cpp")
check_compile_error("or_map_error-" "or_map_error/non-storable-return.cpp")
check_compile_error("or_map_error-" "or_map_error/non-fallible-input.cpp")
check_compile_error("or_map_error-" "or_map_error/non-rebindable-error.cpp")
check_compile_error("or_map_error-" "or_map_error/non-value-constructible-rebound.cpp")
check_compile_error("or_tap-" "or_tap/inapplicable-action.cpp")
check_compile_error("or_tap-" "or_tap/non-void-return.cpp")
check_compile_error("or_tap_error-" "or_tap_error/inapplicable-action.cpp")
check_compile_error("or_tap_error-" "or_tap_error/non-void-return.cpp")
check_compile_error("or_tap_error-" "or_tap_error/non-fallible-input.cpp")
check_compile_error("value_or-" "value_or/incompatible-alternative.cpp")
check_compile_error("value_or-" "value_or/non-storable-alternative.cpp")
check_compile_error("value_or-" "value_or/non-forwardable-value.cpp")
check_compile_error("value_or-" "value_or/void-value.cpp")
check_compile_error("value_or_else-" "value_or_else/non-invocable-action.cpp")
