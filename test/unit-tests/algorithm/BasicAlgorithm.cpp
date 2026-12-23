//          Copyright Dominic (DNKpp) Koepke 2025-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

// We disable assertions here on purpose so that they do not interfere with our expectations.
#undef GIMO_ASSERT
#define GIMO_ASSERT(condition, msg, ...) (void(0))

#include "gimo/algorithm/BasicAlgorithm.hpp"

#include <concepts>
#include <functional>
#include <tuple>
#include <type_traits>
#include <utility>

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
    using category = next::category::nullable<T>;
    static constexpr NullableNull null{};
};

static_assert(gimo::nullable<NullableMock<int>>);

namespace
{
    struct TraitsMock
    {
        template <nullable Nullable, typename Action, bool loud>
        static consteval bool verify()
        {
            return true;
        }

        template <typename Action, nullable Nullable>
        inline static mimicpp::Mock<testing::NullableFake<int>(Action, Nullable) const> on_value_{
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
        inline static mimicpp::Mock<testing::NullableFake<int>(Action, Nullable) const> on_null_{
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
                    and finally::returns(testing::NullableFake<int>{1337});

            testing::NullableFake<int> const result = algorithm(Cast::cast(opt));
            CHECK(testing::NullableFake<int>{1337} == result);
        }

        SECTION("When algorithm is invoked as const lvalue-ref.")
        {
            sequence += TraitsMock::on_value_<ActionMock const&, ExpectedOptRef>.expect_call(_, matches::instance(opt))
                    and finally::returns(testing::NullableFake<int>{1337});

            testing::NullableFake<int> const result = std::as_const(algorithm)(Cast::cast(opt));
            CHECK(testing::NullableFake<int>{1337} == result);
        }

        SECTION("When algorithm is invoked as mutable rvalue-ref.")
        {
            sequence += TraitsMock::on_value_<ActionMock&&, ExpectedOptRef>.expect_call(_, matches::instance(opt))
                    and finally::returns(testing::NullableFake<int>{1337});

            testing::NullableFake<int> const result = std::move(algorithm)(Cast::cast(opt));
            CHECK(testing::NullableFake<int>{1337} == result);
        }

        SECTION("When algorithm is invoked as const rvalue-ref.")
        {
            sequence += TraitsMock::on_value_<ActionMock const&&, ExpectedOptRef>.expect_call(_, matches::instance(opt))
                    and finally::returns(testing::NullableFake<int>{1337});

            testing::NullableFake<int> const result = std::move(std::as_const(algorithm))(Cast::cast(opt));
            CHECK(testing::NullableFake<int>{1337} == result);
        }
    }

