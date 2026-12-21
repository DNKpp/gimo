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
            [[nodiscard]]
            friend constexpr bool operator==(BrokenNullable const& nullable, [[maybe_unused]] null_t const tag) noexcept
            {
                return !nullable.hasValue;
            }
        };

        [[nodiscard]]
        constexpr int const& operator*() const noexcept
        {
            return value;
        }
    };

    struct BrokenVoidNullable
    {
        bool hasValue{};

        struct null_t
        {
            [[nodiscard]]
            friend constexpr bool operator==(BrokenVoidNullable const& nullable, [[maybe_unused]] null_t const tag) noexcept
            {
                return !nullable.hasValue;
            }
        };
    };

    struct BrokenExpected
    {
        bool hasValue{};
        int value{};
        std::string err{};

        struct null_t
        {
            [[nodiscard]]
            friend constexpr bool operator==(BrokenExpected const& expected, [[maybe_unused]] null_t const tag) noexcept
            {
                return !expected.hasValue;
            }
        };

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
    static constexpr BrokenNullable::null_t null{};

    [[nodiscard]]
    static BrokenNullable from_value([[maybe_unused]] int const value)
    {
        return BrokenNullable{.hasValue = false};
    }
};

template <>
struct gimo::traits<BrokenVoidNullable>
{
    static constexpr BrokenVoidNullable::null_t null{};

    static constexpr void value([[maybe_unused]] BrokenVoidNullable const& nullable) noexcept
    {
    }

    [[nodiscard]]
    static BrokenVoidNullable from_value()
    {
        return BrokenVoidNullable{.hasValue = false};
    }
};

template <>
struct gimo::traits<BrokenExpected>
{
    static constexpr BrokenExpected::null_t null{};

    [[nodiscard]]
    static BrokenExpected from_error([[maybe_unused]] std::string error)
    {
        return BrokenExpected{.hasValue = true, .value = 42};
    }
};

TEST_CASE(
    "Constructing from a value asserts, that the result contains a value.",
    "[assertion]")
{
    STATIC_REQUIRE(constructible_from_value<BrokenNullable, int>);
    STATIC_REQUIRE(constructible_from_value<BrokenVoidNullable, void>);

    CHECK_THROWS_AS(detail::construct_from_value<BrokenNullable>(42), testing::assertion_violation);
    CHECK_THROWS_AS(detail::construct_from_value<BrokenVoidNullable>(), testing::assertion_violation);
}

TEST_CASE(
    "Constructing from an error asserts, that the result does not contain a value.",
    "[assertion]")
{
    STATIC_REQUIRE(constructible_from_error<BrokenExpected, std::string>);

    CHECK_THROWS_AS(detail::construct_from_error<BrokenExpected>(std::string{"An error."}), testing::assertion_violation);
}
