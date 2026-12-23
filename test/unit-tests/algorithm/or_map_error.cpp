//          Copyright Dominic (DNKpp) Koepke 2025-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "../test_commons.hpp"
#include "../test_fakes.hpp"

#include <gimo.hpp>

#include <concepts>
#include <functional>
#include <memory>
#include <string>
#include <utility>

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
    "or_map_error algorithm forwards a mutable rvalue input on the value path and copies other ones, if the error-type remains unchanged.",
    "[algorithm]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;
    using InputRef = with_qualification::template type<testing::ExpectedFake<int>>;
    using Traits = detail::or_map_error::traits;

    auto const action = [](std::string const& e) { return e + " error"; };

    testing::ExpectedFake<int> input{42};

    decltype(auto) result = Traits::on_value(action, with_qualification::cast(input));
    if constexpr (std::same_as<testing::ExpectedFake<int>&&, InputRef&&>)
    {
        STATIC_REQUIRE(std::same_as<InputRef, decltype(result)>);
        CHECK(&input == std::addressof(result));
    }
    else
    {
        STATIC_REQUIRE(std::same_as<testing::ExpectedFake<int>, decltype(result)>);
        CHECK(42 == *result);
    }
}

TEMPLATE_LIST_TEST_CASE(
    "or_map_error algorithm stores an independent error, if the action returns a reference.",
    "[algorithm]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;
    using ResultRef = with_qualification::template type<std::string>;
    using Input = testing::ExpectedFake<int, int>;

    std::string source{"An error."};
    auto const action = [&](int) -> ResultRef { return with_qualification::cast(source); };
    using Algorithm = detail::or_map_error_t<decltype(action)>;
    STATIC_REQUIRE(gimo::applicable_to<Input, Algorithm>);

    decltype(auto) result = Algorithm{action}(Input::from_error(42));
    STATIC_REQUIRE(std::same_as<testing::ExpectedFake<int, std::string>, decltype(result)>);
    CHECK("An error." == result.error());
    CHECK(&source != &result.error());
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
    CHECK(42 == pipeline(ExpectedFake<float>::from_error("An error")).error());
}

TEMPLATE_LIST_TEST_CASE(
    "or_map_error algorithm supports void value-types.",
    "[algorithm]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;
    using Input = testing::ExpectedFake<void>;
    using Output = testing::ExpectedFake<void, int>;

    mimicpp::Mock<int(std::string const&) const> const action{};
    using Algorithm = detail::or_map_error_t<decltype(std::cref(action))>;
    STATIC_REQUIRE(gimo::applicable_to<typename with_qualification::template type<Input>, Algorithm>);
    Algorithm const algorithm{std::cref(action)};

    SECTION("When input holds the value-state, it's transferred into the result.")
    {
        Input input{};

        decltype(auto) result = algorithm(with_qualification::cast(input));
        STATIC_REQUIRE(std::same_as<Output, decltype(result)>);
        CHECK(result);
    }

    SECTION("When input doesn't hold the value-state, the action is invoked.")
    {
        Input input{Input::from_error("An error.")};

        SCOPED_EXP action.expect_call("An error.")
            and finally::returns(42);

        decltype(auto) result = algorithm(with_qualification::cast(input));
        STATIC_REQUIRE(std::same_as<Output, decltype(result)>);
        REQUIRE(!result);
        CHECK(42 == result.error());
    }
}
