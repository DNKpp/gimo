//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "gimo/algorithm/AndTap.hpp"

#include <memory>
#include <optional>
#include <string>
#include <utility>

#include "TestCommons.hpp"

#include <functional>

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
}

TEMPLATE_LIST_TEST_CASE(
    "and_tap algorithm invokes its action only when the input has a value.",
    "[algorithm]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;

    mimicpp::Mock<
        void(int const&) &,
        void(int const&) const&,
        void(int const&) &&,
        void(int const&) const&&>
        action{};

    using Algorithm = detail::and_tap_t<decltype(action)>;
    STATIC_REQUIRE(gimo::applicable_to<Nullable, typename with_qualification::template type<Algorithm>>);

    SECTION("When input has a value, the action is invoked and the value is propagated.")
    {
        constexpr Nullable opt{1337};

        SCOPED_EXP with_qualification::cast(action).expect_call(1337);

        Algorithm andTap{std::move(action)};
        decltype(auto) result = with_qualification::cast(andTap)(opt);
        STATIC_REQUIRE(std::same_as<Nullable, decltype(result)>);
        REQUIRE(result);
        CHECK(1337 == *result);
    }

    SECTION("When input has no value, the action is not invoked and null is propagated.")
    {
        Algorithm andTap{std::move(action)};
        constexpr Nullable opt{next::detail::null_v<Nullable>};

        decltype(auto) result = with_qualification::cast(andTap)(opt);
        STATIC_REQUIRE(std::same_as<Nullable, decltype(result)>);
        CHECK(!result);
    }
}

TEMPLATE_LIST_TEST_CASE(
    "and_tap algorithm accepts nullables with any cv-ref qualification.",
    "[algorithm]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;

    mimicpp::Mock<void(int const&) const> const action{};

    using Algorithm = detail::and_tap_t<decltype(std::cref(action))>;
    STATIC_REQUIRE(gimo::applicable_to<typename with_qualification::template type<Nullable>, Algorithm const&>);

    Algorithm const andTap{std::cref(action)};

    SECTION("When input has a value, the action is invoked with it.")
    {
        Nullable opt{1337};

        SCOPED_EXP action.expect_call(matches::instance(*std::as_const(opt)));

        decltype(auto) result = andTap(with_qualification::cast(opt));
        STATIC_REQUIRE(std::same_as<Nullable, decltype(result)>);
        REQUIRE(result);
        CHECK(1337 == *result);
    }

    SECTION("When input has no value, the action is not invoked.")
    {
        Nullable opt{next::detail::null_v<Nullable>};

        decltype(auto) result = andTap(with_qualification::cast(opt));
        STATIC_REQUIRE(std::same_as<Nullable, decltype(result)>);
        CHECK(!result);
    }
}

TEMPLATE_LIST_TEST_CASE(
    "and_tap algorithm always accesses the value via const lvalue.",
    "[algorithm]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;

    mimicpp::Mock<
        void(int const&) const,
        void(int&) const,
        void(int&&) const,
        void(int const&&) const> const action{};

    using Algorithm = detail::and_tap_t<decltype(std::cref(action))>;
    STATIC_REQUIRE(gimo::applicable_to<typename with_qualification::template type<Nullable>, Algorithm const&>);

    Algorithm const andTap{std::cref(action)};

    Nullable opt{1337};
    SCOPED_EXP action.expect_call(matches::type<int const&>)
        and expect::arg<0>(matches::instance(*opt));

    decltype(auto) result = andTap(with_qualification::cast(opt));
    STATIC_REQUIRE(std::same_as<Nullable, decltype(result)>);
    REQUIRE(result);
    CHECK(1337 == *result);
}

