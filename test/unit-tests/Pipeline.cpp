//          Copyright Dominic (DNKpp) Koepke 2025.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

// We disable assertions here on purpose so that they do not interfere with our expectations.
#undef GIMO_ASSERT
#define GIMO_ASSERT(condition, msg, ...) (void(0))

#include "test_commons.hpp"
#include "test_fakes.hpp"

#include <gimo/Pipeline.hpp>
#include <gimo/algorithm/and_then.hpp>

#include <concepts>
#include <functional>
#include <memory>
#include <type_traits>
#include <utility>

namespace
{
    struct NullableNull
    {
    };

    template <typename T>
    class NullableMock
    {
    public:
        NullableMock() = default;
        NullableMock(NullableMock&&) = default;
        NullableMock& operator=(NullableMock&&) = default;

        explicit(false) constexpr NullableMock([[maybe_unused]] NullableNull const null) noexcept
        {
        }

        inline static mimicpp::Mock<
            T&() &,
            T const&() const&,
            T && () &&,
            T const && () const&&>
            value{
                {.name = "NullableMock::value", .stacktraceSkip = 1u}
        };

        [[nodiscard]]
        constexpr T& operator*() &
        {
            return value();
        }

        [[nodiscard]]
        constexpr T const& operator*() const&
        {
            return value();
        }

        [[nodiscard]]
        constexpr T&& operator*() &&
        {
            return std::move(value)();
        }

        [[nodiscard]]
        constexpr T const&& operator*() const&&
        {
            return std::move(std::as_const(value))();
        }

        inline static mimicpp::Mock<bool() const> is_null{
            {.name = "NullableMock::is_null", .stacktraceSkip = 1u}
        };

        [[nodiscard]]
        constexpr bool operator==([[maybe_unused]] NullableNull const null) const
        {
            return is_null();
        }

        inline static mimicpp::Mock<void()> set_null{
            {.name = "NullableMock::set_null", .stacktraceSkip = 1u}
        };

        NullableMock& operator=([[maybe_unused]] NullableNull const null)
        {
            set_null();
            return *this;
        }
    };
}

template <typename T>
struct gimo::traits<NullableMock<T>>
{
    using category = gimo::category::nullable<T>;
    static constexpr NullableNull null{};
};

static_assert(gimo::nullable<NullableMock<int>>);

TEST_CASE(
    "Pipelines can be appended.",
    "[pipeline]")
{
    mimicpp::Mock<NullableMock<int>(float)> action1{};
    mimicpp::Mock<NullableMock<bool>(int)> action2{};

    NullableMock<float> nullable{};
    auto pipeline = gimo::and_then(std::ref(action1))
                  | gimo::and_then(std::ref(action2));
    STATIC_CHECK(gimo::processable_by<NullableMock<float>, decltype(pipeline)>);

    mimicpp::ScopedSequence sequence{};
    SECTION("When the nullable is null.")
    {
        sequence += NullableMock<float>::is_null.expect_call()
                and finally::returns(true);

        decltype(auto) result = pipeline(nullable);
        STATIC_CHECK(std::same_as<NullableMock<bool>, decltype(result)>);
    }

    SECTION("When nullable is not empty.")
    {
        sequence += NullableMock<float>::is_null.expect_call()
                and finally::returns(false);
        sequence += NullableMock<float>::value.expect_call()
                and finally::returns(42.f);
        sequence += action1.expect_call(42.f)
                and finally::returns_result_of([] { return NullableMock<int>{}; });

        SECTION("And the returned nullable is also not empty.")
        {
            sequence += NullableMock<int>::is_null.expect_call()
                    and finally::returns(false);
            sequence += std::move(NullableMock<int>::value).expect_call()
                    and finally::returns(1337);
            sequence += action2.expect_call(1337)
                    and finally::returns_result_of([] { return NullableMock<bool>{}; });

            decltype(auto) result = pipeline(nullable);
            STATIC_CHECK(std::same_as<NullableMock<bool>, decltype(result)>);
        }

        SECTION("And the returned nullable is null.")
        {
            sequence += NullableMock<int>::is_null.expect_call()
                    and finally::returns(true);

            decltype(auto) result = pipeline(nullable);
            STATIC_CHECK(std::same_as<NullableMock<bool>, decltype(result)>);
        }
    }
}

namespace
{
    struct replace_null_traits
    {
        template <gimo::observable Observable, typename Action, bool loud>
        [[nodiscard]]
        static consteval bool verify()
        {
            return std::is_invocable_r_v<std::remove_cvref_t<Observable>, Action>;
        }

        template <typename Action, gimo::observable Observable>
        [[nodiscard]]
        static constexpr Observable&& on_value(Action&& /*action*/, Observable&& opt)
        {
            return std::forward<Observable>(opt);
        }

        template <typename Action, gimo::observable Observable>
        [[nodiscard]]
        static constexpr std::remove_cvref_t<Observable> on_null(Action&& action, Observable&& /*opt*/)
        {
            return std::invoke(std::forward<Action>(action));
        }
    };

    template <typename Action>
    using replace_null_t = gimo::BasicAlgorithm<replace_null_traits, Action>;
}

