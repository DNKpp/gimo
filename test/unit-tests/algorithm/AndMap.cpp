//          Copyright Dominic (DNKpp) Koepke 2025-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "gimo/algorithm/AndMap.hpp"

#include "TestCommons.hpp"

#include <functional>
#include <memory>
#include <string>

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
    STATIC_REQUIRE(gimo::applicable_to<testing::NullableFake<float>, typename with_qualification::template type<Algorithm>>);

    SECTION("When input has a value, the action is invoked.")
    {
        SCOPED_EXP with_qualification::cast(action).expect_call(1337.f)
            and finally::returns(42);

        constexpr testing::NullableFake opt{1337.f};
        Algorithm andMap{std::move(action)};

        decltype(auto) result = with_qualification::cast(andMap)(opt);
        STATIC_REQUIRE(std::same_as<testing::NullableFake<int>, decltype(result)>);
        REQUIRE(result);
        CHECK(42 == *result);
    }

    SECTION("When input is empty, action is not invoked.")
    {
        Algorithm andMap{std::move(action)};
        constexpr testing::NullableFake<float> opt{null_v<testing::NullableFake<float>>};

        decltype(auto) result = with_qualification::cast(andMap)(opt);
        STATIC_REQUIRE(std::same_as<testing::NullableFake<int>, decltype(result)>);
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
    STATIC_REQUIRE(gimo::applicable_to<testing::NullableFake<float>, typename with_qualification::template type<Algorithm>>);

    Algorithm const andThen{std::cref(action)};
    testing::NullableFake opt{1337.f};

    using ExpectedRef = with_qualification::template type<float>;
    SCOPED_EXP action.expect_call(matches::type<ExpectedRef>)
        and expect::arg<0>(matches::eq(1337.f))
        and finally::returns(42);
    decltype(auto) result = andThen(with_qualification::cast(opt));
    STATIC_REQUIRE(std::same_as<testing::NullableFake<int>, decltype(result)>);
    REQUIRE(result);
    CHECK(42 == *result);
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

TEMPLATE_LIST_TEST_CASE(
    "and_map algorithm stores an independent value, if the action returns a reference.",
    "[algorithm]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;
    using ResultRef = with_qualification::template type<std::string>;

    std::string source{"Hello, World!"};
    auto const action = [&](int) -> ResultRef { return with_qualification::cast(source); };
    using Algorithm = detail::and_map_t<decltype(action)>;

    SECTION("For nullables.")
    {
        STATIC_REQUIRE(gimo::applicable_to<testing::NullableFake<int>, Algorithm>);

        decltype(auto) result = Algorithm{action}(testing::NullableFake{42});
        STATIC_REQUIRE(std::same_as<testing::NullableFake<std::string>, decltype(result)>);
        CHECK("Hello, World!" == *result);
        CHECK(&source != &*result);
    }

    SECTION("For expected-likes.")
    {
        STATIC_REQUIRE(gimo::applicable_to<testing::ExpectedFake<int>, Algorithm>);

        decltype(auto) result = Algorithm{action}(testing::ExpectedFake{42});
        STATIC_REQUIRE(std::same_as<testing::ExpectedFake<std::string>, decltype(result)>);
        CHECK("Hello, World!" == *result);
        CHECK(&source != &*result);
    }
}

TEST_CASE(
    "and_map algorithm moves from returned rvalue-references.",
    "[algorithm]")
{
    using Input = testing::NullableFake<std::unique_ptr<int>>;

    STATIC_CHECK(!gimo::applicable_to<Input&, detail::and_map_t<std::identity>>);
    STATIC_REQUIRE(gimo::applicable_to<Input, detail::and_map_t<std::identity>>);

    decltype(auto) result = gimo::apply(Input{std::make_unique<int>(42)}, and_map(std::identity{}));
    STATIC_REQUIRE(std::same_as<Input, decltype(result)>);
    REQUIRE(result);
    CHECK(42 == **result);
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
    STATIC_CHECK(gimo::applicable_to<testing::NullableFake<int>, detail::and_map_t<DummyAction>>);
    STATIC_CHECK(gimo::processable_by<testing::NullableFake<int>, decltype(pipeline)>);

    SCOPED_EXP inner.expect_call(1337)
        and finally::returns(4.2f);
    CHECK(testing::NullableFake{4.2f} == pipeline(testing::NullableFake{1337}));
}

TEMPLATE_LIST_TEST_CASE(
    "and_map algorithm invokes its action without any arguments, if the value-type is void.",
    "[algorithm]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;

    SECTION("For nullables.")
    {
        using Input = testing::NullableFake<void>;

        mimicpp::Mock<int() const> const action{};
        using Algorithm = detail::and_map_t<decltype(std::cref(action))>;
        STATIC_REQUIRE(gimo::applicable_to<typename with_qualification::template type<Input>, Algorithm>);
        Algorithm const algorithm{std::cref(action)};

        Input source{};
        {
            SCOPED_EXP action.expect_call()
                and finally::returns(42);
            decltype(auto) result = algorithm(with_qualification::cast(source));
            STATIC_REQUIRE(std::same_as<testing::NullableFake<int>, decltype(result)>);
            REQUIRE(result);
            CHECK(42 == *result);
        }

        Input empty{null_v<Input>};
        decltype(auto) result = algorithm(with_qualification::cast(empty));
        CHECK(!result);
    }

    SECTION("For expected-likes.")
    {
        using Input = testing::ExpectedFake<void>;

        mimicpp::Mock<int() const> const action{};
        using Algorithm = detail::and_map_t<decltype(std::cref(action))>;
        STATIC_REQUIRE(gimo::applicable_to<typename with_qualification::template type<Input>, Algorithm>);
        Algorithm const algorithm{std::cref(action)};

        Input source{};
        {
            SCOPED_EXP action.expect_call()
                and finally::returns(42);
            decltype(auto) result = algorithm(with_qualification::cast(source));
            STATIC_REQUIRE(std::same_as<testing::ExpectedFake<int>, decltype(result)>);
            REQUIRE(result);
            CHECK(42 == *result);
        }

        Input empty{Input::from_error("An error.")};
        decltype(auto) result = algorithm(with_qualification::cast(empty));
        REQUIRE(!result);
        CHECK("An error." == result.error());
    }
}

TEST_CASE(
    "and_map algorithm rejects actions requiring an argument, if the value-type is void.",
    "[algorithm]")
{
    STATIC_CHECK(!gimo::applicable_to<testing::NullableFake<void>, detail::and_map_t<decltype([](int) { return 42; })>>);
}
