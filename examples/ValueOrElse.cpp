//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "gimo.hpp"
#include "gimo_ext/StdOptional.hpp"

#include <catch2/catch_test_macros.hpp>

#include <optional>
#include <string>

TEST_CASE(
    "value_or_else creates the alternative on demand.",
    "[example][example::value_or_else]")
{
    //! [create alternative on demand]
    constexpr auto pipeline = gimo::value_or_else([] { return std::string{"Expensive to create."}; });

    CHECK("value" == gimo::apply(std::optional<std::string>{"value"}, pipeline));
    CHECK("Expensive to create." == gimo::apply(std::optional<std::string>{}, pipeline));
    //! [create alternative on demand]
}
