//          Copyright Dominic (DNKpp) Koepke 2025-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "gimo/algorithm/OrElse.hpp"

#include <memory>
#include <optional>

#include "TestCommons.hpp"

using namespace gimo;

namespace
{
    using Nullable = testing::NullableFake<int>;
}

TEMPLATE_LIST_TEST_CASE(
    "or_else algorithm invokes its action only when the input has no value.",
    "[algorithm]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;

    mimicpp::Mock<
        Nullable()&,
        Nullable() const&,
        Nullable()&&,
        Nullable() const&&>
        action{};

    using Algorithm = detail::or_else_t<decltype(action)>;
    STATIC_REQUIRE(gimo::applicable_to<Nullable, typename with_qualification::template type<Algorithm>>);

    SECTION("When input has no value, the action is invoked.")
    {
        constexpr Nullable opt{null_v<Nullable>};

        SCOPED_EXP with_qualification::cast(action).expect_call()
            and finally::returns(Nullable{42});

        Algorithm orElse{std::move(action)};
        decltype(auto) result = with_qualification::cast(orElse)(opt);
        STATIC_REQUIRE(std::same_as<Nullable, decltype(result)>);
        REQUIRE(result);
        CHECK(42 == *result);
    }

    SECTION("When input has a value, the action is not invoked.")
    {
        Algorithm orElse{std::move(action)};
        constexpr Nullable opt{1337};

        decltype(auto) result = with_qualification::cast(orElse)(opt);
        STATIC_REQUIRE(std::same_as<Nullable, decltype(result)>);
        REQUIRE(result);
        CHECK(1337 == *result);
    }
}

TEMPLATE_LIST_TEST_CASE(
    "or_else algorithm accepts nullables with any cv-ref qualification.",
    "[algorithm]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;

    mimicpp::Mock<Nullable() const> const action{};

    using Algorithm = detail::or_else_t<decltype(std::cref(action))>;
    STATIC_REQUIRE(gimo::applicable_to<typename with_qualification::template type<Nullable>, Algorithm const&>);

    Algorithm const orElse{std::cref(action)};

    SECTION("When input has no value, the action is invoked.")
    {
        Nullable opt{null_v<Nullable>};

        SCOPED_EXP action.expect_call()
            and finally::returns(Nullable{42});

        decltype(auto) result = orElse(with_qualification::cast(opt));
        STATIC_REQUIRE(std::same_as<Nullable, decltype(result)>);
        REQUIRE(result);
        CHECK(42 == *result);
    }

    SECTION("When input has a value, the action is not invoked and the input is forwarded.")
    {
        Nullable opt{1337};

        decltype(auto) result = orElse(with_qualification::cast(opt));
        STATIC_REQUIRE(std::same_as<Nullable, decltype(result)>);
        REQUIRE(result);
        CHECK(1337 == *result);
    }
}

TEMPLATE_LIST_TEST_CASE(
    "or_else algorithm forwards additional steps as-is.",
    "[algorithm]",
    testing::with_qualification_list)
{
    using matches::_;
    using with_qualification = TestType;

    auto const step0 = detail::or_else_t<decltype([] { return Nullable{43}; })>{};
    using StepMock = testing::AlgorithmMock<std::identity>;
    using StepRef = with_qualification::template type<StepMock>;
    using ActionRef = with_qualification::template type<std::identity>;
    StepMock step1{};
    StepMock step2{};

    SECTION("When input has a value.")
    {
        auto& on_value = testing::AlgorithmMockTraits::on_value_<ActionRef, Nullable&&, StepRef>;
        SCOPED_EXP on_value.expect_call(_, Nullable{42}, matches::instance(step2))
            and finally::returns(1337);

        decltype(auto) result = std::invoke(
            step0,
            Nullable{42},
            with_qualification::cast(step1),
            with_qualification::cast(step2));
        STATIC_REQUIRE(std::same_as<std::optional<int>, decltype(result)>);
        CHECK(1337 == result);
    }

    SECTION("When input is empty.")
    {
        auto& on_value = testing::AlgorithmMockTraits::on_value_<ActionRef, Nullable&&, StepRef>;
        SCOPED_EXP on_value.expect_call(_, Nullable{43}, matches::instance(step2))
            and finally::returns(1337);

        decltype(auto) result = std::invoke(
            step0,
            Nullable{null_v<Nullable>},
            with_qualification::cast(step1),
            with_qualification::cast(step2));
        STATIC_REQUIRE(std::same_as<std::optional<int>, decltype(result)>);
        CHECK(1337 == result);
    }
}

