#          Copyright Dominic (DNKpp) Koepke 2025-2026.
# Distributed under the Boost Software License, Version 1.0.
#    (See accompanying file LICENSE_1_0.txt or copy at
#          https://www.boost.org/LICENSE_1_0.txt)

target_sources(${TARGET_NAME} PRIVATE
    "BasicAlgorithm.cpp"
    "Common.cpp"
    "AndForward.cpp"
    "AndMap.cpp"
    "AndTap.cpp"
    "AndThen.cpp"
    "OrElse.cpp"
    "OrElseError.cpp"
    "OrMapError.cpp"
    "OrTap.cpp"
    "OrTapError.cpp"
    "ValueOrElse.cpp"
)
