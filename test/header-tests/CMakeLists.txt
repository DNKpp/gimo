#          Copyright Dominic (DNKpp) Koepke 2026.
# Distributed under the Boost Software License, Version 1.0.
#    (See accompanying file LICENSE_1_0.txt or copy at
#          https://www.boost.org/LICENSE_1_0.txt)

include(Gimo-HasStdExpected)
include(Gimo-EnableWarnings)
include(Gimo-EnableTestFlags)

set(TARGET_NAME gimo-header-tests)
set(TEST_NAME header-tests)
set(INCLUDE_DIR "${gimo_SOURCE_DIR}/include")

file(GLOB_RECURSE HEADERS CONFIGURE_DEPENDS
    RELATIVE "${INCLUDE_DIR}"
    "${INCLUDE_DIR}/*.hpp"
)

if (NOT (GIMO_CONFIG_CXX_STANDARD GREATER_EQUAL 23
    AND GIMO_HAS_STD_EXPECTED))
    list(REMOVE_ITEM HEADERS "gimo_ext/std-expected.hpp")
    set(ENFORCE_NONSTD_EXPECTED ON)
endif ()

add_library(${TARGET_NAME} OBJECT EXCLUDE_FROM_ALL)

foreach (HEADER IN LISTS HEADERS)
    set(SOURCE_FILE "${CMAKE_CURRENT_BINARY_DIR}/sources/${HEADER}.cpp")
    file(CONFIGURE
        OUTPUT "${SOURCE_FILE}"
        CONTENT "#include <@HEADER@>\n"
        @ONLY
    )
    target_sources(${TARGET_NAME} PRIVATE
        "${SOURCE_FILE}"
    )
endforeach ()

# Each header must be compiled in isolation; anything that merges translation-units would hide missing includes.
set_target_properties(${TARGET_NAME} PROPERTIES
    UNITY_BUILD OFF
)

target_link_libraries(${TARGET_NAME} PRIVATE
    gimo::gimo
    gimo::internal::enable-warnings
    gimo::internal::enable-test-flags

    Boost::optional
    Boost::outcome
    Boost::smart_ptr
    Boost::system
    nonstd::optional-lite
    nonstd::expected-lite
    tl::expected
    tl::optional
    absl::status
    absl::statusor
)

if (ENFORCE_NONSTD_EXPECTED)
    target_compile_definitions(${TARGET_NAME} PRIVATE
        # expected-lite only checks for the <expected> header, which may exist without providing std::expected,
        # e.g. for clang-17 with libstdc++.
        nsel_CONFIG_SELECT_EXPECTED=nsel_EXPECTED_NONSTD
    )
endif ()

add_test(NAME ${TEST_NAME}
    COMMAND ${CMAKE_COMMAND} -E env "INCLUDE=${CMAKE_CXX_STANDARD_INCLUDE_DIRECTORIES};$ENV{INCLUDE}"
            ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR} --target ${TARGET_NAME} --config $<CONFIG>
)

set_tests_properties(${TEST_NAME} PROPERTIES
    RESOURCE_LOCK ${GIMO_TEST_BUILD_LOCK}
    LABELS "header-checks"
)

option(GIMO_ENABLE_INCLUDE_CLEANER "Enables the include-cleaner tests." OFF)
if (GIMO_ENABLE_INCLUDE_CLEANER)
    find_program(GIMO_INCLUDE_CLEANER_EXECUTABLE
        NAMES clang-include-cleaner
        DOC "The clang-include-cleaner executable, which is used by the include-cleaner tests."
        REQUIRED
    )

    # Regexes of (private) third-party headers, which must not be suggested by the include-cleaner.
    set(IGNORED_HEADERS
        "boost/optional/detail/.*"
        "boost/system/detail/.*"
    )
    list(JOIN IGNORED_HEADERS "," IGNORED_HEADERS_ARG)

    # The headers are analyzed with the same flags, which are used for the header-tests.
    set(INCLUDE_DIRS "$<FILTER:$<TARGET_PROPERTY:${TARGET_NAME},INCLUDE_DIRECTORIES>,EXCLUDE,^$>")
    set(DEFINITIONS "$<FILTER:$<TARGET_PROPERTY:${TARGET_NAME},COMPILE_DEFINITIONS>,EXCLUDE,^$>")
    set(ARGS_FILE "${CMAKE_CURRENT_BINARY_DIR}/include-cleaner-args.rsp")
    file(GENERATE
        OUTPUT "${ARGS_FILE}"
        CONTENT
"\"--ignore-headers=${IGNORED_HEADERS_ARG}\"
\"--extra-arg-before=-xc++-header\"
\"--extra-arg=-std=c++${GIMO_CONFIG_CXX_STANDARD}\"
\"--extra-arg=-I$<JOIN:${INCLUDE_DIRS},\"\n\"--extra-arg=-I>\"
$<$<BOOL:${DEFINITIONS}>:\"--extra-arg=-D$<JOIN:${DEFINITIONS},\"\n\"--extra-arg=-D>\">
"
    )

    foreach (HEADER IN LISTS HEADERS)
        set(CLEANER_TEST_NAME include-cleaner-${HEADER})
        add_test(NAME ${CLEANER_TEST_NAME}
            COMMAND "${GIMO_INCLUDE_CLEANER_EXECUTABLE}" --print=changes "@${ARGS_FILE}" "${INCLUDE_DIR}/${HEADER}" --
        )

        # Any reported change is a failure.
        set_tests_properties(${CLEANER_TEST_NAME} PROPERTIES
            FAIL_REGULAR_EXPRESSION "."
            LABELS "header-checks;include-cleaner"
        )
    endforeach ()
endif ()
