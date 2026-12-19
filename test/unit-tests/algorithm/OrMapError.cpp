//          Copyright Dominic (DNKpp) Koepke 2025-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "gimo/algorithm/OrMapError.hpp"

#include <memory>
#include <string>

#include "TestCommons.hpp"

using namespace gimo;

TEMPLATE_LIST_TEST_CASE(
    "or_map_error algorithm invokes its action with the error, when there is any.",
    "[algorithm]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;
    using testing::ExpectedFake;

    mimicpp::Mock<
        int(std::string) &,
        int(std::string) const&,
        int(std::string) &&,
        int(std::string) const&&>
        action{};

    using Algorithm = detail::or_map_error_t<decltype(action)>;
    STATIC_REQUIRE(gimo::applicable_to<ExpectedFake<float>, typename with_qualification::template type<Algorithm>>);

    SECTION("When input has a value, the action is not invoked.")
    {
        ExpectedFake const expected{1337.f};
        Algorithm algorithm{std::move(action)};

        decltype(auto) result = with_qualification::cast(algorithm)(expected);
        STATIC_REQUIRE(std::same_as<ExpectedFake<float, int>, decltype(result)>);
        CHECK(1337.f == *result);
    }

    SECTION("When input holds an error, the action is invoked.")
    {
        SCOPED_EXP with_qualification::cast(action).expect_call("An error")
            and finally::returns(42);

        Algorithm algorithm{std::move(action)};
        auto expected = ExpectedFake<float>::from_error("An error");

        decltype(auto) result = with_qualification::cast(algorithm)(expected);
        STATIC_REQUIRE(std::same_as<ExpectedFake<float, int>, decltype(result)>);
        CHECK(42 == result.error());
    }
}

TEMPLATE_LIST_TEST_CASE(
    "or_map_error algorithm accepts expected-like types with any cv-ref qualification.",
    "[algorithm]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;
    using testing::ExpectedFake;

    mimicpp::Mock<
        int(std::string&) const,
        int(std::string const&) const,
        int(std::string&&) const,
        int(std::string const&&) const> const action{};
    using Algorithm = detail::or_map_error_t<decltype(std::cref(action))>;
    STATIC_REQUIRE(gimo::applicable_to<ExpectedFake<float>, typename with_qualification::template type<Algorithm>>);

    Algorithm const algorithm{std::cref(action)};
    auto expected = ExpectedFake<float>::from_error("An error");

    using ExpectedErrorRef = with_qualification::template type<std::string>;
    SCOPED_EXP action.expect_call(matches::type<ExpectedErrorRef>)
        and expect::arg<0>(matches::str::eq("An error"))
        and finally::returns(42);
    decltype(auto) result = algorithm(with_qualification::cast(expected));
    STATIC_REQUIRE(std::same_as<ExpectedFake<float, int>, decltype(result)>);
    CHECK(42 == result.error());
}

TEMPLATE_LIST_TEST_CASE(
    "or_map_error algorithm forwards additional steps as-is.",
    "[algorith]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;
    using testing::ExpectedFake;

    auto const step0 = detail::or_map_error_t<decltype([](std::string const& e) { return e + " error"; })>{};
    using RestRef = with_qualification::template type<testing::RemainingSteps>;
    testing::StepMock<int, ExpectedFake<float>, RestRef> next{};
    testing::RemainingSteps rest{};

    SECTION("When input contains a value.")
    {
        SCOPED_EXP with_qualification::cast(next.on_value_).expect_call(matches::type<ExpectedFake<float>&&>, matches::instance(rest))
            and expect::arg<0>(matches::eq(ExpectedFake{4.2f}))
            and finally::returns(1337);

        decltype(auto) result = std::invoke(
            step0,
            ExpectedFake{4.2f},
            with_qualification::cast(next),
            with_qualification::cast(rest));
        STATIC_REQUIRE(std::same_as<int, decltype(result)>);
        CHECK(1337 == result);
    }

    SECTION("When input holds an error.")
    {
        SCOPED_EXP with_qualification::cast(next.on_null_).expect_call(matches::type<ExpectedFake<float>&&>, matches::instance(rest))
            and expect::arg<0>(matches::eq(ExpectedFake<float>::from_error("An error")))
            and finally::returns(1337);

        decltype(auto) result = std::invoke(
            step0,
            ExpectedFake<float>::from_error("An"),
            with_qualification::cast(next),
            with_qualification::cast(rest));
        STATIC_REQUIRE(std::same_as<int, decltype(result)>);
        CHECK(1337 == result);
    }
}

