//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "gimo/algorithm/OrElseError.hpp"

#include <memory>
#include <optional>
#include <string>
#include <utility>

#include "TestCommons.hpp"

using namespace gimo;

namespace
{
    using Expected = testing::ExpectedFake<int>;
    using Nullable = testing::NullableFake<int>;

    template <typename Result, typename Arg = std::string const&>
    struct ReturnAsWith
    {
        Result operator()(Arg) const;
    };
}

TEMPLATE_LIST_TEST_CASE(
    "or_else_error algorithm invokes its action only when the input holds an error.",
    "[algorithm]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;

    mimicpp::Mock<
        Expected(std::string const&)&,
        Expected(std::string const&) const&,
        Expected(std::string const&)&&,
        Expected(std::string const&) const&&>
        action{};

    using Algorithm = detail::or_else_error_t<decltype(action)>;
    STATIC_REQUIRE(gimo::applicable_to<Expected const&, typename with_qualification::template type<Algorithm>>);

    SECTION("When input holds an error, the action is invoked and its result is returned.")
    {
        auto const expected = Expected::from_error("An error.");

        SCOPED_EXP with_qualification::cast(action).expect_call("An error.")
            and finally::returns(Expected{42});

        Algorithm orElseError{std::move(action)};
        decltype(auto) result = with_qualification::cast(orElseError)(expected);
        STATIC_REQUIRE(std::same_as<Expected, decltype(result)>);
        REQUIRE(result);
        CHECK(42 == *result);
    }

    SECTION("When input holds a value, the action is not invoked and the value is propagated.")
    {
        Algorithm orElseError{std::move(action)};
        Expected const expected{1337};

        decltype(auto) result = with_qualification::cast(orElseError)(expected);
        STATIC_REQUIRE(std::same_as<Expected, decltype(result)>);
        REQUIRE(result);
        CHECK(1337 == *result);
    }
}

TEMPLATE_LIST_TEST_CASE(
    "or_else_error algorithm forwards the error with the value-category of the input.",
    "[algorithm]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;
    using ErrorRef = with_qualification::template type<std::string>;

    mimicpp::Mock<
        Expected(std::string&) const,
        Expected(std::string const&) const,
        Expected(std::string&&) const,
        Expected(std::string const&&) const> const action{};

    using Algorithm = detail::or_else_error_t<decltype(std::cref(action))>;
    STATIC_REQUIRE(gimo::applicable_to<typename with_qualification::template type<Expected>, Algorithm const&>);

    Algorithm const orElseError{std::cref(action)};

    auto expected = Expected::from_error("An error.");
    SCOPED_EXP action.expect_call(matches::type<ErrorRef>)
        and expect::arg<0>(matches::instance(expected.error()))
        and finally::returns(Expected::from_error("Another error."));

    decltype(auto) result = orElseError(with_qualification::cast(expected));
    STATIC_REQUIRE(std::same_as<Expected, decltype(result)>);
    REQUIRE(!result);
    CHECK("Another error." == result.error());
}

TEST_CASE(
    "or_else_error algorithm supports move-only errors of rvalue inputs.",
    "[algorithm]")
{
    using Input = testing::ExpectedFake<int, std::unique_ptr<int>>;
    using Algorithm = detail::or_else_error_t<decltype([](std::unique_ptr<int> error) { return Input::from_error(std::move(error)); })>;
    STATIC_CHECK(gimo::applicable_to<Input, Algorithm>);
    STATIC_CHECK(!gimo::applicable_to<Input&, Algorithm>);

    auto input = Input::from_error(std::make_unique<int>(42));
    int const* const ptr = input.error().get();

    auto const result = Algorithm{}(std::move(input));
    REQUIRE(!result);
    CHECK(ptr == result.error().get());
}