    SECTION("When nullable is empty.")
    {
        sequence += opt.is_null.expect_call()
                and finally::returns(true);

        SECTION("When algorithm is invoked as mutable lvalue-ref.")
        {
            sequence += TraitsMock::on_null_<ActionMock&, ExpectedOptRef>.expect_call(_, matches::instance(opt))
                    and finally::returns(testing::NullableFake<int>{1337});

            testing::NullableFake<int> const result = algorithm(Cast::cast(opt));
            CHECK(testing::NullableFake<int>{1337} == result);
        }

        SECTION("When algorithm is invoked as const lvalue-ref.")
        {
            sequence += TraitsMock::on_null_<ActionMock const&, ExpectedOptRef>.expect_call(_, matches::instance(opt))
                    and finally::returns(testing::NullableFake<int>{1337});

            testing::NullableFake<int> const result = std::as_const(algorithm)(Cast::cast(opt));
            CHECK(testing::NullableFake<int>{1337} == result);
        }

        SECTION("When algorithm is invoked as mutable rvalue-ref.")
        {
            sequence += TraitsMock::on_null_<ActionMock&&, ExpectedOptRef>.expect_call(_, matches::instance(opt))
                    and finally::returns(testing::NullableFake<int>{1337});

            testing::NullableFake<int> const result = std::move(algorithm)(Cast::cast(opt));
            CHECK(testing::NullableFake<int>{1337} == result);
        }

        SECTION("When algorithm is invoked as const rvalue-ref.")
        {
            sequence += TraitsMock::on_null_<ActionMock const&&, ExpectedOptRef>.expect_call(_, matches::instance(opt))
                    and finally::returns(testing::NullableFake<int>{1337});

            testing::NullableFake<int> const result = std::move(std::as_const(algorithm))(Cast::cast(opt));
            CHECK(testing::NullableFake<int>{1337} == result);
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
                and finally::returns(testing::NullableFake<int>{1337});

        testing::NullableFake<int> const result = algorithm.on_value(with_qualification::cast(opt));
        CHECK(testing::NullableFake<int>{1337} == result);
    }

    SECTION("When algorithm is invoked as const lvalue-ref.")
    {
        sequence += TraitsMock::on_value_<ActionMock const&, ExpectedOptRef>.expect_call(_, matches::instance(opt))
                and finally::returns(testing::NullableFake<int>{1337});

        testing::NullableFake<int> const result = std::as_const(algorithm).on_value(with_qualification::cast(opt));
        CHECK(testing::NullableFake<int>{1337} == result);
    }

    SECTION("When algorithm is invoked as mutable rvalue-ref.")
    {
        sequence += TraitsMock::on_value_<ActionMock&&, ExpectedOptRef>.expect_call(_, matches::instance(opt))
                and finally::returns(testing::NullableFake<int>{1337});

        testing::NullableFake<int> const result = std::move(algorithm).on_value(with_qualification::cast(opt));
        CHECK(testing::NullableFake<int>{1337} == result);
    }

    SECTION("When algorithm is invoked as const rvalue-ref.")
    {
        sequence += TraitsMock::on_value_<ActionMock const&&, ExpectedOptRef>.expect_call(_, matches::instance(opt))
                and finally::returns(testing::NullableFake<int>{1337});

        testing::NullableFake<int> const result = std::move(std::as_const(algorithm)).on_value(with_qualification::cast(opt));
        CHECK(testing::NullableFake<int>{1337} == result);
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
                and finally::returns(testing::NullableFake<int>{1337});

        testing::NullableFake<int> const result = algorithm.on_null(with_qualification::cast(opt));
        CHECK(testing::NullableFake<int>{1337} == result);
    }

    SECTION("When algorithm is invoked as const lvalue-ref.")
    {
        sequence += TraitsMock::on_null_<ActionMock const&, ExpectedOptRef>.expect_call(_, matches::instance(opt))
                and finally::returns(testing::NullableFake<int>{1337});

        testing::NullableFake<int> const result = std::as_const(algorithm).on_null(with_qualification::cast(opt));
        CHECK(testing::NullableFake<int>{1337} == result);
    }

    SECTION("When algorithm is invoked as mutable rvalue-ref.")
    {
        sequence += TraitsMock::on_null_<ActionMock&&, ExpectedOptRef>.expect_call(_, matches::instance(opt))
                and finally::returns(testing::NullableFake<int>{1337});

        testing::NullableFake<int> const result = std::move(algorithm).on_null(with_qualification::cast(opt));
        CHECK(testing::NullableFake<int>{1337} == result);
    }

    SECTION("When algorithm is invoked as const rvalue-ref.")
    {
        sequence += TraitsMock::on_null_<ActionMock const&&, ExpectedOptRef>.expect_call(_, matches::instance(opt))
                and finally::returns(testing::NullableFake<int>{1337});

        testing::NullableFake<int> const result = std::move(std::as_const(algorithm)).on_null(with_qualification::cast(opt));
        CHECK(testing::NullableFake<int>{1337} == result);
    }
}

namespace
{
    using Nullable = testing::NullableFake<int>;

    /**
     * \brief Yields the input itself on both paths.
     */
    template <state afterValue, state afterNull>
    struct ForwardingTraits
    {
        static constexpr state state_after_value = afterValue;
        static constexpr state state_after_null = afterNull;

        template <nullable Input, typename Action, bool loud>
        static consteval bool verify()
        {
            return true;
        }

        template <typename Action, nullable Input>
        static constexpr Input&& on_value(Action&& /*action*/, Input&& input)
        {
            return std::forward<Input>(input);
        }

