//           Copyright Dominic (DNKpp) Koepke 2025.
//  Distributed under the Boost Software License, Version 1.0.
//     (See accompanying file LICENSE_1_0.txt or copy at
//           https://www.boost.org/LICENSE_1_0.txt)

#include "gimo/algorithm/BasicAlgorithm.hpp"
#include "gimo_ext/StdOptional.hpp"

#include "../unit-tests/TestCommons.hpp"

using namespace gimo;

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

        mimicpp::Mock<
            T&()&,
            T const&() const&,
            T && ()&&,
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

        mimicpp::Mock<bool() const> is_null{
            {.name = "NullableMock::is_null", .stacktraceSkip = 1u}
        };

        [[nodiscard]]
        constexpr bool operator==([[maybe_unused]] NullableNull const null) const
        {
            return is_null();
        }

        mimicpp::Mock<void()> set_null{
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
    static constexpr NullableNull null{};
};

static_assert(gimo::nullable<NullableMock<int>>);

namespace
{
    struct TraitsMock
    {
        template <nullable Nullable, typename Action>
        static constexpr bool is_applicable_on = true;

        template <typename Action, nullable Nullable>
        inline static mimicpp::Mock<std::optional<int>(Action, Nullable) const> on_value_{
            {"TraitsMock::on_value", 1u}
        };

        template <typename Action, nullable Nullable>
        [[nodiscard]]
        static constexpr auto on_value(Action&& action, Nullable&& opt)
        {
            return on_value_<Action&&, Nullable&&>(
                std::forward<Action>(action),
                std::forward<Nullable>(opt));
        }

        template <typename Action, nullable Nullable>
        inline static mimicpp::Mock<std::optional<int>(Action, Nullable) const> on_null_{
            {"TraitsMock::on_null", 1u}
        };

        template <typename Action, nullable Nullable>
        [[nodiscard]]
        static constexpr auto on_null(Action&& action, Nullable&& opt)
        {
            return on_null_<Action&&, Nullable&&>(
                std::forward<Action>(action),
                std::forward<Nullable>(opt));
        }
    };

    struct StatefulTraits
    {
        static constexpr state state_after_value = state::null;
        static constexpr state state_after_null = state::value;
        static constexpr bool is_terminal = true;
    };
}

TEST_CASE(
    "Traits may declare the state of their results and whether they are terminal.",
    "[algorithm]")
{
    SECTION("When nothing is declared, the state is unknown and the algorithm is not terminal.")
    {
        STATIC_CHECK(state::unknown == detail::state_after_value_v<TraitsMock>);
        STATIC_CHECK(state::unknown == detail::state_after_null_v<TraitsMock>);
        STATIC_CHECK(!detail::is_terminal_v<TraitsMock>);
    }

    SECTION("When declared, the declaration is used.")
    {
        STATIC_CHECK(state::null == detail::state_after_value_v<StatefulTraits>);
        STATIC_CHECK(state::value == detail::state_after_null_v<StatefulTraits>);
        STATIC_CHECK(detail::is_terminal_v<StatefulTraits>);
    }
}

TEMPLATE_LIST_TEST_CASE(
    "BasicAlgorithm::operator() propagates the nullable as-is.",
    "[algorithm]",
    testing::with_qualification_list)
{
    using matches::_;

    using ActionMock = mimicpp::Mock<void()>;
    BasicAlgorithm<TraitsMock, ActionMock> algorithm{};
    NullableMock<int> opt{};
    mimicpp::ScopedSequence sequence{};

    using Cast = TestType;
    using ExpectedOptRef = Cast::template type<NullableMock<int>>;

    SECTION("When nullable contains a value.")
    {
        sequence += opt.is_null.expect_call()
                and finally::returns(false);

        SECTION("When algorithm is invoked as mutable lvalue-ref.")
        {
            sequence += TraitsMock::on_value_<ActionMock&, ExpectedOptRef>.expect_call(_, matches::instance(opt))
                    and finally::returns(1337);

            std::optional<int> const result = algorithm(Cast::cast(opt));
            CHECK(1337 == result);
        }

        SECTION("When algorithm is invoked as const lvalue-ref.")
        {
            sequence += TraitsMock::on_value_<ActionMock const&, ExpectedOptRef>.expect_call(_, matches::instance(opt))
                    and finally::returns(1337);

            std::optional<int> const result = std::as_const(algorithm)(Cast::cast(opt));
            CHECK(1337 == result);
        }

        SECTION("When algorithm is invoked as mutable rvalue-ref.")
        {
            sequence += TraitsMock::on_value_<ActionMock&&, ExpectedOptRef>.expect_call(_, matches::instance(opt))
                    and finally::returns(1337);

            std::optional<int> const result = std::move(algorithm)(Cast::cast(opt));
            CHECK(1337 == result);
        }

        SECTION("When algorithm is invoked as const rvalue-ref.")
        {
            sequence += TraitsMock::on_value_<ActionMock const&&, ExpectedOptRef>.expect_call(_, matches::instance(opt))
                    and finally::returns(1337);

            std::optional<int> const result = std::move(std::as_const(algorithm))(Cast::cast(opt));
            CHECK(1337 == result);
        }
    }

    SECTION("When nullable is empty.")
    {
        sequence += opt.is_null.expect_call()
                and finally::returns(true);

        SECTION("When algorithm is invoked as mutable lvalue-ref.")
        {
            sequence += TraitsMock::on_null_<ActionMock&, ExpectedOptRef>.expect_call(_, matches::instance(opt))
                    and finally::returns(1337);

            std::optional<int> const result = algorithm(Cast::cast(opt));
            CHECK(1337 == result);
        }

        SECTION("When algorithm is invoked as const lvalue-ref.")
        {
            sequence += TraitsMock::on_null_<ActionMock const&, ExpectedOptRef>.expect_call(_, matches::instance(opt))
                    and finally::returns(1337);

            std::optional<int> const result = std::as_const(algorithm)(Cast::cast(opt));
            CHECK(1337 == result);
        }

        SECTION("When algorithm is invoked as mutable rvalue-ref.")
        {
            sequence += TraitsMock::on_null_<ActionMock&&, ExpectedOptRef>.expect_call(_, matches::instance(opt))
                    and finally::returns(1337);

            std::optional<int> const result = std::move(algorithm)(Cast::cast(opt));
            CHECK(1337 == result);
        }

        SECTION("When algorithm is invoked as const rvalue-ref.")
        {
            sequence += TraitsMock::on_null_<ActionMock const&&, ExpectedOptRef>.expect_call(_, matches::instance(opt))
                    and finally::returns(1337);

            std::optional<int> const result = std::move(std::as_const(algorithm))(Cast::cast(opt));
            CHECK(1337 == result);
        }
    }
}

