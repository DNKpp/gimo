//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

// Forces optional-lite to use its own implementation, which would otherwise be just an alias for std::optional.
#define optional_CONFIG_SELECT_OPTIONAL optional_OPTIONAL_NONSTD

#include <gimo.hpp>
#include <gimo_ext/optional-lite.hpp>
#include <gimo_ext/std-optional.hpp>

#include <catch2/catch_test_macros.hpp>

#include <string>

TEST_CASE(
    "Different optional types can be mixed in a single pipeline.",
    "[example][example::interchangeability]")
{
    // --8<-- [start:interchangeability]
    std::optional<std::string> const result = std::optional{1337}
        >>= gimo::and_then([](int const v) { return nonstd::optional<std::string>{std::to_string(v)}; })
          | gimo::or_else([] { return std::optional<std::string>{"fallback"}; });
    // --8<-- [end:interchangeability]

    CHECK("1337" == result);
}