        template <typename Action, nullable Input>
        static constexpr Input&& on_null(Action&& /*action*/, Input&& input)
        {
            return std::forward<Input>(input);
        }
    };

    /**
     * \brief Yields the result of the action as a new object on both paths.
     */
    struct CreatingTraits
    {
        template <nullable Input, typename Action, bool loud>
        static consteval bool verify()
        {
            return true;
        }

        template <typename Action, nullable Input>
        static constexpr std::invoke_result_t<Action> on_value(Action&& action, Input&& /*input*/)
        {
            return std::invoke(std::forward<Action>(action));
        }

        template <typename Action, nullable Input>
        static constexpr std::invoke_result_t<Action> on_null(Action&& action, Input&& /*input*/)
        {
            return std::invoke(std::forward<Action>(action));
        }
    };

    /**
     * \brief Yields the input itself on the value path, but a new object on the null path.
     */
    struct MixedTraits
    {
        template <nullable Input, typename Action, bool loud>
        static consteval bool verify()
        {
            return true;
        }

        template <typename Action, nullable Input>
        static constexpr Input&& on_value(Action&& /*action*/, Input&& input)
        {
            return std::forward<Input>(input);
        }

        template <typename Action, nullable Input>
        static constexpr std::invoke_result_t<Action> on_null(Action&& action, Input&& /*input*/)
        {
            return std::invoke(std::forward<Action>(action));
        }
    };

    template <state expected, typename Step>
    [[nodiscard]]
    auto& entry_point(Step& step)
    {
        if constexpr (expected == state::value)
        {
            return step.on_value_;
        }
        else if constexpr (expected == state::null)
        {
            return step.on_null_;
        }
        else
        {
            return step.on_unknown_;
        }
    }