TEST_CASE(
    "or_else_error algorithm is only applicable, if the action accepts the error and returns a nullable with the same value-type.",
    "[algorithm]")
{
    SECTION("Actions returning the same type or a different nullable with the same value-type are accepted.")
    {
        STATIC_CHECK(gimo::applicable_to<Expected, detail::or_else_error_t<ReturnAsWith<Expected>>>);
        STATIC_CHECK(gimo::applicable_to<Expected, detail::or_else_error_t<ReturnAsWith<Nullable>>>);
        STATIC_CHECK(gimo::applicable_to<Expected, detail::or_else_error_t<ReturnAsWith<testing::ExpectedFake<int, int>>>>);
    }

    SECTION("Actions must accept the error as provided by the input.")
    {
        STATIC_CHECK(gimo::applicable_to<Expected&&, detail::or_else_error_t<ReturnAsWith<Expected, std::string&&>>>);
        STATIC_CHECK(!gimo::applicable_to<Expected&, detail::or_else_error_t<ReturnAsWith<Expected, std::string&&>>>);
        STATIC_CHECK(gimo::applicable_to<Expected&, detail::or_else_error_t<ReturnAsWith<Expected, std::string&>>>);
        STATIC_CHECK(!gimo::applicable_to<Expected const&, detail::or_else_error_t<ReturnAsWith<Expected, std::string&>>>);
    }

    SECTION("Nullary actions are rejected.")
    {
        STATIC_CHECK(!gimo::applicable_to<Expected, detail::or_else_error_t<decltype([] { return Expected{42}; })>>);
    }

    SECTION("Actions returning anything else are rejected.")
    {
        STATIC_CHECK(!gimo::applicable_to<Expected, detail::or_else_error_t<ReturnAsWith<void>>>);
        STATIC_CHECK(!gimo::applicable_to<Expected, detail::or_else_error_t<ReturnAsWith<int>>>);
        STATIC_CHECK(!gimo::applicable_to<Expected, detail::or_else_error_t<ReturnAsWith<testing::ExpectedFake<long>>>>);
        STATIC_CHECK(!gimo::applicable_to<Expected, detail::or_else_error_t<ReturnAsWith<Expected&>>>);
        STATIC_CHECK(!gimo::applicable_to<Expected, detail::or_else_error_t<ReturnAsWith<Expected const>>>);
        STATIC_CHECK(!gimo::applicable_to<Expected, detail::or_else_error_t<ReturnAsWith<Nullable const&>>>);
    }
}

TEST_CASE(
    "or_else_error algorithm is not applicable on plain nullables.",
    "[algorithm]")
{
    STATIC_CHECK(!gimo::applicable_to<Nullable, detail::or_else_error_t<decltype([] { return Nullable{42}; })>>);
    STATIC_CHECK(!gimo::applicable_to<Nullable, detail::or_else_error_t<decltype([](auto const&) { return Nullable{42}; })>>);
}

TEST_CASE(
    "or_else_error algorithm requires the value to be transferable into the result.",
    "[algorithm]")
{
    using Input = testing::ExpectedFake<std::unique_ptr<int>>;
    using Same = detail::or_else_error_t<ReturnAsWith<Input>>;
    using Other = detail::or_else_error_t<ReturnAsWith<testing::NullableFake<std::unique_ptr<int>>>>;

    STATIC_CHECK(gimo::applicable_to<Input&&, Same>);
    STATIC_CHECK(!gimo::applicable_to<Input&, Same>);
    STATIC_CHECK(!gimo::applicable_to<Input const&, Same>);
    STATIC_CHECK(!gimo::applicable_to<Input const&&, Same>);

    STATIC_CHECK(gimo::applicable_to<Input&&, Other>);
    STATIC_CHECK(!gimo::applicable_to<Input&, Other>);
    STATIC_CHECK(!gimo::applicable_to<Input const&, Other>);
    STATIC_CHECK(!gimo::applicable_to<Input const&&, Other>);
}

TEMPLATE_LIST_TEST_CASE(
    "or_else_error algorithm constructs the result from the value, if the input itself can not be propagated.",
    "[algorithm]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;
    using Input = testing::ExpectedFake<int, std::unique_ptr<int>>;

    mimicpp::Mock<Input(std::unique_ptr<int> const&) const> const action{};
    using Algorithm = detail::or_else_error_t<decltype(std::cref(action))>;
    STATIC_REQUIRE(gimo::applicable_to<typename with_qualification::template type<Input>, Algorithm const&>);

    Algorithm const orElseError{std::cref(action)};

    SECTION("When input holds a value, it is propagated.")
    {
        Input input{1337};

        decltype(auto) result = orElseError(with_qualification::cast(input));
        STATIC_REQUIRE(std::same_as<Input, decltype(result)>);
        REQUIRE(result);
        CHECK(1337 == *result);
    }

    SECTION("When input holds an error, the action is invoked.")
    {
        auto input = Input::from_error(std::make_unique<int>(42));

        SCOPED_EXP action.expect_call(matches::instance(input.error()))
            and finally::returns_result_of([] { return Input{1337}; });

        decltype(auto) result = orElseError(with_qualification::cast(input));
        STATIC_REQUIRE(std::same_as<Input, decltype(result)>);
        REQUIRE(result);
        CHECK(1337 == *result);
    }
}

