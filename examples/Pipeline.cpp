//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "gimo.hpp"
#include "gimo_ext/StdOptional.hpp"

#include <catch2/catch_test_macros.hpp>

#include <optional>

TEST_CASE(
    "Pipelines can be executed via operator>>=.",
    "[example][example::pipeline]")
{
    //! [execution operator]
    int const result = std::optional{20} >>= gimo::and_map([](int const value) { return value + 1; })
                                           | gimo::and_map([](int const value) { return 2 * value; })
                                           | gimo::value_or(0);

    CHECK(42 == result);
    //! [execution operator]
}