    using state_list = std::tuple<
        std::integral_constant<state, state::unknown>,
        std::integral_constant<state, state::value>,
        std::integral_constant<state, state::null>>;
}

TEMPLATE_LIST_TEST_CASE(
    "BasicAlgorithm invokes the next step according to the declared state.",
    "[algorithm]",
    state_list)
{
    constexpr state declared = TestType::value;

    testing::StepMock<int, Nullable> next{};
    testing::RemainingSteps rest{};

    SECTION("When the value path is taken.")
    {
        // The other path declares something different, so that a mix-up is detected.
        constexpr state other = declared == state::unknown ? state::null : state::unknown;
        BasicAlgorithm<ForwardingTraits<declared, other>, std::identity> const algorithm{};
        Nullable input{42};

        SCOPED_EXP entry_point<declared>(next).expect_call(matches::type<Nullable&>, matches::instance(rest))
            and expect::arg<0>(matches::instance(input))
            and expect::times(2)
            and finally::returns(1337);

        CHECK(1337 == algorithm(input, next, rest));
        CHECK(1337 == algorithm.on_value(input, next, rest));
    }

    SECTION("When the null path is taken.")
    {
        constexpr state other = declared == state::unknown ? state::value : state::unknown;
        BasicAlgorithm<ForwardingTraits<other, declared>, std::identity> const algorithm{};
        Nullable input{next::detail::null_v<Nullable>};

        SCOPED_EXP entry_point<declared>(next).expect_call(matches::type<Nullable&>, matches::instance(rest))
            and expect::arg<0>(matches::instance(input))
            and expect::times(2)
            and finally::returns(1337);

        CHECK(1337 == algorithm(input, next, rest));
        CHECK(1337 == algorithm.on_null(input, next, rest));
    }
}

TEMPLATE_LIST_TEST_CASE(
    "BasicAlgorithm passes on a forwarded input and all steps as-is.",
    "[algorithm]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;
    using InputRef = with_qualification::template type<Nullable>;
    using RestRef = with_qualification::template type<testing::RemainingSteps>;

    BasicAlgorithm<ForwardingTraits<state::value, state::null>, std::identity> const algorithm{};
    testing::StepMock<int, Nullable, RestRef> next{};
    testing::RemainingSteps rest{};

    SECTION("When input has a value.")
    {
        Nullable input{42};

        SCOPED_EXP with_qualification::cast(next.on_value_).expect_call(matches::type<InputRef>, matches::instance(rest))
            and expect::arg<0>(matches::instance(input))
            and finally::returns(1337);

        CHECK(1337 == algorithm(with_qualification::cast(input), with_qualification::cast(next), with_qualification::cast(rest)));
    }

    SECTION("When input is empty.")
    {
        Nullable input{next::detail::null_v<Nullable>};

        SCOPED_EXP with_qualification::cast(next.on_null_).expect_call(matches::type<InputRef>, matches::instance(rest))
            and expect::arg<0>(matches::instance(input))
            and finally::returns(1337);

        CHECK(1337 == algorithm(with_qualification::cast(input), with_qualification::cast(next), with_qualification::cast(rest)));
    }
}

TEST_CASE(
    "BasicAlgorithm passes on a new object as rvalue without moving it.",
    "[algorithm][move]")
{
    using Result = testing::NullableFake<testing::Tracked>;

    // The returned object is a fresh instance without any relocation-expectations,
    // thus any move of it will be reported as a violation.
    auto action = [] { return Result{42}; };
    BasicAlgorithm<CreatingTraits, decltype(action)> const algorithm{action};
    testing::StepMock<int, Result> next{};
    testing::RemainingSteps rest{};

    SCOPED_EXP next.on_unknown_.expect_call(matches::type<Result&&>, matches::instance(rest))
        and finally::returns(1337);

    SECTION("When input has a value.")
    {
        CHECK(1337 == algorithm(Nullable{1337}, next, rest));
    }

    SECTION("When input is empty.")
    {
        CHECK(1337 == algorithm(Nullable{next::detail::null_v<Nullable>}, next, rest));
    }
}

TEST_CASE(
    "detail::common_output_t is the common reference-type of both paths.",
    "[algorithm]")
{
    SECTION("When both paths yield the same.")
    {
        STATIC_CHECK(std::same_as<int&&, detail::common_output_t<int, int>>);
        STATIC_CHECK(std::same_as<int&, detail::common_output_t<int&, int&>>);
        STATIC_CHECK(std::same_as<int const&, detail::common_output_t<int const&, int const&>>);
        STATIC_CHECK(std::same_as<int&&, detail::common_output_t<int&&, int&&>>);
        STATIC_CHECK(std::same_as<int const&&, detail::common_output_t<int const&&, int const&&>>);
    }

    SECTION("When one path yields a reference and the other one a new object.")
    {
        STATIC_CHECK(std::same_as<int const&, detail::common_output_t<int&, int>>);
        STATIC_CHECK(std::same_as<int const&, detail::common_output_t<int const&, int>>);
        STATIC_CHECK(std::same_as<int&&, detail::common_output_t<int&&, int>>);
        STATIC_CHECK(std::same_as<int const&&, detail::common_output_t<int const&&, int>>);
    }
}

TEMPLATE_LIST_TEST_CASE(
    "BasicAlgorithm passes on the same type on both paths, even if they yield different value-categories.",
    "[algorithm][move]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;
    using Input = testing::NullableFake<testing::Tracked>;
    using Output = detail::common_output_t<typename with_qualification::template type<Input>, Input>;

    // Neither the input nor the returned object have any relocation-expectations,
    // thus any move of them will be reported as a violation.
    auto action = [] { return Input{42}; };
    BasicAlgorithm<MixedTraits, decltype(action)> const algorithm{action};
    testing::StepMock<int, Input> next{};
    testing::RemainingSteps rest{};

    SECTION("When the input itself is passed on.")
    {
        Input input{1337};

        SCOPED_EXP next.on_unknown_.expect_call(matches::type<Output>, matches::instance(rest))
            and expect::arg<0>(matches::instance(input))
            and finally::returns(1337);

        CHECK(1337 == algorithm(with_qualification::cast(input), next, rest));
    }

    SECTION("When a new object is passed on.")
    {
        Input input{next::detail::null_v<Input>};

        SCOPED_EXP next.on_unknown_.expect_call(matches::type<Output>, matches::instance(rest))
            and finally::returns(1337);

        CHECK(1337 == algorithm(with_qualification::cast(input), next, rest));
    }
}
