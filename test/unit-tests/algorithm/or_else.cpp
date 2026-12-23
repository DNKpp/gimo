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
#include <utility>

using namespace gimo;

TEMPLATE_LIST_TEST_CASE(
    "or_else algorithm invokes its action only when the input has no value.",
    "[algorithm]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;
    using Nullable = testing::NullableFake<int>;

    mimicpp::Mock<
        Nullable() &,
        Nullable() const&,
        Nullable() &&,
        Nullable() const&&>
        action{};

    using Algorithm = detail::or_else_t<decltype(action)>;
    STATIC_REQUIRE(gimo::applicable_to<Nullable, typename with_qualification::template type<Algorithm>>);

    SECTION("When input has no value, the action is invoked.")
    {
        constexpr Nullable opt{detail::null_v<Nullable>};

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
    using Nullable = testing::NullableFake<int>;

    mimicpp::Mock<Nullable() const> const action{};

    using Algorithm = detail::or_else_t<decltype(std::cref(action))>;
    STATIC_REQUIRE(gimo::applicable_to<typename with_qualification::template type<Nullable>, Algorithm const&>);

    Algorithm const orElse{std::cref(action)};

    SECTION("When input has no value, the action is invoked.")
    {
        Nullable opt{detail::null_v<Nullable>};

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
    "or_else algorithm supports expected_like types.",
    "[algorithm]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;

    mimicpp::Mock<
        testing::ExpectedFake<int>() &,
        testing::ExpectedFake<int>() const&,
        testing::ExpectedFake<int>() &&,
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
    using Nullable = testing::NullableFake<int>;

    mimicpp::Mock<testing::NullableFake<int>() const> const inner{};
    auto action = [&] { return inner(); };
    using DummyAction = decltype(action);

    decltype(auto) pipeline = or_else(with_qualification::cast(action));
    STATIC_CHECK(std::same_as<Pipeline<detail::or_else_t<DummyAction>>, decltype(pipeline)>);
    STATIC_CHECK(gimo::applicable_to<Nullable, detail::or_else_t<DummyAction>>);
    STATIC_CHECK(gimo::processable_by<Nullable, decltype(pipeline)>);

    SCOPED_EXP inner.expect_call()
        and finally::returns(1337);
    CHECK(1337 == *pipeline(Nullable{detail::null_v<Nullable>}));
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
    "or_else algorithm is only applicable, if the action returns the same nullable-type or a nullable with the same value-type.",
    "[algorithm]")
{
    using Opt = testing::NullableFake<int>;

    SECTION("Actions returning the exact same nullable-type are accepted.")
    {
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

    SECTION("Actions returning void are rejected.")
    {
        STATIC_CHECK(!gimo::applicable_to<Opt, detail::or_else_t<ReturnAs<void>>>);
        STATIC_CHECK(!gimo::applicable_to<testing::ExpectedFake<int>, detail::or_else_t<ReturnAs<void>>>);
    }

    SECTION("Actions returning a qualified type are accepted, if an independent object can be created.")
    {
        STATIC_CHECK(gimo::applicable_to<Opt, detail::or_else_t<ReturnAs<Opt&>>>);
        STATIC_CHECK(gimo::applicable_to<Opt, detail::or_else_t<ReturnAs<Opt const&>>>);
        STATIC_CHECK(gimo::applicable_to<Opt, detail::or_else_t<ReturnAs<Opt&&>>>);
        STATIC_CHECK(gimo::applicable_to<Opt, detail::or_else_t<ReturnAs<Opt const>>>);
        STATIC_CHECK(gimo::applicable_to<Opt, detail::or_else_t<ReturnAs<testing::ExpectedFake<int>&>>>);

        using MoveOnly = testing::NullableFake<std::unique_ptr<int>>;
        STATIC_CHECK(gimo::applicable_to<MoveOnly, detail::or_else_t<ReturnAs<MoveOnly&&>>>);
        STATIC_CHECK(!gimo::applicable_to<MoveOnly, detail::or_else_t<ReturnAs<MoveOnly&>>>);
        STATIC_CHECK(!gimo::applicable_to<MoveOnly, detail::or_else_t<ReturnAs<MoveOnly const&>>>);
    }
}

TEST_CASE(
    "or_else algorithm requires the result to be constructible from the input or its value.",
    "[algorithm]")
{
    using Opt = testing::NullableFake<std::unique_ptr<int>>;
    using Other = testing::ExpectedFake<std::unique_ptr<int>>;

    SECTION("When the action returns the same nullable-type, but neither the input nor its value can be copied.")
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
    STATIC_REQUIRE(gimo::applicable_to<typename with_qualification::template type<testing::NullableFake<int>>, Algorithm const&>);

    Algorithm const orElse{std::cref(action)};

    SECTION("When input has a value, the action is not invoked and the value is transferred into the action's return-type.")
    {
        testing::NullableFake<int> opt{1337};

        decltype(auto) result = orElse(with_qualification::cast(opt));
        STATIC_REQUIRE(std::same_as<testing::ExpectedFake<int>, decltype(result)>);
        REQUIRE(result);
        CHECK(1337 == *result);
    }

    SECTION("When input has no value, the action is invoked and its result is returned.")
    {
        testing::NullableFake<int> opt{detail::null_v<testing::NullableFake<int>>};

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
    mimicpp::Mock<testing::NullableFake<int>() const> const action{};

    using Algorithm = detail::or_else_t<decltype(std::cref(action))>;
    Algorithm const orElse{std::cref(action)};

    SECTION("When input holds a value, the action is not invoked and the value is transferred into the action's return-type.")
    {
        testing::ExpectedFake const expected{1337};

        decltype(auto) result = orElse(expected);
        STATIC_REQUIRE(std::same_as<testing::NullableFake<int>, decltype(result)>);
        REQUIRE(result);
        CHECK(1337 == *result);
    }

    SECTION("When input holds an error, the action is invoked and its result is returned.")
    {
        auto const expected = testing::ExpectedFake<int>::from_error("An error.");

        SCOPED_EXP action.expect_call()
            and finally::returns(testing::NullableFake<int>{42});

        decltype(auto) result = orElse(expected);
        STATIC_REQUIRE(std::same_as<testing::NullableFake<int>, decltype(result)>);
        REQUIRE(result);
        CHECK(42 == *result);
    }
}

TEMPLATE_LIST_TEST_CASE(
    "or_else algorithm constructs the result from the value, if the input itself can not be propagated.",
    "[algorithm]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;
    using Input = testing::ExpectedFake<int, std::unique_ptr<int>>;

    mimicpp::Mock<Input() const> const action{};
    using Algorithm = detail::or_else_t<decltype(std::cref(action))>;
    STATIC_REQUIRE(gimo::applicable_to<typename with_qualification::template type<Input>, Algorithm const&>);

    Algorithm const orElse{std::cref(action)};

    SECTION("When input holds a value, it is propagated.")
    {
        Input input{1337};

        decltype(auto) result = orElse(with_qualification::cast(input));
        STATIC_REQUIRE(std::same_as<Input, decltype(result)>);
        REQUIRE(result);
        CHECK(1337 == *result);
    }

    SECTION("When input holds an error, the action is invoked.")
    {
        auto input = Input::from_error(std::make_unique<int>(42));

        SCOPED_EXP action.expect_call()
            and finally::returns_result_of([] { return Input{1337}; });

        decltype(auto) result = orElse(with_qualification::cast(input));
        STATIC_REQUIRE(std::same_as<Input, decltype(result)>);
        REQUIRE(result);
        CHECK(1337 == *result);
    }
}

TEST_CASE(
    "or_else algorithm moves the value of an rvalue input into the action's return-type.",
    "[algorithm]")
{
    using Other = testing::ExpectedFake<std::unique_ptr<int>>;

    auto const orElse = detail::or_else_t<decltype([] { return Other::from_error("An error."); })>{};

    testing::NullableFake opt{std::make_unique<int>(1337)};
    int const* const ptr = (*opt).get();

    decltype(auto) result = orElse(std::move(opt));
    STATIC_REQUIRE(std::same_as<Other, decltype(result)>);
    REQUIRE(result);
    CHECK(ptr == (*result).get());
}

TEMPLATE_LIST_TEST_CASE(
    "or_else algorithm forwards a mutable rvalue input on the value path and copies other ones, if it's the action's return-type.",
    "[algorithm]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;
    using InputRef = with_qualification::template type<testing::NullableFake<int>>;
    using Traits = detail::or_else::traits;

    auto const action = [] { return testing::NullableFake<int>{43}; };

    testing::NullableFake<int> input{42};

    decltype(auto) result = Traits::on_value(action, with_qualification::cast(input));
    if constexpr (std::same_as<testing::NullableFake<int>&&, InputRef&&>)
    {
        STATIC_REQUIRE(std::same_as<InputRef, decltype(result)>);
        CHECK(&input == std::addressof(result));
    }
    else
    {
        STATIC_REQUIRE(std::same_as<testing::NullableFake<int>, decltype(result)>);
        CHECK(42 == *result);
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
}

TEMPLATE_LIST_TEST_CASE(
    "or_else algorithm moves the input into the result only, if the input itself is propagated from a non-const rvalue.",
    "[algorithm][move]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;
    using Input = testing::NullableFake<testing::Tracked>;

    auto const orElse = detail::or_else_t<decltype([] { return Input{detail::null_v<Input>}; })>{};

    Input input{1337}; // constructed in-place, no move involved
    SCOPED_EXP(*input).expect_relocate()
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

    auto const orElse = detail::or_else_t<decltype([] { return Other::from_error("An error."); })>{};

    Input input{1337};
    SCOPED_EXP(*input).expect_relocate()
        and expect::times(expected_moves_v<with_qualification>);

    decltype(auto) result = std::invoke(orElse, with_qualification::cast(input));
    STATIC_REQUIRE(std::same_as<Other, decltype(result)>);
    REQUIRE(result);
    CHECK(1337 == (*result).value);
}

TEMPLATE_LIST_TEST_CASE(
    "or_else algorithm never moves the action's result.",
    "[algorithm][move]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;
    using Input = testing::NullableFake<testing::Tracked>;

    // The returned object is a fresh instance without any relocation-expectations,
    // thus any move of it will be reported as a violation.
    auto const orElse = detail::or_else_t<decltype([] { return Input{42}; })>{};

    Input input{detail::null_v<Input>};

    decltype(auto) result = std::invoke(orElse, with_qualification::cast(input));
    STATIC_REQUIRE(std::same_as<Input, decltype(result)>);
    REQUIRE(result);
    CHECK(42 == (*result).value);
}

TEMPLATE_LIST_TEST_CASE(
    "or_else algorithm supports inputs without a value-type.",
    "[algorithm]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;
    using Input = testing::ExpectedFake<void>;
    using Output = testing::ExpectedFake<void, int>;

    mimicpp::Mock<Output() const> const action{};
    using Algorithm = detail::or_else_t<decltype(std::cref(action))>;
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

        SCOPED_EXP action.expect_call()
            and finally::returns(Output::from_error(1337));

        decltype(auto) result = algorithm(with_qualification::cast(input));
        STATIC_REQUIRE(std::same_as<Output, decltype(result)>);
        REQUIRE(!result);
        CHECK(1337 == result.error());
    }
}

TEMPLATE_LIST_TEST_CASE(
    "or_else algorithm yields an independent nullable, if the action returns a reference.",
    "[algorithm]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;
    using Nullable = testing::NullableFake<int>;
    using ResultRef = with_qualification::template type<Nullable>;

    Nullable source{42};
    auto const action = [&]() -> ResultRef { return with_qualification::cast(source); };
    using Algorithm = detail::or_else_t<decltype(action)>;
    STATIC_REQUIRE(gimo::applicable_to<testing::NullableFake<int>, Algorithm>);

    decltype(auto) result = Algorithm{action}(testing::NullableFake<int>{detail::null_v<testing::NullableFake<int>>});
    STATIC_REQUIRE(std::same_as<Nullable, decltype(result)>);
    REQUIRE(result);
    CHECK(42 == *result);
}
