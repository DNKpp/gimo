//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "gimo.hpp"

#include <string>

#include "TestCommons.hpp"

using namespace gimo;

TEST_CASE(
    "Algorithms assert the known state of the input.",
    "[assertion]")
{
    using Expected = testing::ExpectedFake<int>;

    detail::and_map_t<decltype([](int const value) { return value; })> const algorithm{};

    CHECK_THROWS_AS(algorithm.on_value(Expected::from_error("An error.")), testing::assertion_violation);
    CHECK_THROWS_AS(algorithm.on_null(Expected{42}), testing::assertion_violation);
}

TEST_CASE(
    "Accessing the value or error asserts the corresponding state.",
    "[assertion]")
{
    using Expected = testing::ExpectedFake<int>;

    Expected const value{42};
    auto const error = Expected::from_error("An error.");

    CHECK_THROWS_AS(detail::forward_value<Expected const&>(error), testing::assertion_violation);
    CHECK_THROWS_AS(detail::forward_error<Expected const&>(value), testing::assertion_violation);
}