TEMPLATE_LIST_TEST_CASE(
    "or_else algorithm supports expected_like types.",
    "[algorithm]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;

    mimicpp::Mock<
        testing::ExpectedFake<int>()&,
        testing::ExpectedFake<int>() const&,
        testing::ExpectedFake<int>()&&,
        testing::ExpectedFake<int>() const&&>
        action{};

    using Algorithm = detail::or_else_t<decltype(action)>;
    STATIC_REQUIRE(gimo::applicable_to<testing::ExpectedFake<int>, typename with_qualification::template type<Algorithm>>);

    SECTION("When input holds an error, the action is invoked.")
    {
        auto const expected = testing::ExpectedFake<int>::from_error("An error.");

        SCOPED_EXP with_qualification::cast(action).expect_call()
            and finally::returns(42);

        Algorithm orElse{std::move(action)};
        decltype(auto) result = std::invoke(with_qualification::cast(orElse), expected);
        STATIC_REQUIRE(std::same_as<testing::ExpectedFake<int>, decltype(result)>);
        CHECK(42 == *result);
    }

    SECTION("When input holds a value, it is forwarded as-is.")
    {
        testing::ExpectedFake const expected{1337};
        Algorithm orElse{std::move(action)};

        decltype(auto) result = std::invoke(with_qualification::cast(orElse), expected);
        STATIC_REQUIRE(std::same_as<testing::ExpectedFake<int>, decltype(result)>);
        CHECK(1337 == *result);
    }
}

TEMPLATE_LIST_TEST_CASE(
    "gimo::or_else creates an appropriate pipeline.",
    "[algorithm]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;

    mimicpp::Mock<Nullable() const> const inner{};
    auto action = [&] { return inner(); };
    using DummyAction = decltype(action);

    decltype(auto) pipeline = or_else(with_qualification::cast(action));
    STATIC_CHECK(std::same_as<Pipeline<detail::or_else_t<DummyAction>>, decltype(pipeline)>);
    STATIC_CHECK(gimo::applicable_to<Nullable, detail::or_else_t<DummyAction>>);
    STATIC_CHECK(gimo::processable_by<Nullable, decltype(pipeline)>);

    SCOPED_EXP inner.expect_call()
        and finally::returns(1337);
    CHECK(1337 == *pipeline.apply(Nullable{null_v<Nullable>}));
}

TEST_CASE(
    "gimo::or_else accepts actions returning void.",
    "[algorithm]")
{
    mimicpp::Mock<void()> action{};
    auto const pipeline = or_else(std::ref(action));

    SECTION("When a value is contained, the action is not invoked.")
    {
        CHECK(1337 == *pipeline.apply(Nullable{1337}));
    }

    SECTION("When no value is contained, the action is invoked and null is returned.")
    {
        SCOPED_EXP action.expect_call();
        CHECK(!pipeline.apply(Nullable{null_v<Nullable>}));
    }
}

TEST_CASE(
    "gimo::or_else with void action forwards the error of expected_like types.",
    "[algorithm]")
{
    mimicpp::Mock<void()> action{};
    auto const pipeline = or_else(std::ref(action));

    SECTION("When a value is contained, the action is not invoked.")
    {
        testing::ExpectedFake<int> const expected{1337};

        decltype(auto) result = pipeline.apply(expected);
        STATIC_REQUIRE(std::same_as<testing::ExpectedFake<int>, decltype(result)>);
        CHECK(1337 == *result);
    }

    SECTION("When an error is contained, the action is invoked and the error is forwarded.")
    {
        auto const expected = testing::ExpectedFake<int>::from_error("An error.");

        SCOPED_EXP action.expect_call();
        decltype(auto) result = pipeline.apply(expected);
        STATIC_REQUIRE(std::same_as<testing::ExpectedFake<int>, decltype(result)>);
        REQUIRE(!result);
        CHECK("An error." == result.error());
    }

    SECTION("When an error is contained in an rvalue, the action is invoked and the error is forwarded.")
    {
        SCOPED_EXP action.expect_call();
        decltype(auto) result = pipeline.apply(testing::ExpectedFake<int>::from_error("An error."));
        STATIC_REQUIRE(std::same_as<testing::ExpectedFake<int>, decltype(result)>);
        REQUIRE(!result);
        CHECK("An error." == result.error());
    }
}