TEMPLATE_LIST_TEST_CASE(
    "or_else_error algorithm accepts actions returning an expected-like with a different error-type.",
    "[algorithm]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;
    using Other = testing::ExpectedFake<int, int>;

    mimicpp::Mock<Other(std::string const&) const> const action{};
    detail::or_else_error_t<decltype(std::cref(action))> const orElseError{std::cref(action)};

    SECTION("When input holds a value, it is transferred into the action's return-type.")
    {
        Expected expected{1337};

        decltype(auto) result = orElseError(with_qualification::cast(expected));
        STATIC_REQUIRE(std::same_as<Other, decltype(result)>);
        REQUIRE(result);
        CHECK(1337 == *result);
    }

    SECTION("When input holds an error, the action's result is returned.")
    {
        auto expected = Expected::from_error("An error.");

        SCOPED_EXP action.expect_call("An error.")
            and finally::returns(Other::from_error(42));

        decltype(auto) result = orElseError(with_qualification::cast(expected));
        STATIC_REQUIRE(std::same_as<Other, decltype(result)>);
        REQUIRE(!result);
        CHECK(42 == result.error());
    }
}

TEMPLATE_LIST_TEST_CASE(
    "or_else_error algorithm forwards the input as-is to the next step, if the input itself is propagated.",
    "[algorithm]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;
    using InputRef = with_qualification::template type<Expected>;

    auto const step0 = detail::or_else_error_t<decltype([](std::string const&) { return Expected{43}; })>{};
    testing::StepMock<int, Expected> next{};
    testing::RemainingSteps rest{};

    Expected expected{42};

    SCOPED_EXP next.on_value_.expect_call(matches::type<InputRef>, matches::instance(rest))
        and expect::arg<0>(matches::instance(expected))
        and finally::returns(1337);

    decltype(auto) result = std::invoke(step0, with_qualification::cast(expected), next, rest);
    STATIC_REQUIRE(std::same_as<int, decltype(result)>);
    CHECK(1337 == result);
}

TEST_CASE(
    "or_else_error algorithm forwards the action's result with an unknown state to the next step.",
    "[algorithm]")
{
    mimicpp::Mock<Expected(std::string const&) const> const action{};
    detail::or_else_error_t<decltype(std::cref(action))> const step0{std::cref(action)};
    testing::StepMock<int, Expected> next{};
    testing::RemainingSteps rest{};

    SECTION("When the action recovers with a value.")
    {
        SCOPED_EXP action.expect_call("An error.")
            and finally::returns(Expected{43});

        SCOPED_EXP next.on_unknown_.expect_call(matches::type<Expected&&>, matches::instance(rest))
            and expect::arg<0>(matches::eq(Expected{43}))
            and finally::returns(1337);

        CHECK(1337 == std::invoke(step0, Expected::from_error("An error."), next, rest));
    }

    SECTION("When the action yields another error.")
    {
        SCOPED_EXP action.expect_call("An error.")
            and finally::returns(Expected::from_error("Another error."));

        SCOPED_EXP next.on_unknown_.expect_call(matches::type<Expected&&>, matches::instance(rest))
            and expect::arg<0>(matches::eq(Expected::from_error("Another error.")))
            and finally::returns(1337);

        CHECK(1337 == std::invoke(step0, Expected::from_error("An error."), next, rest));
    }
}

TEMPLATE_LIST_TEST_CASE(
    "or_else_error algorithm moves the value into the result only, if the input is a non-const rvalue.",
    "[algorithm][move]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;
    using Input = testing::ExpectedFake<testing::Tracked>;
    constexpr int expected_moves = std::same_as<with_qualification, testing::as_rvalue_ref> ? 1 : 0;

    Input input{1337};
    SCOPED_EXP (*input).expect_relocate()
        and expect::times(expected_moves);

    SECTION("When the input itself is propagated.")
    {
        auto const orElseError = detail::or_else_error_t<decltype([](std::string const&) { return Input{42}; })>{};
        auto const result = orElseError(with_qualification::cast(input));
        REQUIRE(result);
        CHECK(1337 == (*result).value);
    }

    SECTION("When the input is rebound.")
    {
        using Other = testing::NullableFake<testing::Tracked>;
        auto const orElseError = detail::or_else_error_t<decltype([](std::string const&) { return Other{42}; })>{};
        auto const result = orElseError(with_qualification::cast(input));
        REQUIRE(result);
        CHECK(1337 == (*result).value);
    }
}

TEMPLATE_LIST_TEST_CASE(
    "gimo::or_else_error creates an appropriate pipeline.",
    "[algorithm]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;

    mimicpp::Mock<Expected(std::string const&) const> const inner{};
    auto action = [&](std::string const& error) { return inner(error); };
    using DummyAction = decltype(action);

    decltype(auto) pipeline = or_else_error(with_qualification::cast(action));
    STATIC_CHECK(std::same_as<Pipeline<detail::or_else_error_t<DummyAction>>, decltype(pipeline)>);
    STATIC_CHECK(gimo::processable_by<Expected, decltype(pipeline)>);

    SCOPED_EXP inner.expect_call("An error.")
        and finally::returns(Expected{1337});
    CHECK(1337 == *pipeline.apply(Expected::from_error("An error.")));
}