TEMPLATE_LIST_TEST_CASE(
    "and_tap algorithm supports expected_like types.",
    "[algorithm]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;
    using Expected = testing::ExpectedFake<int>;

    mimicpp::Mock<void(int const&) const> const action{};

    using Algorithm = detail::and_tap_t<decltype(std::cref(action))>;
    STATIC_REQUIRE(gimo::applicable_to<typename with_qualification::template type<Expected>, Algorithm const&>);

    Algorithm const andTap{std::cref(action)};

    SECTION("When input holds a value, the action is invoked with it and the value is propagated.")
    {
        Expected expected{1337};

        SCOPED_EXP action.expect_call(matches::instance(*std::as_const(expected)));

        decltype(auto) result = andTap(with_qualification::cast(expected));
        STATIC_REQUIRE(std::same_as<Expected, decltype(result)>);
        REQUIRE(result);
        CHECK(1337 == *result);
    }

    SECTION("When input holds an error, the action is not invoked and the error is propagated.")
    {
        auto expected = Expected::from_error("An error.");

        decltype(auto) result = andTap(with_qualification::cast(expected));
        STATIC_REQUIRE(std::same_as<Expected, decltype(result)>);
        REQUIRE(!result);
        CHECK("An error." == result.error());
    }
}

TEST_CASE(
    "and_tap algorithm requires an action accepting the value and returning void.",
    "[algorithm]")
{
    SECTION("Actions accepting the value as const lvalue or by value are accepted.")
    {
        STATIC_CHECK(gimo::applicable_to<Nullable, detail::and_tap_t<ReturnAsWith<void, int const&>>>);
        STATIC_CHECK(gimo::applicable_to<Nullable, detail::and_tap_t<ReturnAsWith<void, int>>>);
        STATIC_CHECK(gimo::applicable_to<Nullable, detail::and_tap_t<decltype([](auto const&) {})>>);
    }

    SECTION("Actions, which may alter the value, are rejected.")
    {
        STATIC_CHECK(!gimo::applicable_to<Nullable, detail::and_tap_t<ReturnAsWith<void, int&>>>);
        STATIC_CHECK(!gimo::applicable_to<Nullable, detail::and_tap_t<ReturnAsWith<void, int&&>>>);
        STATIC_CHECK(!gimo::applicable_to<Nullable&&, detail::and_tap_t<ReturnAsWith<void, int&&>>>);
    }

    SECTION("Nullary actions are rejected.")
    {
        STATIC_CHECK(!gimo::applicable_to<Nullable, detail::and_tap_t<decltype([] {})>>);
    }

    SECTION("Actions returning anything but void are rejected.")
    {
        STATIC_CHECK(!gimo::applicable_to<Nullable, detail::and_tap_t<ReturnAsWith<int, int const&>>>);
        STATIC_CHECK(!gimo::applicable_to<Nullable, detail::and_tap_t<ReturnAsWith<Nullable, int const&>>>);
    }
}

TEST_CASE(
    "and_tap algorithm does not require a forwardable input, as it just passes it on.",
    "[algorithm]")
{
    using Opt = testing::NullableFake<std::unique_ptr<int>>;
    using Algorithm = detail::and_tap_t<ReturnAsWith<void, std::unique_ptr<int> const&>>;

    STATIC_CHECK(gimo::applicable_to<Opt, Algorithm>);
    STATIC_CHECK(gimo::applicable_to<Opt&&, Algorithm>);
    STATIC_CHECK(gimo::applicable_to<Opt&, Algorithm>);
    STATIC_CHECK(gimo::applicable_to<Opt const&, Algorithm>);
    STATIC_CHECK(gimo::applicable_to<Opt const&&, Algorithm>);
}

TEMPLATE_LIST_TEST_CASE(
    "and_tap algorithm yields the input itself on both paths.",
    "[algorithm]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;
    using InputRef = with_qualification::template type<Nullable>;
    using Traits = detail::and_tap::traits;

    auto const action = [](int const&) {};

    SECTION("When input has a value.")
    {
        Nullable input{42};

        decltype(auto) result = Traits::on_value(action, with_qualification::cast(input));
        STATIC_REQUIRE(std::same_as<InputRef, decltype(result)>);
        CHECK(&input == std::addressof(result));
    }

    SECTION("When input is empty.")
    {
        Nullable input{next::detail::null_v<Nullable>};

        decltype(auto) result = Traits::on_null(action, with_qualification::cast(input));
        STATIC_REQUIRE(std::same_as<InputRef, decltype(result)>);
        CHECK(&input == std::addressof(result));
    }
}