TEMPLATE_LIST_TEST_CASE(
    "or_map_error algorithm forwards the input as-is to the next step, if the error-type remains unchanged.",
    "[algorithm]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;
    using Input = testing::ExpectedFake<int>;
    using InputRef = with_qualification::template type<Input>;

    auto const step0 = detail::or_map_error_t<decltype([](std::string const& e) { return e + " error"; })>{};
    testing::StepMock<int, Input> next{};
    testing::RemainingSteps rest{};

    Input input{42};

    SCOPED_EXP next.on_value_.expect_call(matches::type<InputRef>, matches::instance(rest))
        and expect::arg<0>(matches::instance(input))
        and finally::returns(1337);

    decltype(auto) result = std::invoke(step0, with_qualification::cast(input), next, rest);
    STATIC_REQUIRE(std::same_as<int, decltype(result)>);
    CHECK(1337 == result);
}

TEST_CASE(
    "or_map_error algorithm requires the value to be propagatable to the rebound type.",
    "[algorithm]")
{
    using Input = testing::ExpectedFake<std::unique_ptr<int>>;
    using SameError = detail::or_map_error_t<decltype([](std::string const& e) { return e; })>;
    using OtherError = detail::or_map_error_t<decltype([](std::string const&) { return 42; })>;

    STATIC_CHECK(gimo::applicable_to<Input&&, SameError>);
    STATIC_CHECK(!gimo::applicable_to<Input&, SameError>);
    STATIC_CHECK(!gimo::applicable_to<Input const&, SameError>);
    STATIC_CHECK(!gimo::applicable_to<Input const&&, SameError>);

    STATIC_CHECK(gimo::applicable_to<Input&&, OtherError>);
    STATIC_CHECK(!gimo::applicable_to<Input&, OtherError>);
    STATIC_CHECK(!gimo::applicable_to<Input const&, OtherError>);
    STATIC_CHECK(!gimo::applicable_to<Input const&&, OtherError>);
}

TEST_CASE(
    "or_map_error algorithm is only applicable on expected-likes with an action accepting the error and returning a value.",
    "[algorithm]")
{
    using Input = testing::ExpectedFake<int>;

    STATIC_CHECK(!gimo::applicable_to<testing::NullableFake<int>, detail::or_map_error_t<std::identity>>);
    STATIC_CHECK(!gimo::applicable_to<Input, detail::or_map_error_t<decltype([] { return 42; })>>);
    STATIC_CHECK(!gimo::applicable_to<Input, detail::or_map_error_t<decltype([](std::string const&) {})>>);
}

TEMPLATE_LIST_TEST_CASE(
    "gimo::or_map_error creates an appropriate pipeline.",
    "[algorithm]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;
    using testing::ExpectedFake;

    mimicpp::Mock<int(std::string const&) const> const inner{};
    auto action = [&](std::string const& e) { return inner(e); };
    using DummyAction = decltype(action);

    decltype(auto) pipeline = or_map_error(with_qualification::cast(action));
    STATIC_CHECK(std::same_as<Pipeline<detail::or_map_error_t<DummyAction>>, decltype(pipeline)>);
    STATIC_CHECK(gimo::applicable_to<ExpectedFake<float>, detail::or_map_error_t<DummyAction>>);
    STATIC_CHECK(gimo::processable_by<ExpectedFake<float>, decltype(pipeline)>);

    SCOPED_EXP inner.expect_call("An error")
        and finally::returns(42);
    CHECK(42 == pipeline.apply(ExpectedFake<float>::from_error("An error")).error());
}