namespace
{
    template <typename Result>
    struct ReturnAs
    {
        Result operator()() const;
    };
}

TEST_CASE(
    "or_else algorithm is only applicable, if the action returns void, the same nullable-type or a nullable with the same value-type.",
    "[algorithm]")
{
    using Opt = Nullable;

    SECTION("Actions returning void or the exact same nullable-type are accepted.")
    {
        STATIC_CHECK(gimo::applicable_to<Opt, detail::or_else_t<ReturnAs<void>>>);
        STATIC_CHECK(gimo::applicable_to<Opt, detail::or_else_t<ReturnAs<Opt>>>);
    }

    SECTION("Actions returning a different nullable-type with the same value-type are accepted.")
    {
        STATIC_CHECK(gimo::applicable_to<Opt, detail::or_else_t<ReturnAs<testing::ExpectedFake<int>>>>);
        STATIC_CHECK(gimo::applicable_to<testing::ExpectedFake<int>, detail::or_else_t<ReturnAs<Opt>>>);
    }

    SECTION("Actions returning a nullable with a different value-type are rejected.")
    {
        STATIC_CHECK(!gimo::applicable_to<Opt, detail::or_else_t<ReturnAs<testing::NullableFake<long>>>>);
        STATIC_CHECK(!gimo::applicable_to<Opt, detail::or_else_t<ReturnAs<testing::ExpectedFake<float>>>>);
    }

    SECTION("Actions returning a non-nullable are rejected.")
    {
        STATIC_CHECK(!gimo::applicable_to<Opt, detail::or_else_t<ReturnAs<int>>>);
    }

    SECTION("Actions returning a qualified type are rejected.")
    {
        STATIC_CHECK(!gimo::applicable_to<Opt, detail::or_else_t<ReturnAs<Opt&>>>);
        STATIC_CHECK(!gimo::applicable_to<Opt, detail::or_else_t<ReturnAs<Opt const&>>>);
        STATIC_CHECK(!gimo::applicable_to<Opt, detail::or_else_t<ReturnAs<Opt&&>>>);
        STATIC_CHECK(!gimo::applicable_to<Opt, detail::or_else_t<ReturnAs<Opt const>>>);
        STATIC_CHECK(!gimo::applicable_to<Opt, detail::or_else_t<ReturnAs<testing::ExpectedFake<int>&>>>);
    }
}

TEST_CASE(
    "or_else algorithm requires a forwardable input only, if the input itself is propagated.",
    "[algorithm]")
{
    using Opt = testing::NullableFake<std::unique_ptr<int>>;
    using Other = testing::ExpectedFake<std::unique_ptr<int>>;

    SECTION("When the action returns void, the input must be forwardable.")
    {
        STATIC_CHECK(gimo::applicable_to<Opt, detail::or_else_t<ReturnAs<void>>>);
        STATIC_CHECK(gimo::applicable_to<Opt&&, detail::or_else_t<ReturnAs<void>>>);
        STATIC_CHECK(!gimo::applicable_to<Opt&, detail::or_else_t<ReturnAs<void>>>);
        STATIC_CHECK(!gimo::applicable_to<Opt const&, detail::or_else_t<ReturnAs<void>>>);
        STATIC_CHECK(!gimo::applicable_to<Opt const&&, detail::or_else_t<ReturnAs<void>>>);
    }

    SECTION("When the action returns the same nullable-type, the input must be forwardable.")
    {
        STATIC_CHECK(gimo::applicable_to<Opt, detail::or_else_t<ReturnAs<Opt>>>);
        STATIC_CHECK(gimo::applicable_to<Opt&&, detail::or_else_t<ReturnAs<Opt>>>);
        STATIC_CHECK(!gimo::applicable_to<Opt&, detail::or_else_t<ReturnAs<Opt>>>);
        STATIC_CHECK(!gimo::applicable_to<Opt const&, detail::or_else_t<ReturnAs<Opt>>>);
        STATIC_CHECK(!gimo::applicable_to<Opt const&&, detail::or_else_t<ReturnAs<Opt>>>);
    }

    SECTION("When the action returns a different nullable-type, it must be constructible from the input's value.")
    {
        STATIC_CHECK(gimo::applicable_to<Opt, detail::or_else_t<ReturnAs<Other>>>);
        STATIC_CHECK(gimo::applicable_to<Opt&&, detail::or_else_t<ReturnAs<Other>>>);
        STATIC_CHECK(!gimo::applicable_to<Opt&, detail::or_else_t<ReturnAs<Other>>>);
        STATIC_CHECK(!gimo::applicable_to<Opt const&, detail::or_else_t<ReturnAs<Other>>>);
        STATIC_CHECK(!gimo::applicable_to<Opt const&&, detail::or_else_t<ReturnAs<Other>>>);
    }
}

