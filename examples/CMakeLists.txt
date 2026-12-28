#          Copyright Dominic (DNKpp) Koepke 2026.
# Distributed under the Boost Software License, Version 1.0.
#    (See accompanying file LICENSE_1_0.txt or copy at
#          https://www.boost.org/LICENSE_1_0.txt)

set(TARGET_NAME gimo-examples)

add_executable(${TARGET_NAME}
    "and_map.cpp"
    "and_map_as.cpp"
    "and_tap.cpp"
    "and_then.cpp"
    "custom_nullable.cpp"
    "find.cpp"
    "interchangeability.cpp"
    "introduction.cpp"
    "or_tap.cpp"
    "Pipeline.cpp"
    "rewrap_as.cpp"
    "value_or_else.cpp"
    "zero_cost_abstraction.cpp"
)

include(Gimo-HasStdExpected)
if (GIMO_CONFIG_CXX_STANDARD GREATER_EQUAL 23
    AND GIMO_HAS_STD_EXPECTED)
    target_sources(${TARGET_NAME} PRIVATE
        "drop_error_as.cpp"
        "drop_value.cpp"
        "drop_value_as.cpp"
        "or_else.cpp"
        "or_else_error.cpp"
        "or_map_error.cpp"
        "or_map_error_as.cpp"
        "or_tap_error.cpp"
    )
endif ()

include(Gimo-EnableSanitizers)
enable_sanitizers(${TARGET_NAME})

include(Gimo-EnableWarnings)
include("${PROJECT_SOURCE_DIR}/test/cmake/Dependencies.cmake")
target_link_libraries(${TARGET_NAME} PRIVATE
    gimo::gimo
    gimo::internal::enable-warnings
    Catch2::Catch2WithMain
    nonstd::optional-lite
)

catch_discover_tests(${TARGET_NAME})

function(check_readme_snippet SOURCE_FILE SNIPPET_NAME)
    add_test(NAME "readme-snippet: ${SNIPPET_NAME}"
        COMMAND ${CMAKE_COMMAND}
                -D "README=${gimo_SOURCE_DIR}/README.md"
                -D "SOURCE_FILE=${CMAKE_CURRENT_SOURCE_DIR}/${SOURCE_FILE}"
                -D "SNIPPET_NAME=${SNIPPET_NAME}"
                -P "${gimo_SOURCE_DIR}/cmake/CheckReadmeSnippet.cmake"
    )
endfunction()

check_readme_snippet("introduction.cpp" "introduction")
check_readme_snippet("interchangeability.cpp" "interchangeability")
check_readme_snippet("zero_cost_abstraction.cpp" "std transform chain")
check_readme_snippet("zero_cost_abstraction.cpp" "gimo map chain")
check_readme_snippet("custom_nullable.cpp" "custom traits")
