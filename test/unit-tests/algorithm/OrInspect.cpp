//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "gimo/algorithm/OrInspect.hpp"

#include <memory>
#include <optional>
#include <string>
#include <utility>

#include "TestCommons.hpp"

using namespace gimo;

namespace
{
    using Nullable = testing::NullableFake<int>;

    template <typename Result>
    struct ReturnAs
    {
        Result operator()() const;
    };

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
    "or_inspect algorithm invokes its action only when the input has no value.",
    "[algorithm]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;

    mimicpp::Mock<
        void()&,
        void() const&,
        void()&&,
        void() const&&>
        action{};

    using Algorithm = detail::or_inspect_t<decltype(action)>;
    STATIC_REQUIRE(gimo::applicable_to<Nullable, typename with_qualification::template type<Algorithm>>);

    SECTION("When input has no value, the action is invoked and null is propagated.")
    {
        constexpr Nullable opt{null_v<Nullable>};

        SCOPED_EXP with_qualification::cast(action).expect_call();

        Algorithm orInspect{std::move(action)};
        decltype(auto) result = with_qualification::cast(orInspect)(opt);
        STATIC_REQUIRE(std::same_as<Nullable, decltype(result)>);
        CHECK(!result);
    }

    SECTION("When input has a value, the action is not invoked and the value is propagated.")
    {
        Algorithm orInspect{std::move(action)};
        constexpr Nullable opt{1337};

        decltype(auto) result = with_qualification::cast(orInspect)(opt);
        STATIC_REQUIRE(std::same_as<Nullable, decltype(result)>);
        REQUIRE(result);
        CHECK(1337 == *result);
    }
}

TEMPLATE_LIST_TEST_CASE(
    "or_inspect algorithm accepts nullables with any cv-ref qualification.",
    "[algorithm]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;

    mimicpp::Mock<void() const> const action{};

    using Algorithm = detail::or_inspect_t<decltype(std::cref(action))>;
    STATIC_REQUIRE(gimo::applicable_to<typename with_qualification::template type<Nullable>, Algorithm const&>);

    Algorithm const orInspect{std::cref(action)};

    SECTION("When input has no value, the action is invoked.")
    {
        Nullable opt{null_v<Nullable>};

        SCOPED_EXP action.expect_call();

        decltype(auto) result = orInspect(with_qualification::cast(opt));
        STATIC_REQUIRE(std::same_as<Nullable, decltype(result)>);
        CHECK(!result);
    }

    SECTION("When input has a value, the action is not invoked.")
    {
        Nullable opt{1337};

        decltype(auto) result = orInspect(with_qualification::cast(opt));
        STATIC_REQUIRE(std::same_as<Nullable, decltype(result)>);
        REQUIRE(result);
        CHECK(1337 == *result);
    }
}

TEMPLATE_LIST_TEST_CASE(
    "or_inspect algorithm passes the error of expected_like types as const lvalue.",
    "[algorithm]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;
    using Expected = testing::ExpectedFake<int>;

    mimicpp::Mock<void(std::string const&) const> const action{};

    using Algorithm = detail::or_inspect_t<decltype(std::cref(action))>;
    STATIC_REQUIRE(gimo::applicable_to<typename with_qualification::template type<Expected>, Algorithm const&>);

    Algorithm const orInspect{std::cref(action)};

    SECTION("When input holds an error, the action is invoked with it and the error is propagated.")
    {
        auto expected = Expected::from_error("An error.");

        SCOPED_EXP action.expect_call(matches::instance(std::as_const(expected).error()));

        decltype(auto) result = orInspect(with_qualification::cast(expected));
        STATIC_REQUIRE(std::same_as<Expected, decltype(result)>);
        REQUIRE(!result);
        CHECK("An error." == result.error());
    }

    SECTION("When input holds a value, the action is not invoked and the value is propagated.")
    {
        Expected expected{1337};

        decltype(auto) result = orInspect(with_qualification::cast(expected));
        STATIC_REQUIRE(std::same_as<Expected, decltype(result)>);
        REQUIRE(result);
        CHECK(1337 == *result);
    }
}

