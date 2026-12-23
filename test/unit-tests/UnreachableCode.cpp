//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

// msvc reports `C4702: unreachable code` in optimized builds, when an inlined action always throws.
// This must not happen for actions, which are reasonable to always throw. Thus, it's turned into an error here,
// independent of the actual warning configuration.
#if defined(_MSC_VER) && !defined(__clang__)
    #pragma warning(error : 4702)
#endif

#include "gimo.hpp"

#include <string>

#include "TestCommons.hpp"

TEST_CASE(
    "or_tap with an always throwing action does not trigger unreachable-code warnings.",
    "[algorithm]")
{
    using Nullable = gimo::testing::NullableFake<int>;

    constexpr auto increment = [](int const x) { return x + 1; };

    SECTION("When or_tap is the only step.")
    {
        auto const pipeline = gimo::or_tap([] { throw 42; });

        REQUIRE_THROWS_AS(gimo::apply(Nullable{gimo::next::detail::null_v<Nullable>}, pipeline), int);
        CHECK(Nullable{1337} == gimo::apply(Nullable{1337}, pipeline));
    }

    SECTION("When or_tap is in the middle of the pipeline.")
    {
        auto const pipeline = gimo::and_map(increment)
                            | gimo::or_tap([] { throw 42; })
                            | gimo::and_map(increment);

        REQUIRE_THROWS_AS(gimo::apply(Nullable{gimo::next::detail::null_v<Nullable>}, pipeline), int);
        CHECK(Nullable{1339} == gimo::apply(Nullable{1337}, pipeline));
    }
}

TEST_CASE(
    "or_tap_error with an always throwing action does not trigger unreachable-code warnings.",
    "[algorithm]")
{
    using Expected = gimo::testing::ExpectedFake<int>;

    constexpr auto increment = [](int const x) { return x + 1; };

    SECTION("When or_tap_error is the only step.")
    {
        auto const pipeline = gimo::or_tap_error([](std::string const&) { throw 42; });

        REQUIRE_THROWS_AS(gimo::apply(Expected::from_error("An error."), pipeline), int);
        CHECK(Expected{1337} == gimo::apply(Expected{1337}, pipeline));
    }

    SECTION("When or_tap_error is in the middle of the pipeline.")
    {
        auto const pipeline = gimo::and_map(increment)
                            | gimo::or_tap_error([](std::string const&) { throw 42; })
                            | gimo::and_map(increment);

        REQUIRE_THROWS_AS(gimo::apply(Expected::from_error("An error."), pipeline), int);
        CHECK(Expected{1339} == gimo::apply(Expected{1337}, pipeline));
    }
}
