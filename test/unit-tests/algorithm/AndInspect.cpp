//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "gimo/algorithm/AndInspect.hpp"

#include <memory>
#include <optional>
#include <string>
#include <utility>

#include "TestCommons.hpp"

using namespace gimo;

namespace
{
    using Nullable = testing::NullableFake<int>;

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
    "and_inspect algorithm invokes its action only when the input has a value.",
    "[algorithm]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;

    mimicpp::Mock<
        void(int const&)&,
        void(int const&) const&,
        void(int const&)&&,
        void(int const&) const&&>
        action{};

    using Algorithm = detail::and_inspect_t<decltype(action)>;
    STATIC_REQUIRE(gimo::applicable_to<Nullable, typename with_qualification::template type<Algorithm>>);

    SECTION("When input has a value, the action is invoked and the value is propagated.")
    {
        constexpr Nullable opt{1337};

        SCOPED_EXP with_qualification::cast(action).expect_call(1337);

        Algorithm andInspect{std::move(action)};
        decltype(auto) result = with_qualification::cast(andInspect)(opt);
        STATIC_REQUIRE(std::same_as<Nullable, decltype(result)>);
        REQUIRE(result);
        CHECK(1337 == *result);
    }

    SECTION("When input has no value, the action is not invoked and null is propagated.")
    {
        Algorithm andInspect{std::move(action)};
        constexpr Nullable opt{null_v<Nullable>};

        decltype(auto) result = with_qualification::cast(andInspect)(opt);
        STATIC_REQUIRE(std::same_as<Nullable, decltype(result)>);
        CHECK(!result);
    }
}

TEMPLATE_LIST_TEST_CASE(
    "and_inspect algorithm accepts nullables with any cv-ref qualification.",
    "[algorithm]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;

    mimicpp::Mock<void(int const&) const> const action{};

    using Algorithm = detail::and_inspect_t<decltype(std::cref(action))>;
    STATIC_REQUIRE(gimo::applicable_to<typename with_qualification::template type<Nullable>, Algorithm const&>);

    Algorithm const andInspect{std::cref(action)};

    SECTION("When input has a value, the action is invoked with it.")
    {
        Nullable opt{1337};

        SCOPED_EXP action.expect_call(matches::instance(*std::as_const(opt)));

        decltype(auto) result = andInspect(with_qualification::cast(opt));
        STATIC_REQUIRE(std::same_as<Nullable, decltype(result)>);
        REQUIRE(result);
        CHECK(1337 == *result);
    }

    SECTION("When input has no value, the action is not invoked.")
    {
        Nullable opt{null_v<Nullable>};

        decltype(auto) result = andInspect(with_qualification::cast(opt));
        STATIC_REQUIRE(std::same_as<Nullable, decltype(result)>);
        CHECK(!result);
    }
}

TEMPLATE_LIST_TEST_CASE(
    "and_inspect algorithm always accesses the value via const lvalue.",
    "[algorithm]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;

    mimicpp::Mock<
        void(int const&) const,
        void(int&) const,
        void(int&&) const,
        void(int const&&) const> const action{};

    using Algorithm = detail::and_inspect_t<decltype(std::cref(action))>;
    STATIC_REQUIRE(gimo::applicable_to<typename with_qualification::template type<Nullable>, Algorithm const&>);

    Algorithm const andInspect{std::cref(action)};

    Nullable opt{1337};
    SCOPED_EXP action.expect_call(matches::type<int const&>)
        and expect::arg<0>(matches::instance(*opt));

    decltype(auto) result = andInspect(with_qualification::cast(opt));
    STATIC_REQUIRE(std::same_as<Nullable, decltype(result)>);
    REQUIRE(result);
    CHECK(1337 == *result);
}

TEMPLATE_LIST_TEST_CASE(
    "and_inspect algorithm supports expected_like types.",
    "[algorithm]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;
    using Expected = testing::ExpectedFake<int>;

    mimicpp::Mock<void(int const&) const> const action{};

    using Algorithm = detail::and_inspect_t<decltype(std::cref(action))>;
    STATIC_REQUIRE(gimo::applicable_to<typename with_qualification::template type<Expected>, Algorithm const&>);

    Algorithm const andInspect{std::cref(action)};

    SECTION("When input holds a value, the action is invoked with it and the value is propagated.")
    {
        Expected expected{1337};

        SCOPED_EXP action.expect_call(matches::instance(*std::as_const(expected)));

        decltype(auto) result = andInspect(with_qualification::cast(expected));
        STATIC_REQUIRE(std::same_as<Expected, decltype(result)>);
        REQUIRE(result);
        CHECK(1337 == *result);
    }

    SECTION("When input holds an error, the action is not invoked and the error is propagated.")
    {
        auto expected = Expected::from_error("An error.");

        decltype(auto) result = andInspect(with_qualification::cast(expected));
        STATIC_REQUIRE(std::same_as<Expected, decltype(result)>);
        REQUIRE(!result);
        CHECK("An error." == result.error());
    }
}

