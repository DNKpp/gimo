#          Copyright Dominic (DNKpp) Koepke 2025-2026.
# Distributed under the Boost Software License, Version 1.0.
#    (See accompanying file LICENSE_1_0.txt or copy at
#          https://www.boost.org/LICENSE_1_0.txt)

target_sources(${TARGET_NAME} PRIVATE
    "BasicAlgorithm.cpp"
    "common.cpp"
    "and_forward.cpp"
    "and_map.cpp"
    "and_map_as.cpp"
    "and_tap.cpp"
    "and_then.cpp"
    "drop_error_as.cpp"
    "drop_value.cpp"
    "drop_value_as.cpp"
    "or_else.cpp"
    "or_else_error.cpp"
    "or_map_error.cpp"
    "or_map_error_as.cpp"
    "or_tap.cpp"
    "or_tap_error.cpp"
    "rewrap_as.cpp"
    "value_or_else.cpp"
)
