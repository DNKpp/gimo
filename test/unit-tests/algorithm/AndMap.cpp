//          Copyright Dominic (DNKpp) Koepke 2025-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "gimo/algorithm/AndMap.hpp"
#include "gimo_ext/StdOptional.hpp"

#include "TestCommons.hpp"

using namespace gimo;

TEMPLATE_LIST_TEST_CASE(
    "and_map algorithm invokes its action with the contained value, when there is any.",
    "[algorithm]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;

    mimicpp::Mock<
        int(float) &,
        int(float) const&,
        int(float) &&,
        int(float) const&&>
        action{};

    using Algorithm = detail::and_map_t<decltype(action)>;
    STATIC_REQUIRE(gimo::applicable_to<std::optional<float>, typename with_qualification::template type<Algorithm>>);

    SECTION("When input has a value, the action is invoked.")
    {
        SCOPED_EXP with_qualification::cast(action).expect_call(1337.f)
            and finally::returns(42);

        constexpr std::optional opt{1337.f};
        Algorithm andMap{std::move(action)};

        decltype(auto) result = with_qualification::cast(andMap)(opt);
        STATIC_REQUIRE(std::same_as<std::optional<int>, decltype(result)>);
        CHECK(42 == result);
    }

    SECTION("When input is empty, action is not invoked.")
    {
        Algorithm andMap{std::move(action)};
        constexpr std::optional<float> opt{};

        decltype(auto) result = with_qualification::cast(andMap)(opt);
        STATIC_REQUIRE(std::same_as<std::optional<int>, decltype(result)>);
        CHECK(!result);
    }
}

TEMPLATE_LIST_TEST_CASE(
    "and_map algorithm accepts nullables with any cv-ref qualification.",
    "[algorithm]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;

    mimicpp::Mock<
        int(float&) const,
        int(float const&) const,
        int(float&&) const,
        int(float const&&) const> const action{};
    using Algorithm = detail::and_map_t<decltype(std::cref(action))>;
    STATIC_REQUIRE(gimo::applicable_to<std::optional<float>, typename with_qualification::template type<Algorithm>>);

    Algorithm const andThen{std::cref(action)};
    std::optional opt{1337.f};

    using ExpectedRef = with_qualification::template type<float>;
    SCOPED_EXP action.expect_call(matches::type<ExpectedRef>)
        and expect::arg<0>(matches::eq(1337.f))
        and finally::returns(42);
    decltype(auto) result = andThen(with_qualification::cast(opt));
    STATIC_REQUIRE(std::same_as<std::optional<int>, decltype(result)>);
    CHECK(42 == result);
}

TEMPLATE_LIST_TEST_CASE(
    "and_map algorithm forwards additional steps as-is.",
    "[algorith]",
    testing::with_qualification_list)
{
    using matches::_;
    using with_qualification = TestType;

    auto const step0 = detail::and_map_t<decltype([](int const v) { return v + 1; })>{};
    using StepMock = testing::AlgorithmMock<std::identity>;
    using StepRef = with_qualification::template type<StepMock>;
    using ActionRef = with_qualification::template type<std::identity>;
    StepMock step1{};
    StepMock step2{};

    SECTION("When input has a value.")
    {
        auto& on_value = testing::AlgorithmMockTraits::on_value_<ActionRef, std::optional<int>&&, StepRef>;
        SCOPED_EXP on_value.expect_call(_, 43, matches::instance(step2))
            and finally::returns(1337);

        decltype(auto) result = std::invoke(
            step0,
            std::optional{42},
            with_qualification::cast(step1),
            with_qualification::cast(step2));
        STATIC_REQUIRE(std::same_as<std::optional<int>, decltype(result)>);
        CHECK(1337 == result);
    }

    SECTION("When input is empty.")
    {
        auto& on_null = testing::AlgorithmMockTraits::on_null_<ActionRef, std::optional<int>&&, StepRef>;
        SCOPED_EXP on_null.expect_call(_, std::nullopt, matches::instance(step2))
            and finally::returns(1337);

        decltype(auto) result = std::invoke(
            step0,
            std::optional<int>{},
            with_qualification::cast(step1),
            with_qualification::cast(step2));
        STATIC_REQUIRE(std::same_as<std::optional<int>, decltype(result)>);
        CHECK(1337 == result);
    }
}

TEMPLATE_LIST_TEST_CASE(
    "and_map algorithm supports expected_like types.",
    "[algorithm]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;

    mimicpp::Mock<
        int(float) &,
        int(float) const&,
        int(float) &&,
        int(float) const&&>
        action{};

    using Algorithm = detail::and_map_t<decltype(action)>;
    STATIC_REQUIRE(gimo::applicable_to<testing::ExpectedFake<float>, typename with_qualification::template type<Algorithm>>);

    SECTION("When input has a value, the action is invoked.")
    {
        testing::ExpectedFake const expected{1337.f};

        SCOPED_EXP with_qualification::cast(action).expect_call(1337.f)
            and finally::returns(42);

        Algorithm andMap{std::move(action)};
        decltype(auto) result = std::invoke(with_qualification::cast(andMap), expected);
        STATIC_REQUIRE(std::same_as<testing::ExpectedFake<int>, decltype(result)>);
        CHECK(42 == *result);
    }

    SECTION("When input holds an error, the error is forwarded.")
    {
        auto const expected = testing::ExpectedFake<float>::from_error("An error.");
        Algorithm andMap{std::move(action)};

        decltype(auto) result = std::invoke(with_qualification::cast(andMap), expected);
        STATIC_REQUIRE(std::same_as<testing::ExpectedFake<int>, decltype(result)>);
        CHECK(!result);
        CHECK_THAT(
            result.error(),
            Catch::Matchers::Equals("An error."));
    }
}

TEST_CASE(
    "and_map algorithm requires an action accepting the value and returning a value.",
    "[algorithm]")
{
    STATIC_CHECK(!gimo::applicable_to<testing::NullableFake<int>, detail::and_map_t<decltype([] { return 42; })>>);
    STATIC_CHECK(!gimo::applicable_to<testing::NullableFake<int>, detail::and_map_t<decltype([](int) {})>>);
    STATIC_CHECK(!gimo::applicable_to<testing::ExpectedFake<int>, detail::and_map_t<decltype([](int) {})>>);
}

TEMPLATE_LIST_TEST_CASE(
    "gimo::and_map creates an appropriate pipeline.",
    "[algorithm]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;

    mimicpp::Mock<float(int) const> const inner{};
    auto action = [&](int const v) { return inner(v); };
    using DummyAction = decltype(action);

    decltype(auto) pipeline = and_map(with_qualification::cast(action));
    STATIC_CHECK(std::same_as<Pipeline<detail::and_map_t<DummyAction>>, decltype(pipeline)>);
    STATIC_CHECK(gimo::applicable_to<std::optional<int>, detail::and_map_t<DummyAction>>);
    STATIC_CHECK(gimo::processable_by<std::optional<int>, decltype(pipeline)>);

    SCOPED_EXP inner.expect_call(1337)
        and finally::returns(4.2f);
    CHECK(std::optional{4.2f} == pipeline.apply(std::optional<int>{1337}));
}
