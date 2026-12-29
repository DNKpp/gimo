//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include <gimo.hpp>
#include <gimo_ext/std-optional.hpp>

#include <catch2/catch_test_macros.hpp>

#include <optional>
#include <string>

TEST_CASE(
    "gimo::processable_by determines, whether an input is suitable for a pipeline.",
    "[example][example::diagnostics]")
{
    // --8<-- [start:processable-by]
    auto const rejected = gimo::value_or("unknown");
    auto const accepted = gimo::value_or(std::string{"unknown"});

    STATIC_CHECK(!gimo::processable_by<std::optional<std::string>, decltype(rejected)>);
    STATIC_CHECK(gimo::processable_by<std::optional<std::string>, decltype(accepted)>);
    // --8<-- [end:processable-by]

    CHECK("unknown" == gimo::apply(std::optional<std::string>{}, accepted));
}