TEMPLATE_LIST_TEST_CASE(
    "BasicAlgorithm::on_value propagates the nullable as-is to Traits::on_value.",
    "[algorithm]",
    testing::with_qualification_list)
{
    using matches::_;

    using ActionMock = mimicpp::Mock<void()>;
    BasicAlgorithm<TraitsMock, ActionMock> algorithm{};
    NullableMock<int> opt{};
    mimicpp::ScopedSequence sequence{};

    using with_qualification = TestType;
    using ExpectedOptRef = with_qualification::template type<NullableMock<int>>;

    SECTION("When algorithm is invoked as mutable lvalue-ref.")
    {
        sequence += TraitsMock::on_value_<ActionMock&, ExpectedOptRef>.expect_call(_, matches::instance(opt))
                and finally::returns(1337);

        std::optional<int> const result = algorithm.on_value(with_qualification::cast(opt));
        CHECK(1337 == result);
    }

    SECTION("When algorithm is invoked as const lvalue-ref.")
    {
        sequence += TraitsMock::on_value_<ActionMock const&, ExpectedOptRef>.expect_call(_, matches::instance(opt))
                and finally::returns(1337);

        std::optional<int> const result = std::as_const(algorithm).on_value(with_qualification::cast(opt));
        CHECK(1337 == result);
    }

    SECTION("When algorithm is invoked as mutable rvalue-ref.")
    {
        sequence += TraitsMock::on_value_<ActionMock&&, ExpectedOptRef>.expect_call(_, matches::instance(opt))
                and finally::returns(1337);

        std::optional<int> const result = std::move(algorithm).on_value(with_qualification::cast(opt));
        CHECK(1337 == result);
    }

    SECTION("When algorithm is invoked as const rvalue-ref.")
    {
        sequence += TraitsMock::on_value_<ActionMock const&&, ExpectedOptRef>.expect_call(_, matches::instance(opt))
                and finally::returns(1337);

        std::optional<int> const result = std::move(std::as_const(algorithm)).on_value(with_qualification::cast(opt));
        CHECK(1337 == result);
    }
}

TEMPLATE_LIST_TEST_CASE(
    "BasicAlgorithm::on_null propagates the nullable as-is to Traits::on_null.",
    "[algorithm]",
    testing::with_qualification_list)
{
    using matches::_;

    using ActionMock = mimicpp::Mock<void()>;
    BasicAlgorithm<TraitsMock, ActionMock> algorithm{};
    NullableMock<int> opt{};
    mimicpp::ScopedSequence sequence{};

    using with_qualification = TestType;
    using ExpectedOptRef = with_qualification::template type<NullableMock<int>>;

    SECTION("When algorithm is invoked as mutable lvalue-ref.")
    {
        sequence += TraitsMock::on_null_<ActionMock&, ExpectedOptRef>.expect_call(_, matches::instance(opt))
                and finally::returns(1337);

        std::optional<int> const result = algorithm.on_null(with_qualification::cast(opt));
        CHECK(1337 == result);
    }

    SECTION("When algorithm is invoked as const lvalue-ref.")
    {
        sequence += TraitsMock::on_null_<ActionMock const&, ExpectedOptRef>.expect_call(_, matches::instance(opt))
                and finally::returns(1337);

        std::optional<int> const result = std::as_const(algorithm).on_null(with_qualification::cast(opt));
        CHECK(1337 == result);
    }

    SECTION("When algorithm is invoked as mutable rvalue-ref.")
    {
        sequence += TraitsMock::on_null_<ActionMock&&, ExpectedOptRef>.expect_call(_, matches::instance(opt))
                and finally::returns(1337);

        std::optional<int> const result = std::move(algorithm).on_null(with_qualification::cast(opt));
        CHECK(1337 == result);
    }

    SECTION("When algorithm is invoked as const rvalue-ref.")
    {
        sequence += TraitsMock::on_null_<ActionMock const&&, ExpectedOptRef>.expect_call(_, matches::instance(opt))
                and finally::returns(1337);

        std::optional<int> const result = std::move(std::as_const(algorithm)).on_null(with_qualification::cast(opt));
        CHECK(1337 == result);
    }
}