TEMPLATE_LIST_TEST_CASE(
    "or_inspect algorithm always accesses the error of expected_like types via const lvalue.",
    "[algorithm]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;
    using Expected = testing::ExpectedFake<int>;

    mimicpp::Mock<
        void(std::string const&) const,
        void(std::string&) const,
        void(std::string&&) const,
        void(std::string const&&) const> const action{};

    using Algorithm = detail::or_inspect_t<decltype(std::cref(action))>;
    STATIC_REQUIRE(gimo::applicable_to<typename with_qualification::template type<Expected>, Algorithm const&>);

    Algorithm const orInspect{std::cref(action)};

    auto expected = Expected::from_error("An error.");
    SCOPED_EXP action.expect_call(matches::type<std::string const&>)
        and expect::arg<0>(matches::instance(expected.error()));

    decltype(auto) result = orInspect(with_qualification::cast(expected));
    STATIC_REQUIRE(std::same_as<Expected, decltype(result)>);
    REQUIRE(!result);
    CHECK("An error." == result.error());
}

TEST_CASE(
    "or_inspect algorithm requires an action accepting the error of expected_like types.",
    "[algorithm]")
{
    using Expected = testing::ExpectedFake<int>;

    SECTION("Actions accepting the error as const lvalue or by value are accepted.")
    {
        STATIC_CHECK(gimo::applicable_to<Expected, detail::or_inspect_t<ReturnAsWith<void, std::string const&>>>);
        STATIC_CHECK(gimo::applicable_to<Expected, detail::or_inspect_t<ReturnAsWith<void, std::string>>>);
        STATIC_CHECK(gimo::applicable_to<Expected, detail::or_inspect_t<decltype([](auto const&) {})>>);
    }

    SECTION("Actions, which may alter the error, are rejected.")
    {
        STATIC_CHECK(!gimo::applicable_to<Expected, detail::or_inspect_t<ReturnAsWith<void, std::string&>>>);
        STATIC_CHECK(!gimo::applicable_to<Expected, detail::or_inspect_t<ReturnAsWith<void, std::string&&>>>);
        STATIC_CHECK(!gimo::applicable_to<Expected&&, detail::or_inspect_t<ReturnAsWith<void, std::string&&>>>);
    }

    SECTION("Nullary actions are rejected.")
    {
        STATIC_CHECK(!gimo::applicable_to<Expected, detail::or_inspect_t<ReturnAs<void>>>);
    }

    SECTION("Actions returning anything but void are rejected.")
    {
        STATIC_CHECK(!gimo::applicable_to<Expected, detail::or_inspect_t<ReturnAsWith<int, std::string const&>>>);
        STATIC_CHECK(!gimo::applicable_to<Expected, detail::or_inspect_t<ReturnAsWith<Expected, std::string const&>>>);
    }
}

TEST_CASE(
    "or_inspect algorithm is only applicable on plain nullables, if the action is nullary and returns void.",
    "[algorithm]")
{
    SECTION("Nullary actions returning void are accepted.")
    {
        STATIC_CHECK(gimo::applicable_to<Nullable, detail::or_inspect_t<ReturnAs<void>>>);
    }

    SECTION("Actions returning anything else are rejected.")
    {
        STATIC_CHECK(!gimo::applicable_to<Nullable, detail::or_inspect_t<ReturnAs<int>>>);
        STATIC_CHECK(!gimo::applicable_to<Nullable, detail::or_inspect_t<ReturnAs<Nullable>>>);
        STATIC_CHECK(!gimo::applicable_to<Nullable, detail::or_inspect_t<ReturnAs<Nullable&>>>);
        STATIC_CHECK(!gimo::applicable_to<Nullable, detail::or_inspect_t<ReturnAs<testing::ExpectedFake<int>>>>);
    }

    SECTION("Actions requiring arguments are rejected.")
    {
        STATIC_CHECK(!gimo::applicable_to<Nullable, detail::or_inspect_t<decltype([](int) {})>>);
    }
}

TEST_CASE(
    "or_inspect algorithm requires a forwardable input.",
    "[algorithm]")
{
    using Opt = testing::NullableFake<std::unique_ptr<int>>;

    STATIC_CHECK(gimo::applicable_to<Opt, detail::or_inspect_t<ReturnAs<void>>>);
    STATIC_CHECK(gimo::applicable_to<Opt&&, detail::or_inspect_t<ReturnAs<void>>>);
    STATIC_CHECK(!gimo::applicable_to<Opt&, detail::or_inspect_t<ReturnAs<void>>>);
    STATIC_CHECK(!gimo::applicable_to<Opt const&, detail::or_inspect_t<ReturnAs<void>>>);
    STATIC_CHECK(!gimo::applicable_to<Opt const&&, detail::or_inspect_t<ReturnAs<void>>>);
}

TEST_CASE(
    "or_inspect algorithm propagates exceptions thrown by the action.",
    "[algorithm]")
{
    auto const orInspect = detail::or_inspect_t<decltype([] { throw 42; })>{};

    REQUIRE_THROWS_AS(orInspect(Nullable{null_v<Nullable>}), int);
}

