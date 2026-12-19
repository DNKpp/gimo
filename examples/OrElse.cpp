//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "gimo.hpp"
#include "gimo_ext/StdExpected.hpp"
#include "gimo_ext/StdOptional.hpp"
#include "gimo_ext/StdUniquePtr.hpp"

#include <catch2/catch_test_macros.hpp>

#include <expected>
#include <memory>
#include <optional>
#include <string>

TEST_CASE(
    "or_else recovers with a fallback.",
    "[example][example::or_else]")
{
    //! [recover with fallback]
    auto const pipeline = gimo::or_else([] { return std::optional{42}; });

    CHECK(1337 == gimo::apply(std::optional{1337}, pipeline));
    CHECK(42 == gimo::apply(std::optional<int>{}, pipeline));
    //! [recover with fallback]
}

TEST_CASE(
    "or_else can recover with a different nullable.",
    "[example][example::or_else]")
{
    //! [recover with different nullable]
    auto const ptr = std::make_unique<int>(1337);
    std::optional<int> const result = gimo::apply(
        ptr,
        gimo::or_else([] { return std::optional{42}; }));

    CHECK(1337 == result);
    CHECK(1337 == *ptr); // still owns its value
    //! [recover with different nullable]
}

TEST_CASE(
    "or_else can promote a nullable to an expected-like.",
    "[example][example::or_else]")
{
    //! [promote to expected]
    std::expected<int, std::string> const result = gimo::apply(
        std::optional<int>{},
        gimo::or_else([] { return std::expected<int, std::string>{std::unexpect, "No value."}; }));

    CHECK("No value." == result.error());
    //! [promote to expected]
}