TEMPLATE_LIST_TEST_CASE(
    "or_else algorithm accepts actions returning a different nullable with the same value-type.",
    "[algorithm]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;

    mimicpp::Mock<testing::ExpectedFake<int>() const> const action{};

    using Algorithm = detail::or_else_t<decltype(std::cref(action))>;
    STATIC_REQUIRE(gimo::applicable_to<typename with_qualification::template type<Nullable>, Algorithm const&>);

    Algorithm const orElse{std::cref(action)};

    SECTION("When input has a value, the action is not invoked and the value is transferred into the action's return-type.")
    {
        Nullable opt{1337};

        decltype(auto) result = orElse(with_qualification::cast(opt));
        STATIC_REQUIRE(std::same_as<testing::ExpectedFake<int>, decltype(result)>);
        REQUIRE(result);
        CHECK(1337 == *result);
    }

    SECTION("When input has no value, the action is invoked and its result is returned.")
    {
        Nullable opt{null_v<Nullable>};

        SCOPED_EXP action.expect_call()
            and finally::returns(testing::ExpectedFake{42});

        decltype(auto) result = orElse(with_qualification::cast(opt));
        STATIC_REQUIRE(std::same_as<testing::ExpectedFake<int>, decltype(result)>);
        REQUIRE(result);
        CHECK(42 == *result);
    }
}

TEST_CASE(
    "or_else algorithm can recover expected_like types by a different nullable with the same value-type.",
    "[algorithm]")
{
    mimicpp::Mock<Nullable() const> const action{};

    using Algorithm = detail::or_else_t<decltype(std::cref(action))>;
    Algorithm const orElse{std::cref(action)};

    SECTION("When input holds a value, the action is not invoked and the value is transferred into the action's return-type.")
    {
        testing::ExpectedFake const expected{1337};

        decltype(auto) result = orElse(expected);
        STATIC_REQUIRE(std::same_as<Nullable, decltype(result)>);
        REQUIRE(result);
        CHECK(1337 == *result);
    }

    SECTION("When input holds an error, the action is invoked and its result is returned.")
    {
        auto const expected = testing::ExpectedFake<int>::from_error("An error.");

        SCOPED_EXP action.expect_call()
            and finally::returns(Nullable{42});

        decltype(auto) result = orElse(expected);
        STATIC_REQUIRE(std::same_as<Nullable, decltype(result)>);
        REQUIRE(result);
        CHECK(42 == *result);
    }
}

TEST_CASE(
    "or_else algorithm moves the value of an rvalue input into the action's return-type.",
    "[algorithm]")
{
    using Other = testing::ExpectedFake<std::unique_ptr<int>>;

    auto action = [] { return Other::from_error("An error."); };
    detail::or_else_t<decltype(action)> const orElse{action};

    testing::NullableFake opt{std::make_unique<int>(1337)};
    int const* const ptr = (*opt).get();

    decltype(auto) result = orElse(std::move(opt));
    STATIC_REQUIRE(std::same_as<Other, decltype(result)>);
    REQUIRE(result);
    CHECK(ptr == (*result).get());
}

