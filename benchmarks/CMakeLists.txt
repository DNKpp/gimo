#          Copyright Dominic (DNKpp) Koepke 2025-2026.
# Distributed under the Boost Software License, Version 1.0.
#    (See accompanying file LICENSE_1_0.txt or copy at
#          https://www.boost.org/LICENSE_1_0.txt)

set(TARGET_NAME gimo-benchmarks)

add_executable(${TARGET_NAME}
    "main.cpp"
    "and_map.cpp"
    "and_then.cpp"
    "mixed_chain.cpp"
    "or_else.cpp"
)

target_compile_features(${TARGET_NAME} PRIVATE
    cxx_std_23
)

include(Gimo-EnableWarnings)
include(Gimo-get_cpm)
CPMAddPackage("gh:martinus/nanobench@4.7.0")
target_link_libraries(${TARGET_NAME} PRIVATE
    nanobench::nanobench
    gimo::internal::enable-warnings

    gimo::gimo
)
