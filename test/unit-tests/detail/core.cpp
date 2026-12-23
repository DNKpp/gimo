//          Copyright Dominic (DNKpp) Koepke 2025-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "../test_fakes.hpp"

#include <gimo/detail/core.hpp>

#include <concepts>
#include <string>
#include <string_view>
#include <type_traits>

namespace dummy
{
    namespace
    {
        struct ADLTester
        {
        };

        [[nodiscard]]
        constexpr int value(ADLTester const& /*opt*/)
        {
            return 1337;
        }

        [[nodiscard]]
        constexpr std::string_view error(ADLTester const& /*opt*/)
        {
            return "Error";
        }
    }
}

TEST_CASE(
    "value customization point supports ADL.",
    "[customization-point]")
{
    constexpr dummy::ADLTester test{};

    STATIC_CHECK(1337 == gimo::detail::value(test));
}

TEST_CASE(
    "error customization point supports ADL.",
    "[customization-point]")
{
    constexpr dummy::ADLTester test{};

    STATIC_CHECK("Error" == gimo::detail::error(test));
}

namespace dummy
{
    namespace
    {
        struct TraitCPTester
        {
            [[nodiscard]]
            constexpr int operator*() const
            {
                return 42;
            }

            [[nodiscard]]
            constexpr std::string_view error() const
            {
                return "Member error.";
            }
        };
    }
}

template <>
struct gimo::traits<dummy::TraitCPTester>
{
    static constexpr int value(dummy::TraitCPTester const& /*obj*/)
    {
        return 1337;
    }

    static constexpr std::string_view error(dummy::TraitCPTester const& /*obj*/)
    {
        return "Error";
    }
};

TEST_CASE(
    "value customization point supports trait definition.",
    "[customization-point]")
{
    constexpr dummy::TraitCPTester test{};

    STATIC_CHECK(1337 == gimo::detail::value(test));
}

TEST_CASE(
    "error customization point supports trait definition.",
    "[customization-point]")
{
    constexpr dummy::TraitCPTester test{};

    STATIC_CHECK("Error" == gimo::detail::error(test));
}

namespace dummy
{
    namespace
    {
        struct MemberTester
        {
            [[nodiscard]]
            constexpr int operator*() const
            {
                return 42;
            }

            [[nodiscard]]
            constexpr std::string_view error() const
            {
                return "Member error.";
            }
        };
    }
}

TEST_CASE(
    "value and error customization points support members.",
    "[customization-point]")
{
    constexpr dummy::MemberTester test{};

    STATIC_CHECK(42 == gimo::detail::value(test));
    STATIC_CHECK("Member error." == gimo::detail::error(test));
}

namespace dummy
{
    namespace
    {
        struct TraitHasValue
        {
            [[nodiscard]]
            constexpr bool has_value() const noexcept
            {
                return false;
            }
        };

        struct MemberHasValue
        {
            [[nodiscard]]
            constexpr bool has_value() const noexcept
            {
                return true;
            }
        };

        struct ADLHasValue
        {
            [[nodiscard]]
            friend constexpr bool has_value(ADLHasValue const& /*obj*/) noexcept
            {
                return true;
            }
        };
    }
}

// The traits take precedence over the member.
template <>
struct gimo::traits<dummy::TraitHasValue>
{
    using category = gimo::category::fallible<void, int>;

    [[nodiscard]]
    static constexpr bool has_value(dummy::TraitHasValue const& /*obj*/) noexcept
    {
        return true;
    }
};

template <>
struct gimo::traits<dummy::MemberHasValue>
{
    using category = gimo::category::fallible<void, int>;
};

template <>
struct gimo::traits<dummy::ADLHasValue>
{
    using category = gimo::category::fallible<void, int>;
};

TEMPLATE_TEST_CASE(
    "has_value customization point supports traits, members and ADL (in that priority).",
    "[customization-point]",
    dummy::TraitHasValue,
    dummy::MemberHasValue,
    dummy::ADLHasValue)
{
    constexpr TestType test{};

    STATIC_CHECK(gimo::detail::has_value_testable<TestType>);
    STATIC_CHECK(gimo::detail::has_value_impl(gimo::detail::max_has_value_tag, test));
}

namespace dummy
{
    namespace
    {
        // The member takes precedence over ADL.
        struct MemberOverADL
        {
            [[nodiscard]]
            constexpr int operator*() const noexcept
            {
                return 42;
            }

            [[nodiscard]]
            constexpr std::string_view error() const noexcept
            {
                return "Member error.";
            }