TEST_CASE(
    "gimo::make_pipeline creates a pipeline from a custom algorithm.",
    "[pipeline]")
{
    using Nullable = gimo::testing::NullableFake<int>;

    auto action = [] { return Nullable{1337}; };
    auto const pipeline = gimo::make_pipeline(replace_null_t<decltype(action)>{action});
    STATIC_CHECK(std::same_as<gimo::Pipeline<replace_null_t<decltype(action)>> const, decltype(pipeline)>);
    STATIC_CHECK(gimo::processable_by<Nullable, decltype(pipeline)>);
    STATIC_CHECK(!gimo::processable_by<gimo::testing::NullableFake<float>, decltype(pipeline)>);

    CHECK(42 == *gimo::apply(Nullable{42}, pipeline));
    CHECK(1337 == *gimo::apply(Nullable{Nullable::null_t{}}, pipeline));

    SECTION("And it can be composed with other algorithms.")
    {
        auto const composed = gimo::and_then([](int const value) { return Nullable{value + 1}; })
                            | pipeline
                            | gimo::and_then([](int const value) { return Nullable{value * 2}; });

        CHECK(86 == *gimo::apply(Nullable{42}, composed));
        CHECK(2674 == *gimo::apply(Nullable{Nullable::null_t{}}, composed));
    }
}

TEST_CASE(
    "gimo::make_pipeline supports move-only actions.",
    "[pipeline]")
{
    using Nullable = gimo::testing::NullableFake<int>;

    auto action = [value = std::make_unique<int>(1337)] { return Nullable{*value}; };
    auto const pipeline = gimo::make_pipeline(replace_null_t<decltype(action)>{std::move(action)});

    CHECK(1337 == *gimo::apply(Nullable{Nullable::null_t{}}, pipeline));
}

TEST_CASE(
    "Pipelines are not directly constructible from their steps.",
    "[pipeline]")
{
    using Step = replace_null_t<gimo::testing::NullableFake<int> (*)()>;

    STATIC_CHECK(!std::constructible_from<gimo::Pipeline<Step>, Step>);
    STATIC_CHECK(!std::constructible_from<gimo::Pipeline<Step>, gimo::detail::step_storage<Step>>);
    STATIC_CHECK(!std::default_initializable<gimo::Pipeline<Step>>);
}

TEST_CASE(
    "Pipelines don't require additional space for empty actions.",
    "[pipeline]")
{
    using Nullable = gimo::testing::NullableFake<int>;

    auto const first = gimo::and_then([](int const value) { return Nullable{value + 1}; });
    auto const second = gimo::and_then([](int const value) { return Nullable{value + 2}; });
    auto const third = gimo::and_then([](int const value) { return Nullable{value + 3}; });
    STATIC_CHECK(1u == sizeof(first));
    STATIC_CHECK(1u == sizeof(first | second));
    STATIC_CHECK(1u == sizeof(first | second | third));

    auto const stateful = gimo::and_then([offset = 42](int const value) { return Nullable{value + offset}; });
    STATIC_CHECK(sizeof(int) == sizeof(stateful));
    STATIC_CHECK(sizeof(int) == sizeof(stateful | first | second));
    STATIC_CHECK(sizeof(int) == sizeof(first | stateful | second));
    STATIC_CHECK(sizeof(int) == sizeof(first | second | stateful));
}

TEST_CASE(
    "Pipelines can be nested in constant expressions, even if they share a step.",
    "[pipeline]")
{
    using Inner = gimo::testing::NullableFake<int>;
    using Outer = gimo::testing::NullableFake<Inner>;

    constexpr auto shared = gimo::and_then([]<typename T>(T const& value) { return gimo::testing::NullableFake<T>{value}; });
    constexpr auto increment = gimo::and_then([](int const value) { return Inner{value + 1}; });
    constexpr auto pipeline = shared
                            | gimo::and_then(shared | increment)
                            | increment;

    STATIC_CHECK(44 == *gimo::apply(Outer{Inner{42}}, pipeline));
}

TEST_CASE(
    "Pipelines can contain the same step multiple times.",
    "[pipeline]")
{
    using Nullable = gimo::testing::NullableFake<int>;

    SECTION("When the step is stateless.")
    {
        constexpr auto increment = gimo::and_then([](int const value) { return Nullable{value + 1}; });
        constexpr auto pipeline = increment | increment | increment;

        STATIC_CHECK(45 == *gimo::apply(Nullable{42}, pipeline));
        CHECK(45 == *gimo::apply(Nullable{42}, pipeline));
    }

    SECTION("When the steps have the same type, but different states.")
    {
        constexpr auto append_digit = [](int const digit) {
            return gimo::and_then([digit](int const value) { return Nullable{10 * value + digit}; });
        };
        constexpr auto pipeline = append_digit(1) | append_digit(2) | append_digit(3);
        STATIC_REQUIRE(std::same_as<decltype(append_digit(1)), decltype(append_digit(2))>);

        STATIC_CHECK(4123 == *gimo::apply(Nullable{4}, pipeline));
        CHECK(4123 == *gimo::apply(Nullable{4}, pipeline));
    }
}