TEMPLATE_LIST_TEST_CASE(
    "or_else algorithm forwards the input as-is to the next step, if the input itself is propagated.",
    "[algorithm]",
    testing::with_qualification_list)
{
    using matches::_;
    using with_qualification = TestType;
    using InputRef = with_qualification::template type<Nullable>;

    using StepMock = testing::AlgorithmMock<std::identity>;
    StepMock step1{};
    StepMock step2{};

    SECTION("When input has a value.")
    {
        auto const step0 = detail::or_else_t<decltype([] { return Nullable{43}; })>{};
        Nullable opt{42};

        auto& on_value = testing::AlgorithmMockTraits::on_value_<std::identity&, InputRef, StepMock&>;
        SCOPED_EXP on_value.expect_call(_, matches::instance(opt), matches::instance(step2))
            and finally::returns(1337);

        decltype(auto) result = std::invoke(step0, with_qualification::cast(opt), step1, step2);
        STATIC_REQUIRE(std::same_as<std::optional<int>, decltype(result)>);
        CHECK(1337 == result);
    }

    SECTION("When input is empty and the action returns void.")
    {
        auto const step0 = detail::or_else_t<decltype([] {})>{};
        Nullable opt{null_v<Nullable>};

        auto& on_null = testing::AlgorithmMockTraits::on_null_<std::identity&, InputRef, StepMock&>;
        SCOPED_EXP on_null.expect_call(_, matches::instance(opt), matches::instance(step2))
            and finally::returns(1337);

        decltype(auto) result = std::invoke(step0, with_qualification::cast(opt), step1, step2);
        STATIC_REQUIRE(std::same_as<std::optional<int>, decltype(result)>);
        CHECK(1337 == result);
    }
}

TEMPLATE_LIST_TEST_CASE(
    "or_else algorithm forwards the action's return-type to the next step, if the input is rebound.",
    "[algorithm]",
    testing::with_qualification_list)
{
    using matches::_;
    using with_qualification = TestType;
    using Other = testing::ExpectedFake<int>;

    auto const step0 = detail::or_else_t<decltype([] { return Other{43}; })>{};
    using StepMock = testing::AlgorithmMock<std::identity>;
    StepMock step1{};
    StepMock step2{};

    auto& on_value = testing::AlgorithmMockTraits::on_value_<std::identity&, Other&&, StepMock&>;

    SECTION("When input has a value.")
    {
        Nullable opt{42};

        SCOPED_EXP on_value.expect_call(_, Other{42}, matches::instance(step2))
            and finally::returns(1337);

        decltype(auto) result = std::invoke(step0, with_qualification::cast(opt), step1, step2);
        STATIC_REQUIRE(std::same_as<std::optional<int>, decltype(result)>);
        CHECK(1337 == result);
    }

    SECTION("When input is empty.")
    {
        Nullable opt{null_v<Nullable>};

        SCOPED_EXP on_value.expect_call(_, Other{43}, matches::instance(step2))
            and finally::returns(1337);

        decltype(auto) result = std::invoke(step0, with_qualification::cast(opt), step1, step2);
        STATIC_REQUIRE(std::same_as<std::optional<int>, decltype(result)>);
        CHECK(1337 == result);
    }
}

namespace
{
    /**
     * \brief Number of moves to expect, when a value is transferred from an input with the given qualification.
     * \details Only a non-const rvalue may be moved from; all other qualifications must result in a copy.
     */
    template <typename Qualification>
    constexpr int expected_moves_v = std::same_as<Qualification, testing::as_rvalue_ref> ? 1 : 0;

    // The default AlgorithmMock yields `std::optional<value-type>`, which would introduce untracked moves of
    // `testing::Tracked` values. Thus, this step-mock always yields a `std::optional<int>`.
    template <typename>
    using IntOptional = std::optional<int>;

    using UntrackedStepTraits = testing::BasicAlgorithmMockTraits<IntOptional>;
    using UntrackedStepMock = BasicAlgorithm<UntrackedStepTraits, std::identity>;
}

TEMPLATE_LIST_TEST_CASE(
    "or_else algorithm moves the input into the result only, if the input itself is propagated from a non-const rvalue.",
    "[algorithm][move]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;
    using Input = testing::NullableFake<testing::Tracked>;

    auto action = [] { return Input{null_v<Input>}; };
    detail::or_else_t<decltype(action)> const orElse{action};

    Input input{1337}; // constructed in-place, no move involved
    SCOPED_EXP (*input).expect_relocate()
        and expect::times(expected_moves_v<with_qualification>);

    decltype(auto) result = std::invoke(orElse, with_qualification::cast(input));
    STATIC_REQUIRE(std::same_as<Input, decltype(result)>);
    REQUIRE(result);
    CHECK(1337 == (*result).value);
}

