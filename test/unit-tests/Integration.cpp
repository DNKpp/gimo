//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "gimo.hpp"
#include "gimo_ext/StdOptional.hpp"
#include "gimo_ext/StdSharedPtr.hpp"
#include "gimo_ext/StdUniquePtr.hpp"

#include <array>
#include <concepts>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "TestCommons.hpp"

TEST_CASE("Testing gimo integration.")
{
    int misses{};
    std::vector<int> inspected{};
    int const result = gimo::apply(
        std::make_unique<int>(1337),
        gimo::and_then([](int const /*x*/) { return std::optional{42.f}; })
            | gimo::or_tap([] { throw 42; })
            | gimo::and_map([](float const x) { return static_cast<int>(x); })
            | gimo::and_tap([&](int const x) { inspected.emplace_back(x); })
            | gimo::and_then([](int const /*x*/) { return std::shared_ptr<int>{}; })
            | gimo::and_tap([&](int const x) { inspected.emplace_back(x); })
            | gimo::or_tap([&] { ++misses; })
            | gimo::or_else([] { return std::optional{7}; })
            | gimo::and_tap([&](int const x) { inspected.emplace_back(x); })
            | gimo::and_map([](int const x) { return 6 * x; })
            | gimo::value_or(-42));
    CHECK(42 == result);
    CHECK(1 == misses);
    CHECK_THAT(inspected, Catch::Matchers::RangeEquals(std::array{42, 7}));
}

TEST_CASE("Testing gimo integration with expected-like types.")
{
    using Expected = gimo::testing::ExpectedFake<int>;

    auto const pipeline = gimo::or_tap_error([](std::string const&) {})
                        | gimo::or_map_error([](std::string const& error) { return error + "!"; })
                        | gimo::or_else_error([](std::string const& error) {
                              return error == "Recoverable!"
                                       ? Expected{7}
                                       : Expected::from_error(error);
                          })
                        | gimo::or_else([] { return Expected::from_error("Still no value."); })
                        | gimo::and_map([](int const value) { return 2 * value; })
                        | gimo::value_or(-1);

    CHECK(84 == gimo::apply(Expected{42}, pipeline));
    CHECK(14 == gimo::apply(Expected::from_error("Recoverable"), pipeline));
    CHECK(-1 == gimo::apply(Expected::from_error("Unrecoverable"), pipeline));
}

TEST_CASE("Pipelines never alter or copy an lvalue input, if a step may replace it.")
{
    using Nullable = gimo::testing::NullableFake<std::string>;

    std::string const* address{};
    auto const pipeline = gimo::or_else([] { return Nullable{"fallback"}; })
                        | gimo::and_map([&](auto&& value) {
                              STATIC_CHECK(std::same_as<std::string const&, decltype(value)>);
                              address = &value;
                              return value.size();
                          })
                        | gimo::value_or(0u);

    SECTION("When input has a value.")
    {
        Nullable input{"value"};

        CHECK(5u == gimo::apply(input, pipeline));
        CHECK(address == &*input);
        CHECK("value" == *input);
    }

    SECTION("When input is empty.")
    {
        Nullable input{gimo::null_v<Nullable>};

        CHECK(8u == gimo::apply(input, pipeline));
        CHECK(!input);
    }
}