            [[nodiscard]]
            constexpr bool has_value() const noexcept
            {
                return true;
            }

            [[nodiscard, maybe_unused]]
            friend constexpr int value(MemberOverADL const& /*obj*/) noexcept
            {
                return 1337;
            }

            [[nodiscard, maybe_unused]]
            friend constexpr std::string_view error(MemberOverADL const& /*obj*/) noexcept
            {
                return "ADL error.";
            }

            [[nodiscard, maybe_unused]]
            friend constexpr bool has_value(MemberOverADL const& /*obj*/) noexcept
            {
                return false;
            }
        };
    }
}

TEST_CASE(
    "The customization points prefer members over ADL.",
    "[customization-point]")
{
    constexpr dummy::MemberOverADL test{};

    STATIC_CHECK(42 == gimo::detail::value(test));
    STATIC_CHECK("Member error." == gimo::detail::error(test));
    STATIC_CHECK(gimo::detail::has_value_impl(gimo::detail::max_has_value_tag, test));
}

namespace dummy
{
    namespace
    {
        struct IntegralHasValue
        {
            [[nodiscard]]
            constexpr int has_value() const noexcept
            {
                return 1;
            }
        };

        struct NonBooleanHasValue
        {
            struct Result
            {
            };

            [[nodiscard]]
            constexpr Result has_value() const noexcept
            {
                return {};
            }
        };
    }
}

TEST_CASE(
    "The value-state is testable, if the has_value hook returns a boolean-testable result.",
    "[customization-point]")
{
    STATIC_CHECK(gimo::detail::has_value_testable<dummy::IntegralHasValue>);
    STATIC_CHECK_FALSE(gimo::detail::has_value_testable<dummy::NonBooleanHasValue>);
}

TEST_CASE(
    "The value and error are read in the value-category of the given type.",
    "[customization-point]")
{
    using gimo::detail::error_result_t;
    using gimo::detail::value_result_t;
    using gimo::testing::ExpectedFake;
    using gimo::testing::NullableFake;

    STATIC_CHECK(std::same_as<int&, value_result_t<NullableFake<int>&>>);
    STATIC_CHECK(std::same_as<int const&, value_result_t<NullableFake<int> const&>>);
    STATIC_CHECK(std::same_as<int&&, value_result_t<NullableFake<int>&&>>);
    STATIC_CHECK(std::same_as<int const&&, value_result_t<NullableFake<int> const&&>>);

    STATIC_CHECK(std::same_as<long&, error_result_t<ExpectedFake<int, long>&>>);
    STATIC_CHECK(std::same_as<long const&, error_result_t<ExpectedFake<int, long> const&>>);
    STATIC_CHECK(std::same_as<long&&, error_result_t<ExpectedFake<int, long>&&>>);
    STATIC_CHECK(std::same_as<long const&&, error_result_t<ExpectedFake<int, long> const&&>>);
}

TEST_CASE(
    "value_readable_as and error_readable_as require exactly the given type.",
    "[customization-point]")
{
    using gimo::detail::error_readable_as;
    using gimo::detail::value_readable_as;
    using gimo::testing::ExpectedFake;

    STATIC_CHECK(value_readable_as<ExpectedFake<int, long> const&, int>);
    STATIC_CHECK_FALSE(value_readable_as<ExpectedFake<int, long> const&, long>);
    STATIC_CHECK_FALSE(value_readable_as<ExpectedFake<int, long> const&, int&>);

    STATIC_CHECK(error_readable_as<ExpectedFake<int, long>&&, long>);
    STATIC_CHECK_FALSE(error_readable_as<ExpectedFake<int, long>&&, int>);

    STATIC_CHECK_FALSE(value_readable_as<ExpectedFake<void> const&, void>);
}

TEST_CASE(
    "value_t and error_t yield the types declared by the category.",
    "[concept]")
{
    using gimo::detail::error_t;
    using gimo::detail::value_t;
    using gimo::testing::ExpectedFake;
    using gimo::testing::NullableFake;

    STATIC_CHECK(std::same_as<int, value_t<NullableFake<int>>>);
    STATIC_CHECK(std::same_as<int, value_t<NullableFake<int> const&>>);
    STATIC_CHECK(std::same_as<int, value_t<ExpectedFake<int, long>&&>>);
    STATIC_CHECK(std::same_as<long, error_t<ExpectedFake<int, long>>>);
    STATIC_CHECK(std::is_void_v<value_t<ExpectedFake<void>>>);
    STATIC_CHECK(std::same_as<std::string, error_t<ExpectedFake<void>>>);
}