TEMPLATE_LIST_TEST_CASE(
    "or_else algorithm moves the value into the action's return-type only, if the input is a non-const rvalue.",
    "[algorithm][move]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;
    using Input = testing::NullableFake<testing::Tracked>;
    using Other = testing::ExpectedFake<testing::Tracked>;

    auto action = [] { return Other::from_error("An error."); };
    detail::or_else_t<decltype(action)> const orElse{action};

    Input input{1337};
    SCOPED_EXP (*input).expect_relocate()
        and expect::times(expected_moves_v<with_qualification>);

    decltype(auto) result = std::invoke(orElse, with_qualification::cast(input));
    STATIC_REQUIRE(std::same_as<Other, decltype(result)>);
    REQUIRE(result);
    CHECK(1337 == (*result).value);
}

TEMPLATE_LIST_TEST_CASE(
    "or_else algorithm never moves the input, if the input itself is propagated to the next step.",
    "[algorithm][move]",
    testing::with_qualification_list)
{
    using matches::_;
    using with_qualification = TestType;
    using Input = testing::NullableFake<testing::Tracked>;
    using InputRef = with_qualification::template type<Input>;

    auto action = [] { return Input{null_v<Input>}; };
    detail::or_else_t<decltype(action)> const orElse{action};
    UntrackedStepMock next{};

    Input input{1337};
    SCOPED_EXP (*input).expect_relocate()
        and expect::never();

    auto& on_value = UntrackedStepTraits::on_value_<std::identity&, InputRef>;
    SCOPED_EXP on_value.expect_call(_, matches::instance(input))
        and finally::returns(42);

    decltype(auto) result = std::invoke(orElse, with_qualification::cast(input), next);
    STATIC_REQUIRE(std::same_as<std::optional<int>, decltype(result)>);
    CHECK(42 == result);
}

TEMPLATE_LIST_TEST_CASE(
    "or_else algorithm moves the value into the action's return-type only, if the input is a non-const rvalue, before propagating it to the next step.",
    "[algorithm][move]",
    testing::with_qualification_list)
{
    using matches::_;
    using with_qualification = TestType;
    using Input = testing::NullableFake<testing::Tracked>;
    using Other = testing::ExpectedFake<testing::Tracked>;

    auto action = [] { return Other::from_error("An error."); };
    detail::or_else_t<decltype(action)> const orElse{action};
    UntrackedStepMock next{};

    Input input{1337};
    SCOPED_EXP (*input).expect_relocate()
        and expect::times(expected_moves_v<with_qualification>);

    // The newly created object is directly handed over as rvalue-reference.
    auto& on_value = UntrackedStepTraits::on_value_<std::identity&, Other&&>;
    SCOPED_EXP on_value.expect_call(_, _)
        and finally::returns(42);

    decltype(auto) result = std::invoke(orElse, with_qualification::cast(input), next);
    STATIC_REQUIRE(std::same_as<std::optional<int>, decltype(result)>);
    CHECK(42 == result);
}

TEMPLATE_LIST_TEST_CASE(
    "or_else algorithm never moves the action's result.",
    "[algorithm][move]",
    testing::with_qualification_list)
{
    using matches::_;
    using with_qualification = TestType;
    using Input = testing::NullableFake<testing::Tracked>;

    // The returned object is a fresh instance without any relocation-expectations,
    // thus any move of it will be reported as a violation.
    auto action = [] { return Input{42}; };
    detail::or_else_t<decltype(action)> const orElse{action};

    Input input{null_v<Input>};

    SECTION("When or_else is the last step.")
    {
        decltype(auto) result = std::invoke(orElse, with_qualification::cast(input));
        STATIC_REQUIRE(std::same_as<Input, decltype(result)>);
        REQUIRE(result);
        CHECK(42 == (*result).value);
    }

    SECTION("When a next step exists.")
    {
        UntrackedStepMock next{};

        auto& on_value = UntrackedStepTraits::on_value_<std::identity&, Input&&>;
        SCOPED_EXP on_value.expect_call(_, _)
            and finally::returns(1337);

        decltype(auto) result = std::invoke(orElse, with_qualification::cast(input), next);
        STATIC_REQUIRE(std::same_as<std::optional<int>, decltype(result)>);
        CHECK(1337 == result);
    }
}