TEMPLATE_LIST_TEST_CASE(
    "and_tap algorithm moves the input into the result only, if the input is a non-const rvalue.",
    "[algorithm][move]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;
    using Input = testing::NullableFake<testing::Tracked>;

    auto const andTap = detail::and_tap_t<decltype([](testing::Tracked const&) {})>{};

    Input input{1337}; // constructed in-place, no move involved
    SCOPED_EXP(*input).expect_relocate()
        and expect::times(expected_moves_v<with_qualification>);

    decltype(auto) result = std::invoke(andTap, with_qualification::cast(input));
    STATIC_REQUIRE(std::same_as<Input, decltype(result)>);
    REQUIRE(result);
    CHECK(1337 == (*result).value);
}

TEMPLATE_LIST_TEST_CASE(
    "gimo::and_tap creates an appropriate pipeline.",
    "[algorithm]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;

    mimicpp::Mock<void(int) const> const inner{};
    auto action = [&](int const value) { inner(value); };
    using DummyAction = decltype(action);

    decltype(auto) pipeline = and_tap(with_qualification::cast(action));
    STATIC_CHECK(std::same_as<Pipeline<detail::and_tap_t<DummyAction>>, decltype(pipeline)>);
    STATIC_CHECK(gimo::applicable_to<Nullable, detail::and_tap_t<DummyAction>>);
    STATIC_CHECK(gimo::processable_by<Nullable, decltype(pipeline)>);

    SECTION("When input has a value, the action is invoked.")
    {
        SCOPED_EXP inner.expect_call(1337);
        CHECK(1337 == *pipeline(Nullable{1337}));
    }

    SECTION("When input has no value, the action is not invoked.")
    {
        CHECK(!pipeline(Nullable{next::detail::null_v<Nullable>}));
    }
}

TEMPLATE_LIST_TEST_CASE(
    "and_tap algorithm invokes its action without any arguments, if the input has no value-type.",
    "[algorithm]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;

    using Input = testing::ExpectedFake<void>;

    mimicpp::Mock<void() const> const action{};
    using Algorithm = detail::and_tap_t<decltype(std::cref(action))>;
    STATIC_REQUIRE(gimo::applicable_to<typename with_qualification::template type<Input>, Algorithm>);
    Algorithm const algorithm{std::cref(action)};

    Input source{};
    {
        SCOPED_EXP action.expect_call();
        decltype(auto) result = algorithm(with_qualification::cast(source));
        STATIC_REQUIRE(std::same_as<Input, decltype(result)>);
        CHECK(result);
    }

    Input empty{Input::from_error("An error.")};
    decltype(auto) result = algorithm(with_qualification::cast(empty));
    REQUIRE(!result);
    CHECK("An error." == result.error());
}

TEST_CASE(
    "and_tap algorithm rejects actions requiring an argument, if the input has no value-type.",
    "[algorithm]")
{
    STATIC_CHECK(!gimo::applicable_to<testing::ExpectedFake<void>, detail::and_tap_t<decltype([](int) {})>>);
}

namespace
{
    // A nullable, whose value is only readable from non-const lvalues.
    struct MutableOnly
    {
        int value{};
        bool engaged{};

        MutableOnly() = default;

        explicit(false) constexpr MutableOnly(std::nullopt_t const /*null*/) noexcept
        {
        }

        constexpr MutableOnly& operator=(std::nullopt_t const /*null*/) noexcept
        {
            engaged = false;
            return *this;
        }

        [[nodiscard, maybe_unused]]
        friend constexpr bool operator==(MutableOnly const& obj, std::nullopt_t const /*null*/) noexcept
        {
            return !obj.engaged;
        }
    };
}

template <>
struct gimo::traits<MutableOnly>
{
    using category = next::category::nullable<int>;
    static constexpr std::nullopt_t null{std::nullopt};

    [[nodiscard]]
    static constexpr int& value(MutableOnly& obj) noexcept
    {
        return obj.value;
    }

    static void value(MutableOnly const&) = delete;
    static void value(MutableOnly&&) = delete;
    static void value(MutableOnly const&&) = delete;
};

TEST_CASE(
    "and_tap algorithm rejects nullables, whose value is not readable from a const lvalue.",
    "[algorithm]")
{
    STATIC_REQUIRE(gimo::nullable<MutableOnly&>);
    STATIC_CHECK_FALSE(gimo::applicable_to<MutableOnly&, detail::and_tap_t<decltype([](int) {})>>);
}