TEST_CASE(
    "and_inspect algorithm requires an action accepting the value and returning void.",
    "[algorithm]")
{
    SECTION("Actions accepting the value as const lvalue or by value are accepted.")
    {
        STATIC_CHECK(gimo::applicable_to<Nullable, detail::and_inspect_t<ReturnAsWith<void, int const&>>>);
        STATIC_CHECK(gimo::applicable_to<Nullable, detail::and_inspect_t<ReturnAsWith<void, int>>>);
        STATIC_CHECK(gimo::applicable_to<Nullable, detail::and_inspect_t<decltype([](auto const&) {})>>);
    }

    SECTION("Actions, which may alter the value, are rejected.")
    {
        STATIC_CHECK(!gimo::applicable_to<Nullable, detail::and_inspect_t<ReturnAsWith<void, int&>>>);
        STATIC_CHECK(!gimo::applicable_to<Nullable, detail::and_inspect_t<ReturnAsWith<void, int&&>>>);
        STATIC_CHECK(!gimo::applicable_to<Nullable&&, detail::and_inspect_t<ReturnAsWith<void, int&&>>>);
    }

    SECTION("Nullary actions are rejected.")
    {
        STATIC_CHECK(!gimo::applicable_to<Nullable, detail::and_inspect_t<decltype([] {})>>);
    }

    SECTION("Actions returning anything but void are rejected.")
    {
        STATIC_CHECK(!gimo::applicable_to<Nullable, detail::and_inspect_t<ReturnAsWith<int, int const&>>>);
        STATIC_CHECK(!gimo::applicable_to<Nullable, detail::and_inspect_t<ReturnAsWith<Nullable, int const&>>>);
    }
}

TEST_CASE(
    "and_inspect algorithm requires a forwardable input.",
    "[algorithm]")
{
    using Opt = testing::NullableFake<std::unique_ptr<int>>;
    using Action = ReturnAsWith<void, std::unique_ptr<int> const&>;

    STATIC_CHECK(gimo::applicable_to<Opt, detail::and_inspect_t<Action>>);
    STATIC_CHECK(gimo::applicable_to<Opt&&, detail::and_inspect_t<Action>>);
    STATIC_CHECK(!gimo::applicable_to<Opt&, detail::and_inspect_t<Action>>);
    STATIC_CHECK(!gimo::applicable_to<Opt const&, detail::and_inspect_t<Action>>);
    STATIC_CHECK(!gimo::applicable_to<Opt const&&, detail::and_inspect_t<Action>>);
}

TEMPLATE_LIST_TEST_CASE(
    "and_inspect algorithm forwards the input as-is to the next step.",
    "[algorithm]",
    testing::with_qualification_list)
{
    using matches::_;
    using with_qualification = TestType;
    using InputRef = with_qualification::template type<Nullable>;

    mimicpp::Mock<void(int const&) const> const action{};
    auto const step0 = detail::and_inspect_t<decltype(std::cref(action))>{std::cref(action)};

    using StepMock = testing::AlgorithmMock<std::identity>;
    StepMock step1{};
    StepMock step2{};

    SECTION("When input has a value.")
    {
        Nullable opt{42};

        SCOPED_EXP action.expect_call(42);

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

        auto& on_null = testing::AlgorithmMockTraits::on_null_<std::identity&, InputRef, StepMock&>;
        SCOPED_EXP on_null.expect_call(_, matches::instance(opt), matches::instance(step2))
            and finally::returns(1337);

        decltype(auto) result = std::invoke(step0, with_qualification::cast(opt), step1, step2);
        STATIC_REQUIRE(std::same_as<std::optional<int>, decltype(result)>);
        CHECK(1337 == result);
    }
}

TEMPLATE_LIST_TEST_CASE(
    "and_inspect algorithm moves the input into the result only, if the input is a non-const rvalue.",
    "[algorithm][move]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;
    using Input = testing::NullableFake<testing::Tracked>;

    auto const andInspect = detail::and_inspect_t<decltype([](testing::Tracked const&) {})>{};

    Input input{1337}; // constructed in-place, no move involved
    SCOPED_EXP (*input).expect_relocate()
        and expect::times(expected_moves_v<with_qualification>);

    decltype(auto) result = std::invoke(andInspect, with_qualification::cast(input));
    STATIC_REQUIRE(std::same_as<Input, decltype(result)>);
    REQUIRE(result);
    CHECK(1337 == (*result).value);
}

TEMPLATE_LIST_TEST_CASE(
    "and_inspect algorithm never moves the input, if it's propagated to the next step.",
    "[algorithm][move]",
    testing::with_qualification_list)
{
    using matches::_;
    using with_qualification = TestType;
    using Input = testing::NullableFake<testing::Tracked>;
    using InputRef = with_qualification::template type<Input>;

    auto const andInspect = detail::and_inspect_t<decltype([](testing::Tracked const&) {})>{};
    UntrackedStepMock next{};

    Input input{1337};
    SCOPED_EXP (*input).expect_relocate()
        and expect::never();

    auto& on_value = UntrackedStepTraits::on_value_<std::identity&, InputRef>;
    SCOPED_EXP on_value.expect_call(_, matches::instance(input))
        and finally::returns(42);

    decltype(auto) result = std::invoke(andInspect, with_qualification::cast(input), next);
    STATIC_REQUIRE(std::same_as<std::optional<int>, decltype(result)>);
    CHECK(42 == result);
}

TEMPLATE_LIST_TEST_CASE(
    "gimo::and_inspect creates an appropriate pipeline.",
    "[algorithm]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;

    mimicpp::Mock<void(int) const> const inner{};
    auto action = [&](int const value) { inner(value); };
    using DummyAction = decltype(action);

    decltype(auto) pipeline = and_inspect(with_qualification::cast(action));
    STATIC_CHECK(std::same_as<Pipeline<detail::and_inspect_t<DummyAction>>, decltype(pipeline)>);
    STATIC_CHECK(gimo::applicable_to<Nullable, detail::and_inspect_t<DummyAction>>);
    STATIC_CHECK(gimo::processable_by<Nullable, decltype(pipeline)>);

    SECTION("When input has a value, the action is invoked.")
    {
        SCOPED_EXP inner.expect_call(1337);
        CHECK(1337 == *pipeline.apply(Nullable{1337}));
    }

    SECTION("When input has no value, the action is not invoked.")
    {
        CHECK(!pipeline.apply(Nullable{null_v<Nullable>}));
    }
}
