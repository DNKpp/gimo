#          Copyright Dominic (DNKpp) Koepke 2026.
# Distributed under the Boost Software License, Version 1.0.
#    (See accompanying file LICENSE_1_0.txt or copy at
#          https://www.boost.org/LICENSE_1_0.txt)

set(TARGET_NAME gimo-examples)

add_executable(${TARGET_NAME}
    "AndMap.cpp"
    "AndTap.cpp"
    "AndThen.cpp"
    "OrTap.cpp"
    "Pipeline.cpp"
    "ValueOrElse.cpp"
)

include(Gimo-HasStdExpected)
if (GIMO_CONFIG_CXX_STANDARD GREATER_EQUAL 23
    AND GIMO_HAS_STD_EXPECTED)
    target_sources(${TARGET_NAME} PRIVATE
        "OrElse.cpp"
        "OrElseError.cpp"
        "OrMapError.cpp"
        "OrTapError.cpp"
    )
endif ()

include(Gimo-EnableSanitizers)
enable_sanitizers(${TARGET_NAME})

include(Gimo-EnableWarnings)
find_package(gimo-catch2 REQUIRED)
target_link_libraries(${TARGET_NAME} PRIVATE
    gimo::gimo
    gimo::internal::enable-warnings
    Catch2::Catch2WithMain
)

catch_discover_tests(${TARGET_NAME})