TEMPLATE_LIST_TEST_CASE(
    "or_inspect algorithm forwards the input as-is to the next step.",
    "[algorithm]",
    testing::with_qualification_list)
{
    using matches::_;
    using with_qualification = TestType;
    using InputRef = with_qualification::template type<Nullable>;

    mimicpp::Mock<void() const> const action{};
    auto const step0 = detail::or_inspect_t<decltype(std::cref(action))>{std::cref(action)};

    using StepMock = testing::AlgorithmMock<std::identity>;
    StepMock step1{};
    StepMock step2{};

    SECTION("When input has a value.")
    {
        Nullable opt{42};

        auto& on_value = testing::AlgorithmMockTraits::on_value_<std::identity&, InputRef, StepMock&>;
        SCOPED_EXP on_value.expect_call(_, matches::instance(opt), matches::instance(step2))
            and finally::returns(1337);

        decltype(auto) result = std::invoke(step0, with_qualification::cast(opt), step1, step2);
        STATIC_REQUIRE(std::same_as<std::optional<int>, decltype(result)>);
        CHECK(1337 == result);
    }

    SECTION("When input is empty.")
    {
        Nullable opt{null_v<Nullable>};

        SCOPED_EXP action.expect_call();

        auto& on_null = testing::AlgorithmMockTraits::on_null_<std::identity&, InputRef, StepMock&>;
        SCOPED_EXP on_null.expect_call(_, matches::instance(opt), matches::instance(step2))
            and finally::returns(1337);

        decltype(auto) result = std::invoke(step0, with_qualification::cast(opt), step1, step2);
        STATIC_REQUIRE(std::same_as<std::optional<int>, decltype(result)>);
        CHECK(1337 == result);
    }
}

TEMPLATE_LIST_TEST_CASE(
    "or_inspect algorithm moves the input into the result only, if the input is a non-const rvalue.",
    "[algorithm][move]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;
    using Input = testing::NullableFake<testing::Tracked>;

    auto const orInspect = detail::or_inspect_t<decltype([] {})>{};

    Input input{1337}; // constructed in-place, no move involved
    SCOPED_EXP (*input).expect_relocate()
        and expect::times(expected_moves_v<with_qualification>);

    decltype(auto) result = std::invoke(orInspect, with_qualification::cast(input));
    STATIC_REQUIRE(std::same_as<Input, decltype(result)>);
    REQUIRE(result);
    CHECK(1337 == (*result).value);
}

TEMPLATE_LIST_TEST_CASE(
    "or_inspect algorithm never moves the input, if it's propagated to the next step.",
    "[algorithm][move]",
    testing::with_qualification_list)
{
    using matches::_;
    using with_qualification = TestType;
    using Input = testing::NullableFake<testing::Tracked>;
    using InputRef = with_qualification::template type<Input>;

    auto const orInspect = detail::or_inspect_t<decltype([] {})>{};
    UntrackedStepMock next{};

    Input input{1337};
    SCOPED_EXP (*input).expect_relocate()
        and expect::never();

    auto& on_value = UntrackedStepTraits::on_value_<std::identity&, InputRef>;
    SCOPED_EXP on_value.expect_call(_, matches::instance(input))
        and finally::returns(42);

    decltype(auto) result = std::invoke(orInspect, with_qualification::cast(input), next);
    STATIC_REQUIRE(std::same_as<std::optional<int>, decltype(result)>);
    CHECK(42 == result);
}

TEMPLATE_LIST_TEST_CASE(
    "gimo::or_inspect creates an appropriate pipeline.",
    "[algorithm]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;

    mimicpp::Mock<void() const> const inner{};
    auto action = [&] { inner(); };
    using DummyAction = decltype(action);

    decltype(auto) pipeline = or_inspect(with_qualification::cast(action));
    STATIC_CHECK(std::same_as<Pipeline<detail::or_inspect_t<DummyAction>>, decltype(pipeline)>);
    STATIC_CHECK(gimo::applicable_to<Nullable, detail::or_inspect_t<DummyAction>>);
    STATIC_CHECK(gimo::processable_by<Nullable, decltype(pipeline)>);

    SECTION("When input has no value, the action is invoked.")
    {
        SCOPED_EXP inner.expect_call();
        CHECK(!pipeline.apply(Nullable{null_v<Nullable>}));
    }

    SECTION("When input has a value, the action is not invoked.")
    {
        CHECK(1337 == *pipeline.apply(Nullable{1337}));
    }
}
