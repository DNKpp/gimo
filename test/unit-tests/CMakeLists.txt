#          Copyright Dominic (DNKpp) Koepke 2025 - 2026.
# Distributed under the Boost Software License, Version 1.0.
#    (See accompanying file LICENSE_1_0.txt or copy at
#          https://www.boost.org/LICENSE_1_0.txt)

set(TARGET_NAME gimo-tests)

add_executable(${TARGET_NAME}
    "Assertions.cpp"
    "Common.cpp"
    "Integration.cpp"
    "Pipeline.cpp"
    "UnreachableCode.cpp"
)
add_subdirectory(algorithm)
add_subdirectory(config)
add_subdirectory(ext)

target_include_directories(${TARGET_NAME} PRIVATE
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_LIST_DIR}>"
)

include(Gimo-EnableSanitizers)
enable_sanitizers(${TARGET_NAME})

include(Gimo-EnableWarnings)
include(Gimo-EnableTestFlags)
find_package(gimo-catch2 REQUIRED)
find_package(gimo-mimic++ REQUIRED)
target_link_libraries(${TARGET_NAME} PRIVATE
    gimo::gimo
    gimo::internal::enable-warnings
    gimo::internal::enable-test-flags

    Catch2::Catch2WithMain
    mimicpp::mimicpp
)

# @formatter:off
string(CONCAT DISABLED_WARNINGS
    "$<"
        "$<AND:"
            "$<CXX_COMPILER_ID:GNU>,"
            "$<VERSION_GREATER_EQUAL:$<CXX_COMPILER_VERSION>,10>,"
            "$<NOT:$<CONFIG:Debug>>>:"
        "-Wno-maybe-uninitialized>"
)
#  @formatter:on

target_compile_options(${TARGET_NAME} PRIVATE
    # some test files exceed some limits
    # see: https://learn.microsoft.com/en-us/cpp/error-messages/compiler-errors-1/fatal-error-c1128?view=msvc-170
    "$<$<CXX_COMPILER_ID:MSVC>:/bigobj>"
    ${DISABLED_WARNINGS}
)

option(GIMO_TEST_COVERAGE_RUN "Toggles some internal build changes to enhance the coverage reports." OFF)
target_compile_definitions(${TARGET_NAME} PRIVATE
    CATCH_CONFIG_FALLBACK_STRINGIFIER=mimicpp::print

    # When a coverage report is done, it's beneficial to disable compile-time tests and actually run them,
    # because otherwise they are not actually contributing to the coverage.
    $<$<BOOL:${GIMO_TEST_COVERAGE_RUN}>:CATCH_CONFIG_RUNTIME_STATIC_REQUIRE>
)
target_precompile_headers(${TARGET_NAME} PRIVATE
    "pch.hpp"
)

catch_discover_tests(${TARGET_NAME})
