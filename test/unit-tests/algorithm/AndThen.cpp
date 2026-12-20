//          Copyright Dominic (DNKpp) Koepke 2025-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "gimo/algorithm/AndThen.hpp"

#include "TestCommons.hpp"

#include <functional>
#include <memory>
#include <string>
#include <string_view>

using namespace gimo;

TEMPLATE_LIST_TEST_CASE(
    "and_then algorithm invokes its action only when the input has a value.",
    "[algorithm]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;

    mimicpp::Mock<
        testing::NullableFake<int>(float) &,
        testing::NullableFake<int>(float) const&,
        testing::NullableFake<int>(float) &&,
        testing::NullableFake<int>(float) const&&>
        action{};

    using Algorithm = detail::and_then_t<decltype(action)>;
    STATIC_REQUIRE(gimo::applicable_to<testing::NullableFake<float>, typename with_qualification::template type<Algorithm>>);

    SECTION("When input has a value, the action is invoked.")
    {
        constexpr testing::NullableFake opt{1337.f};

        SCOPED_EXP with_qualification::cast(action).expect_call(1337.f)
            and finally::returns(testing::NullableFake{42});

        Algorithm andThen{std::move(action)};
        decltype(auto) result = with_qualification::cast(andThen)(opt);
        STATIC_REQUIRE(std::same_as<testing::NullableFake<int>, decltype(result)>);
        REQUIRE(result);
        CHECK(42 == *result);
    }

    SECTION("When input is empty, action is not invoked.")
    {
        constexpr testing::NullableFake<float> opt{null_v<testing::NullableFake<float>>};
        Algorithm andThen{std::move(action)};

        decltype(auto) result = with_qualification::cast(andThen)(opt);
        STATIC_REQUIRE(std::same_as<testing::NullableFake<int>, decltype(result)>);
        CHECK(!result);
    }
}

TEMPLATE_LIST_TEST_CASE(
    "and_then algorithm accepts nullables with any cv-ref qualification.",
    "[algorithm]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;

    mimicpp::Mock<
        testing::NullableFake<int>(float&) const,
        testing::NullableFake<int>(float const&) const,
        testing::NullableFake<int>(float&&) const,
        testing::NullableFake<int>(float const&&) const>
        action{};
    using Algorithm = detail::and_then_t<decltype(std::cref(action))>;
    STATIC_REQUIRE(gimo::applicable_to<testing::NullableFake<float>, typename with_qualification::template type<Algorithm>>);

    Algorithm const andThen{std::cref(action)};
    testing::NullableFake opt{1337.f};

    using ExpectedRef = with_qualification::template type<float>;
    SCOPED_EXP action.expect_call(matches::type<ExpectedRef>)
        and expect::arg<0>(matches::eq(1337.f))
        and finally::returns(testing::NullableFake{42});
    decltype(auto) result = andThen(with_qualification::cast(opt));
    STATIC_REQUIRE(std::same_as<testing::NullableFake<int>, decltype(result)>);
    REQUIRE(result);
    CHECK(42 == *result);
}

TEMPLATE_LIST_TEST_CASE(
    "and_then algorithm supports expected_like types.",
    "[algorithm]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;

    mimicpp::Mock<
        testing::ExpectedFake<int>(float) &,
        testing::ExpectedFake<int>(float) const&,
        testing::ExpectedFake<int>(float) &&,
        testing::ExpectedFake<int>(float) const&&>
        action{};

    using Algorithm = detail::and_then_t<decltype(action)>;
    STATIC_REQUIRE(gimo::applicable_to<testing::ExpectedFake<float>, typename with_qualification::template type<Algorithm>>);

    SECTION("When input has a value, the action is invoked.")
    {
        testing::ExpectedFake const expected{1337.f};

        SCOPED_EXP with_qualification::cast(action).expect_call(1337.f)
            and finally::returns(42);

        Algorithm andThen{std::move(action)};
        decltype(auto) result = std::invoke(with_qualification::cast(andThen), expected);
        STATIC_REQUIRE(std::same_as<testing::ExpectedFake<int>, decltype(result)>);
        CHECK(42 == *result);
    }

    SECTION("When input holds an error, the error is forwarded.")
    {
        auto const expected = testing::ExpectedFake<float>::from_error("An error.");
        Algorithm andThen{std::move(action)};

        decltype(auto) result = std::invoke(with_qualification::cast(andThen), expected);
        STATIC_REQUIRE(std::same_as<testing::ExpectedFake<int>, decltype(result)>);
        CHECK(!result);
        CHECK_THAT(
            result.error(),
            Catch::Matchers::Equals("An error."));
    }
}

namespace
{
    class OtherExpected
        : public testing::ExpectedFake<int>
    {
    public:
        using ExpectedFake::ExpectedFake;

        [[nodiscard]]
        explicit OtherExpected(ExpectedFake expected)
            : ExpectedFake{std::move(expected)}
        {
        }
    };
}

template <>
struct gimo::traits<OtherExpected>
{
    static constexpr OtherExpected::null_t null{};

    [[nodiscard]]
    static OtherExpected from_error(std::string error)
    {
        return OtherExpected{testing::ExpectedFake<int>::from_error(std::move(error))};
    }
};

