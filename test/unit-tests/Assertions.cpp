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

namespace
{
    // Types, whose traits intentionally violate the construction contracts.
    struct BrokenNullable
    {
        bool hasValue{};
        int value{};

        struct null_t
        {
            [[nodiscard, maybe_unused]]
            friend constexpr bool operator==(BrokenNullable const& nullable, null_t const /*tag*/) noexcept
            {
                return !nullable.hasValue;
            }

            // Violates the contract, as the result must not contain a value.
            [[nodiscard]]
            explicit(false) constexpr operator BrokenNullable() const noexcept
            {
                return BrokenNullable{.hasValue = true};
            }
        };

        [[nodiscard]]
        constexpr int const& operator*() const noexcept
        {
            return value;
        }
    };

    struct BrokenVoidFallible
    {
        bool hasValue{};
        std::string err{};

        [[nodiscard]]
        constexpr std::string const& error() const noexcept
        {
            return err;
        }
    };

    struct BrokenExpected
    {
        bool hasValue{};
        int value{};
        std::string err{};

        [[nodiscard]]
        constexpr int const& operator*() const noexcept
        {
            return value;
        }

        [[nodiscard]]
        constexpr std::string const& error() const noexcept
        {
            return err;
        }
    };
}

template <>
struct gimo::traits<BrokenNullable>
{
    using category = gimo::category::nullable<int>;
    static constexpr BrokenNullable::null_t null{};

    [[nodiscard]]
    static BrokenNullable from_value(int const /*value*/)
    {
        return BrokenNullable{.hasValue = false};
    }
};

template <>
struct gimo::traits<BrokenVoidFallible>
{
    using category = gimo::category::fallible<void, std::string>;

    [[nodiscard]]
    static constexpr bool has_value(BrokenVoidFallible const& fallible) noexcept
    {
        return fallible.hasValue;
    }

    [[nodiscard]]
    static BrokenVoidFallible from_value()
    {
        return BrokenVoidFallible{.hasValue = false};
    }
};

template <>
struct gimo::traits<BrokenExpected>
{
    using category = gimo::category::fallible<int, std::string>;

    [[nodiscard]]
    static constexpr bool has_value(BrokenExpected const& expected) noexcept
    {
        return expected.hasValue;
    }

    [[nodiscard]]
    static BrokenExpected from_error(std::string /*error*/)
    {
        return BrokenExpected{.hasValue = true, .value = 42};
    }
};

TEST_CASE(
    "Constructing from a value asserts, that the result contains a value.",
    "[assertion]")
{
    STATIC_REQUIRE(constructible_from_value<BrokenNullable, int>);
    STATIC_REQUIRE(constructible_from_value<BrokenVoidFallible, void>);

    CHECK_THROWS_AS(detail::construct_from_value<BrokenNullable>(42), testing::assertion_violation);
    CHECK_THROWS_AS(detail::construct_from_value<BrokenVoidFallible>(), testing::assertion_violation);
}

TEST_CASE(
    "Constructing from an error asserts, that the result does not contain a value.",
    "[assertion]")
{
    STATIC_REQUIRE(constructible_from_error<BrokenExpected, std::string>);

    CHECK_THROWS_AS(detail::construct_from_error<BrokenExpected>(std::string{"An error."}), testing::assertion_violation);
}

TEST_CASE(
    "Constructing from null asserts, that the result does not contain a value.",
    "[assertion]")
{
    CHECK_THROWS_AS(detail::construct_empty<BrokenNullable>(), testing::assertion_violation);
}

TEST_CASE(
    "Invoking an action without the value asserts, that the input is in the value-state.",
    "[assertion]")
{
    using Input = testing::ExpectedFake<void>;

    auto const error = Input::from_error("An error.");

    CHECK_THROWS_AS((detail::invoke_with_value<Input const&>([] {}, error)), testing::assertion_violation);
}

TEST_CASE(
    "Propagating the value-state of an input without a value asserts, that the input is in the value-state.",
    "[assertion]")
{
    using Input = testing::ExpectedFake<void>;
    using Result = testing::ExpectedFake<void, int>;

    auto const error = Input::from_error("An error.");

    CHECK_THROWS_AS((detail::propagate_value<Result, Input const&>(error)), testing::assertion_violation);
}

TEST_CASE(
    "Propagating the null-state asserts, that the input does not contain a value.",
    "[assertion]")
{
    using Input = testing::NullableFake<int>;

    Input input{42};

    SECTION("When the input is forwarded.")
    {
        CHECK_THROWS_AS((detail::propagate_null<Input, Input&>(input)), testing::assertion_violation);
    }

    SECTION("When an empty result is constructed.")
    {
        CHECK_THROWS_AS((detail::propagate_null<testing::NullableFake<long>, Input&>(input)), testing::assertion_violation);
    }
}
