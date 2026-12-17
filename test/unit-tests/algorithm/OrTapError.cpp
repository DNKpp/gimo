//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "gimo/algorithm/OrTapError.hpp"

#include <memory>
#include <optional>
#include <string>
#include <utility>

#include "TestCommons.hpp"

using namespace gimo;

namespace
{
    using Expected = testing::ExpectedFake<int>;

    template <typename Result, typename Arg>
    struct ReturnAsWith
    {
        Result operator()(Arg) const;
    };

    /**
     * \brief Number of moves to expect, when the input is propagated with the given qualification.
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
    "or_tap_error algorithm invokes its action only when the input holds an error.",
    "[algorithm]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;

    mimicpp::Mock<
        void(std::string const&)&,
        void(std::string const&) const&,
        void(std::string const&)&&,
        void(std::string const&) const&&>
        action{};

    using Algorithm = detail::or_tap_error_t<decltype(action)>;
    STATIC_REQUIRE(gimo::applicable_to<Expected, typename with_qualification::template type<Algorithm>>);

    SECTION("When input holds an error, the action is invoked and the error is propagated.")
    {
        auto const expected = Expected::from_error("An error.");

        SCOPED_EXP with_qualification::cast(action).expect_call("An error.");

        Algorithm orTapError{std::move(action)};
        decltype(auto) result = with_qualification::cast(orTapError)(expected);
        STATIC_REQUIRE(std::same_as<Expected, decltype(result)>);
        REQUIRE(!result);
        CHECK("An error." == result.error());
    }

    SECTION("When input holds a value, the action is not invoked and the value is propagated.")
    {
        Algorithm orTapError{std::move(action)};
        Expected const expected{1337};

        decltype(auto) result = with_qualification::cast(orTapError)(expected);
        STATIC_REQUIRE(std::same_as<Expected, decltype(result)>);
        REQUIRE(result);
        CHECK(1337 == *result);
    }
}

TEMPLATE_LIST_TEST_CASE(
    "or_tap_error algorithm passes the error as const lvalue.",
    "[algorithm]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;

    mimicpp::Mock<void(std::string const&) const> const action{};

    using Algorithm = detail::or_tap_error_t<decltype(std::cref(action))>;
    STATIC_REQUIRE(gimo::applicable_to<typename with_qualification::template type<Expected>, Algorithm const&>);

    Algorithm const orTapError{std::cref(action)};

    SECTION("When input holds an error, the action is invoked with it and the error is propagated.")
    {
        auto expected = Expected::from_error("An error.");

        SCOPED_EXP action.expect_call(matches::instance(std::as_const(expected).error()));

        decltype(auto) result = orTapError(with_qualification::cast(expected));
        STATIC_REQUIRE(std::same_as<Expected, decltype(result)>);
        REQUIRE(!result);
        CHECK("An error." == result.error());
    }

    SECTION("When input holds a value, the action is not invoked and the value is propagated.")
    {
        Expected expected{1337};

        decltype(auto) result = orTapError(with_qualification::cast(expected));
        STATIC_REQUIRE(std::same_as<Expected, decltype(result)>);
        REQUIRE(result);
        CHECK(1337 == *result);
    }
}

TEMPLATE_LIST_TEST_CASE(
    "or_tap_error algorithm always accesses the error via const lvalue.",
    "[algorithm]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;

    mimicpp::Mock<
        void(std::string const&) const,
        void(std::string&) const,
        void(std::string&&) const,
        void(std::string const&&) const> const action{};

    using Algorithm = detail::or_tap_error_t<decltype(std::cref(action))>;
    STATIC_REQUIRE(gimo::applicable_to<typename with_qualification::template type<Expected>, Algorithm const&>);

    Algorithm const orTapError{std::cref(action)};

    auto expected = Expected::from_error("An error.");
    SCOPED_EXP action.expect_call(matches::type<std::string const&>)
        and expect::arg<0>(matches::instance(expected.error()));

    decltype(auto) result = orTapError(with_qualification::cast(expected));
    STATIC_REQUIRE(std::same_as<Expected, decltype(result)>);
    REQUIRE(!result);
    CHECK("An error." == result.error());
}

TEST_CASE(
    "or_tap_error algorithm requires an action accepting the error and returning void.",
    "[algorithm]")
{
    SECTION("Actions accepting the error as const lvalue or by value are accepted.")
    {
        STATIC_CHECK(gimo::applicable_to<Expected, detail::or_tap_error_t<ReturnAsWith<void, std::string const&>>>);
        STATIC_CHECK(gimo::applicable_to<Expected, detail::or_tap_error_t<ReturnAsWith<void, std::string>>>);
        STATIC_CHECK(gimo::applicable_to<Expected, detail::or_tap_error_t<decltype([](auto const&) {})>>);
    }

    SECTION("Actions, which may alter the error, are rejected.")
    {
        STATIC_CHECK(!gimo::applicable_to<Expected, detail::or_tap_error_t<ReturnAsWith<void, std::string&>>>);
        STATIC_CHECK(!gimo::applicable_to<Expected, detail::or_tap_error_t<ReturnAsWith<void, std::string&&>>>);
        STATIC_CHECK(!gimo::applicable_to<Expected&&, detail::or_tap_error_t<ReturnAsWith<void, std::string&&>>>);
    }

    SECTION("Nullary actions are rejected.")
    {
        STATIC_CHECK(!gimo::applicable_to<Expected, detail::or_tap_error_t<decltype([] {})>>);
    }

    SECTION("Actions returning anything but void are rejected.")
    {
        STATIC_CHECK(!gimo::applicable_to<Expected, detail::or_tap_error_t<ReturnAsWith<int, std::string const&>>>);
        STATIC_CHECK(!gimo::applicable_to<Expected, detail::or_tap_error_t<ReturnAsWith<Expected, std::string const&>>>);
    }
}

TEST_CASE(
    "or_tap_error algorithm is not applicable on plain nullables.",
    "[algorithm]")
{
    using Nullable = testing::NullableFake<int>;

    STATIC_CHECK(!gimo::applicable_to<Nullable, detail::or_tap_error_t<decltype([] {})>>);
    STATIC_CHECK(!gimo::applicable_to<Nullable, detail::or_tap_error_t<decltype([](auto const&) {})>>);
}

TEST_CASE(
    "or_tap_error algorithm requires a forwardable input.",
    "[algorithm]")
{
    using Input = testing::ExpectedFake<std::unique_ptr<int>>;
    using Action = ReturnAsWith<void, std::string const&>;

    STATIC_CHECK(gimo::applicable_to<Input, detail::or_tap_error_t<Action>>);
    STATIC_CHECK(gimo::applicable_to<Input&&, detail::or_tap_error_t<Action>>);
    STATIC_CHECK(!gimo::applicable_to<Input&, detail::or_tap_error_t<Action>>);
    STATIC_CHECK(!gimo::applicable_to<Input const&, detail::or_tap_error_t<Action>>);
    STATIC_CHECK(!gimo::applicable_to<Input const&&, detail::or_tap_error_t<Action>>);
}

TEST_CASE(
    "or_tap_error algorithm propagates exceptions thrown by the action.",
    "[algorithm]")
{
    auto const orTapError = detail::or_tap_error_t<decltype([](std::string const&) { throw 42; })>{};

    REQUIRE_THROWS_AS(orTapError(Expected::from_error("An error.")), int);
}

TEMPLATE_LIST_TEST_CASE(
    "or_tap_error algorithm forwards the input as-is to the next step.",
    "[algorithm]",
    testing::with_qualification_list)
{
    using matches::_;
    using with_qualification = TestType;
    using InputRef = with_qualification::template type<Expected>;

    mimicpp::Mock<void(std::string const&) const> const action{};
    auto const step0 = detail::or_tap_error_t<decltype(std::cref(action))>{std::cref(action)};

    using StepMock = testing::AlgorithmMock<std::identity>;
    StepMock step1{};
    StepMock step2{};

    SECTION("When input holds a value.")
    {
        Expected expected{42};

        auto& on_value = testing::AlgorithmMockTraits::on_value_<std::identity&, InputRef, StepMock&>;
        SCOPED_EXP on_value.expect_call(_, matches::instance(expected), matches::instance(step2))
            and finally::returns(1337);

        decltype(auto) result = std::invoke(step0, with_qualification::cast(expected), step1, step2);
        STATIC_REQUIRE(std::same_as<std::optional<int>, decltype(result)>);
        CHECK(1337 == result);
    }

    SECTION("When input holds an error.")
    {
        auto expected = Expected::from_error("An error.");

        SCOPED_EXP action.expect_call("An error.");

        auto& on_null = testing::AlgorithmMockTraits::on_null_<std::identity&, InputRef, StepMock&>;
        SCOPED_EXP on_null.expect_call(_, matches::instance(expected), matches::instance(step2))
            and finally::returns(1337);

        decltype(auto) result = std::invoke(step0, with_qualification::cast(expected), step1, step2);
        STATIC_REQUIRE(std::same_as<std::optional<int>, decltype(result)>);
        CHECK(1337 == result);
    }
}

TEMPLATE_LIST_TEST_CASE(
    "or_tap_error algorithm moves the input into the result only, if the input is a non-const rvalue.",
    "[algorithm][move]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;
    using Input = testing::ExpectedFake<testing::Tracked>;

    auto const orTapError = detail::or_tap_error_t<decltype([](std::string const&) {})>{};

    Input input{1337}; // constructed in-place, no move involved
    SCOPED_EXP (*input).expect_relocate()
        and expect::times(expected_moves_v<with_qualification>);

    decltype(auto) result = std::invoke(orTapError, with_qualification::cast(input));
    STATIC_REQUIRE(std::same_as<Input, decltype(result)>);
    REQUIRE(result);
    CHECK(1337 == (*result).value);
}

TEMPLATE_LIST_TEST_CASE(
    "or_tap_error algorithm never moves the input, if it's propagated to the next step.",
    "[algorithm][move]",
    testing::with_qualification_list)
{
    using matches::_;
    using with_qualification = TestType;
    using Input = testing::ExpectedFake<testing::Tracked>;
    using InputRef = with_qualification::template type<Input>;

    auto const orTapError = detail::or_tap_error_t<decltype([](std::string const&) {})>{};
    UntrackedStepMock next{};

    Input input{1337};
    SCOPED_EXP (*input).expect_relocate()
        and expect::never();

    auto& on_value = UntrackedStepTraits::on_value_<std::identity&, InputRef>;
    SCOPED_EXP on_value.expect_call(_, matches::instance(input))
        and finally::returns(42);

    decltype(auto) result = std::invoke(orTapError, with_qualification::cast(input), next);
    STATIC_REQUIRE(std::same_as<std::optional<int>, decltype(result)>);
    CHECK(42 == result);
}

TEMPLATE_LIST_TEST_CASE(
    "gimo::or_tap_error creates an appropriate pipeline.",
    "[algorithm]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;

    mimicpp::Mock<void(std::string const&) const> const inner{};
    auto action = [&](std::string const& error) { inner(error); };
    using DummyAction = decltype(action);

    decltype(auto) pipeline = or_tap_error(with_qualification::cast(action));
    STATIC_CHECK(std::same_as<Pipeline<detail::or_tap_error_t<DummyAction>>, decltype(pipeline)>);
    STATIC_CHECK(gimo::applicable_to<Expected, detail::or_tap_error_t<DummyAction>>);
    STATIC_CHECK(gimo::processable_by<Expected, decltype(pipeline)>);

    SECTION("When input holds an error, the action is invoked.")
    {
        SCOPED_EXP inner.expect_call("An error.");
        CHECK(!pipeline.apply(Expected::from_error("An error.")));
    }

    SECTION("When input holds a value, the action is not invoked.")
    {
        CHECK(1337 == *pipeline.apply(Expected{1337}));
    }
}
