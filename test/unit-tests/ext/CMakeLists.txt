#          Copyright Dominic (DNKpp) Koepke 2025-2026.
# Distributed under the Boost Software License, Version 1.0.
#    (See accompanying file LICENSE_1_0.txt or copy at
#          https://www.boost.org/LICENSE_1_0.txt)

include(Gimo-HasStdExpected)

target_sources(${TARGET_NAME} PRIVATE
    "absl-status.cpp"
    "absl-statusor.cpp"
    "boost-intrusive-ptr.cpp"
    "boost-optional.cpp"
    "boost-outcome-result.cpp"
    "boost-shared-ptr.cpp"
    "boost-system-error-code.cpp"
    "boost-system-result.cpp"
    "expected-lite.cpp"
    "lite-aliases.cpp"
    "optional-lite.cpp"
    "raw-pointer.cpp"
    "std-default-sentinel.cpp"
    "std-errc.cpp"
    "std-error-code.cpp"
    "std-exception-ptr.cpp"
    "std-optional.cpp"
    "std-shared-ptr.cpp"
    "std-unique-ptr.cpp"
    "tl-expected.cpp"
    "tl-optional.cpp"
)

target_link_libraries(${TARGET_NAME} PRIVATE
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

if (GIMO_CONFIG_CXX_STANDARD GREATER_EQUAL 23
    AND GIMO_HAS_STD_EXPECTED)
    target_sources(${TARGET_NAME} PRIVATE
        "std-expected.cpp"
    )
endif ()
