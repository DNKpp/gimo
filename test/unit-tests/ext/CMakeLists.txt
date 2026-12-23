#          Copyright Dominic (DNKpp) Koepke 2025-2026.
# Distributed under the Boost Software License, Version 1.0.
#    (See accompanying file LICENSE_1_0.txt or copy at
#          https://www.boost.org/LICENSE_1_0.txt)

include(Gimo-HasStdExpected)

target_sources(${TARGET_NAME} PRIVATE
    "raw-pointer.cpp"
    "std-optional.cpp"
    "std-unique-ptr.cpp"
    "std-shared-ptr.cpp"
    "std-default-sentinel.cpp"
    "std-errc.cpp"
    "std-exception-ptr.cpp"
    "std-error-code.cpp"
    "optional-lite.cpp"
    "expected-lite.cpp"
    "lite-aliases.cpp"
    "tl-expected.cpp"
    "tl-optional.cpp"
)

target_link_libraries(${TARGET_NAME} PRIVATE
    nonstd::optional-lite
    nonstd::expected-lite
    tl::expected
    tl::optional
)

if (GIMO_CONFIG_CXX_STANDARD GREATER_EQUAL 23
    AND GIMO_HAS_STD_EXPECTED)
    target_sources(${TARGET_NAME} PRIVATE
        "std-expected.cpp"
    )
endif ()