TEMPLATE_LIST_TEST_CASE(
    "and_then algorithm supports different expected_like results, if the error-type is the same.",
    "[algorithm]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;
    using Source = testing::ExpectedFake<float>;

    mimicpp::Mock<OtherExpected(float) const> const action{};
    using Algorithm = detail::and_then_t<decltype(std::cref(action))>;
    STATIC_REQUIRE(gimo::applicable_to<typename with_qualification::template type<Source>, Algorithm>);
    Algorithm const andThen{std::cref(action)};

    SECTION("When input has a value, the action is invoked.")
    {
        Source source{1337.f};

        SCOPED_EXP action.expect_call(1337.f)
            and finally::returns(OtherExpected{42});

        decltype(auto) result = andThen(with_qualification::cast(source));
        STATIC_REQUIRE(std::same_as<OtherExpected, decltype(result)>);
        REQUIRE(result);
        CHECK(42 == *result);
    }

    SECTION("When input holds an error, the error is forwarded.")
    {
        auto source = Source::from_error("An error.");

        decltype(auto) result = andThen(with_qualification::cast(source));
        STATIC_REQUIRE(std::same_as<OtherExpected, decltype(result)>);
        REQUIRE(!result);
        CHECK("An error." == result.error());
    }
}

TEST_CASE(
    "and_then algorithm rejects expected_like results with a different error-type.",
    "[algorithm]")
{
    using testing::ExpectedFake;

    STATIC_CHECK(!gimo::applicable_to<
                 ExpectedFake<int, std::string>,
                 detail::and_then_t<decltype([](int const v) { return ExpectedFake<int, std::string_view>{v}; })>>);
    STATIC_CHECK(!gimo::applicable_to<
                 ExpectedFake<int, int>,
                 detail::and_then_t<decltype([](int const v) { return ExpectedFake<int, long>{v}; })>>);
}

TEMPLATE_LIST_TEST_CASE(
    "gimo::and_then creates an appropriate pipeline.",
    "[algorithm]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;

    mimicpp::Mock<testing::NullableFake<float>(int) const> const inner{};
    auto action = [&](int const v) { return inner(v); };
    using DummyAction = decltype(action);

    decltype(auto) pipeline = and_then(with_qualification::cast(action));
    STATIC_CHECK(std::same_as<Pipeline<detail::and_then_t<DummyAction>>, decltype(pipeline)>);
    STATIC_CHECK(gimo::applicable_to<testing::NullableFake<int>, detail::and_then_t<DummyAction>>);
    STATIC_CHECK(gimo::processable_by<testing::NullableFake<int>, decltype(pipeline)>);

    SCOPED_EXP inner.expect_call(1337)
        and finally::returns(testing::NullableFake{4.2f});
    CHECK(testing::NullableFake{4.2f} == pipeline(testing::NullableFake{1337}));
}

TEMPLATE_LIST_TEST_CASE(
    "and_then algorithm invokes its action without any arguments, if the value-type is void.",
    "[algorithm]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;

    SECTION("For nullables.")
    {
        using Input = testing::NullableFake<void>;

        mimicpp::Mock<testing::NullableFake<int>() const> const action{};
        using Algorithm = detail::and_then_t<decltype(std::cref(action))>;
        STATIC_REQUIRE(gimo::applicable_to<typename with_qualification::template type<Input>, Algorithm>);
        Algorithm const algorithm{std::cref(action)};

        Input source{};
        {
            SCOPED_EXP action.expect_call()
                and finally::returns(testing::NullableFake{42});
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

        mimicpp::Mock<testing::ExpectedFake<int>() const> const action{};
        using Algorithm = detail::and_then_t<decltype(std::cref(action))>;
        STATIC_REQUIRE(gimo::applicable_to<typename with_qualification::template type<Input>, Algorithm>);
        Algorithm const algorithm{std::cref(action)};

        Input source{};
        {
            SCOPED_EXP action.expect_call()
                and finally::returns(testing::ExpectedFake{42});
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
    "and_then algorithm rejects actions requiring an argument, if the value-type is void.",
    "[algorithm]")
{
    STATIC_CHECK(!gimo::applicable_to<
                 testing::NullableFake<void>,
                 detail::and_then_t<decltype([](int) { return testing::NullableFake<int>{42}; })>>);
}

TEMPLATE_LIST_TEST_CASE(
    "and_then algorithm yields an independent nullable, if the action returns a reference.",
    "[algorithm]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;
    using Nullable = testing::NullableFake<std::string>;
    using ResultRef = with_qualification::template type<Nullable>;

    Nullable source{"value"};
    auto const action = [&](int) -> ResultRef { return with_qualification::cast(source); };
    using Algorithm = detail::and_then_t<decltype(action)>;
    STATIC_REQUIRE(gimo::applicable_to<testing::NullableFake<int>, Algorithm>);

    decltype(auto) result = Algorithm{action}(testing::NullableFake{42});
    STATIC_REQUIRE(std::same_as<Nullable, decltype(result)>);
    REQUIRE(result);
    CHECK("value" == *result);
}

TEST_CASE(
    "and_then algorithm accepts pointers to members, which are nullable.",
    "[algorithm]")
{
    struct Source
    {
        testing::NullableFake<std::unique_ptr<int>> member;
    };

    using Input = testing::NullableFake<Source>;
    using Algorithm = detail::and_then_t<decltype(&Source::member)>;

    STATIC_CHECK(!gimo::applicable_to<Input&, Algorithm>);
    STATIC_REQUIRE(gimo::applicable_to<Input, Algorithm>);

    Input input{Source{testing::NullableFake{std::make_unique<int>(42)}}};
    auto const result = gimo::apply(std::move(input), and_then(&Source::member));
    REQUIRE(result);
    CHECK(42 == **result);
}
