//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "test_commons.hpp"
#include "test_fakes.hpp"

#include <gimo.hpp>
#include <gimo_ext/raw-pointer.hpp>
#include <gimo_ext/std-optional.hpp>
#include <gimo_ext/std-shared-ptr.hpp>
#include <gimo_ext/std-unique-ptr.hpp>

#include <algorithm>
#include <array>
#include <concepts>
#include <cstddef>
#include <functional>
#include <ranges>
#include <string>
#include <type_traits>
#include <utility>

TEST_CASE("Testing gimo integration.")
{
    mimicpp::Mock<void(int) const> const inspect{};
    mimicpp::Mock<void() const> const miss{};
    mimicpp::Mock<void() const> const unreachable{};

    mimicpp::ScopedSequence sequence{};
    sequence += inspect.expect_call(42);
    sequence += miss.expect_call();
    sequence += inspect.expect_call(7);

    int const result = gimo::apply(
        std::make_unique<int>(1337),
        gimo::and_then([](int const /*x*/) { return std::optional{42.f}; })
            | gimo::or_tap(std::cref(unreachable))
            | gimo::and_map([](float const x) { return static_cast<int>(x); })
            | gimo::and_tap(std::cref(inspect))
            | gimo::and_then([](int const /*x*/) { return std::shared_ptr<int>{}; })
            | gimo::and_tap(std::cref(inspect))
            | gimo::or_tap(std::cref(miss))
            | gimo::or_else([] { return std::optional{7}; })
            | gimo::and_tap(std::cref(inspect))
            | gimo::and_map([](int const x) { return 6 * x; })
            | gimo::value_or(-42));
    CHECK(42 == result);
}

TEST_CASE("Testing gimo integration with expected-like types.")
{
    using Expected = gimo::testing::ExpectedFake<int>;

    auto const pipeline = gimo::or_tap_error([](std::string const&) {})
                        | gimo::or_map_error([](std::string const& error) { return error + "!"; })
                        | gimo::or_else_error([](std::string const& error) {
                              return error == "Recoverable!"
                                       ? Expected{7}
                                       : Expected::from_error(error);
                          })
                        | gimo::or_else([] { return Expected::from_error("Still no value."); })
                        | gimo::and_map([](int const value) { return 2 * value; })
                        | gimo::value_or(-1);

    CHECK(84 == gimo::apply(Expected{42}, pipeline));
    CHECK(14 == gimo::apply(Expected::from_error("Recoverable"), pipeline));
    CHECK(-1 == gimo::apply(Expected::from_error("Unrecoverable"), pipeline));
}

TEST_CASE("Pipelines never alter an lvalue input, if a step may replace it.")
{
    using Nullable = gimo::testing::NullableFake<std::string>;

    mimicpp::Mock<
        std::size_t(std::string&) const,
        std::size_t(std::string const&) const,
        std::size_t(std::string&&) const,
        std::size_t(std::string const&&) const> const
        action{};
    auto const pipeline = gimo::or_else([] { return Nullable{"fallback"}; })
                        | gimo::and_map(std::cref(action))
                        | gimo::value_or(std::size_t{0});

    SECTION("When input has a value.")
    {
        Nullable input{"value"};
        SCOPED_EXP action.expect_call(matches::type<std::string&&>)
            and expect::arg<0>(matches::str::eq("value"))
            and expect::arg<0>(!matches::instance(*input))
            and finally::returns_apply_result_of<0u>(std::ranges::size);

        CHECK(5u == gimo::apply(input, pipeline));
        CHECK("value" == *input);
    }

    SECTION("When input is empty.")
    {
        Nullable input{gimo::detail::null_v<Nullable>};
        SCOPED_EXP action.expect_call(matches::type<std::string&&>)
            and expect::arg<0>(matches::str::eq("fallback"))
            and finally::returns_apply_result_of<0u>(std::ranges::size);

        CHECK(8u == gimo::apply(input, pipeline));
        CHECK(!input);
    }
}

namespace
{
    template <typename Arg, typename Result>
    struct Returning
    {
        Result operator()(Arg) const;
    };
}

TEST_CASE("processable_by considers what each step actually receives.")
{
    using Nullable = gimo::testing::NullableFake<std::string>;
    using Expected = gimo::testing::ExpectedFake<int>;

    constexpr auto consume = gimo::and_map(Returning<std::string&&, int>{});
    constexpr auto modify = gimo::and_map(Returning<std::string&, int>{});
    constexpr auto read = gimo::and_map(Returning<std::string const&, int>{});

    SECTION("When a step may replace its input.")
    {
        auto const recover = gimo::or_else([] { return Nullable{"fallback"}; });

        STATIC_CHECK(gimo::processable_by<Nullable&, decltype(recover | read)>);
        STATIC_CHECK(gimo::processable_by<Nullable&, decltype(recover | consume)>);
        STATIC_CHECK(!gimo::processable_by<Nullable&, decltype(recover | modify)>);

        STATIC_CHECK(gimo::processable_by<Nullable&&, decltype(recover | read)>);
        STATIC_CHECK(gimo::processable_by<Nullable&&, decltype(recover | consume)>);
        STATIC_CHECK(!gimo::processable_by<Nullable&&, decltype(recover | modify)>);
    }

    SECTION("When a step passes on its input.")
    {
        auto const tap = gimo::and_tap([](std::string const&) {});

        STATIC_CHECK(gimo::processable_by<Nullable&, decltype(tap | read)>);
        STATIC_CHECK(gimo::processable_by<Nullable&, decltype(tap | modify)>);
        STATIC_CHECK(!gimo::processable_by<Nullable&, decltype(tap | consume)>);
        STATIC_CHECK(!gimo::processable_by<Nullable const&, decltype(tap | modify)>);
        STATIC_CHECK(gimo::processable_by<Nullable&&, decltype(tap | consume)>);
    }

    SECTION("When a step always creates a new object.")
    {
        auto const map = gimo::and_map([](std::string const& value) { return value + "!"; });

        STATIC_CHECK(gimo::processable_by<Nullable&, decltype(map | consume)>);
        STATIC_CHECK(!gimo::processable_by<Nullable&, decltype(map | modify)>);
    }

    SECTION("When the error is handled multiple times.")
    {
        auto const map = gimo::or_map_error([](std::string const& error) { return error + "!"; });

        STATIC_CHECK(gimo::processable_by<Expected&, decltype(map | gimo::or_map_error(Returning<std::string const&, int>{}))>);
        STATIC_CHECK(gimo::processable_by<Expected&, decltype(map | gimo::or_map_error(Returning<std::string&&, int>{}))>);
        STATIC_CHECK(gimo::processable_by<Expected&&, decltype(map | gimo::or_map_error(Returning<std::string&&, int>{}))>);
    }

    SECTION("When a terminal algorithm is not the last step.")
    {
        auto const terminal = gimo::value_or(std::string{"alternative"});

        STATIC_CHECK(gimo::processable_by<Nullable, decltype(terminal)>);
        STATIC_CHECK(!gimo::processable_by<Nullable, decltype(terminal | read)>);
    }
}

TEST_CASE("Pipelines, which are reported as processable, can actually be applied.")
{
    using Nullable = gimo::testing::NullableFake<std::string>;

    Nullable input{"value"};

    SECTION("When the input is modified after being passed on.")
    {
        auto const pipeline = gimo::and_tap([](std::string const&) {})
                            | gimo::and_map([](std::string& value) { return (value += "!").size(); })
                            | gimo::value_or(std::size_t{0});
        STATIC_REQUIRE(gimo::processable_by<Nullable&, decltype(pipeline)>);

        CHECK(6u == gimo::apply(input, pipeline));
        CHECK("value!" == *input);
    }

    SECTION("When a new object is consumed.")
    {
        auto const pipeline = gimo::and_map([](std::string const& value) { return value + "!"; })
                            | gimo::and_map([](std::string&& value) { return std::move(value) + "?"; })
                            | gimo::value_or(std::string{});
        STATIC_REQUIRE(gimo::processable_by<Nullable&, decltype(pipeline)>);

        CHECK("value!?" == gimo::apply(input, pipeline));
        CHECK("value" == *input);
    }
}

TEMPLATE_LIST_TEST_CASE(
    "Pipelines are invocable with exactly those nullables, which they can process.",
    "[pipeline]",
    gimo::testing::with_qualification_list)
{
    using with_qualification = TestType;

    auto pipeline = gimo::and_map([](int const value) { return value + 1; });
    using Pipeline = with_qualification::template type<decltype(pipeline)>;

    STATIC_REQUIRE(std::invocable<Pipeline, gimo::testing::NullableFake<int>>);
    STATIC_CHECK(std::same_as<gimo::testing::NullableFake<int>, std::invoke_result_t<Pipeline, gimo::testing::NullableFake<int>>>);
    STATIC_CHECK(std::invocable<Pipeline, gimo::testing::ExpectedFake<int> const&>);
    STATIC_CHECK_FALSE(std::invocable<Pipeline, gimo::testing::NullableFake<std::string>>);
    STATIC_CHECK_FALSE(std::invocable<Pipeline, int>);

    CHECK(43 == *std::invoke(with_qualification::cast(pipeline), gimo::testing::NullableFake{42}));
}

TEST_CASE(
    "Pipelines can be used as an action of another pipeline.",
    "[pipeline]")
{
    using Inner = gimo::testing::NullableFake<int>;
    using Outer = gimo::testing::NullableFake<Inner>;

    auto const pipeline = gimo::and_then(gimo::and_map([](int const value) { return value + 1; }));

    CHECK(43 == *gimo::apply(Outer{Inner{42}}, pipeline));
    CHECK(!gimo::apply(Outer{Inner{gimo::detail::null_v<Inner>}}, pipeline));
    CHECK(!gimo::apply(Outer{gimo::detail::null_v<Outer>}, pipeline));
}

TEST_CASE(
    "gimo::apply is a function object.",
    "[pipeline]")
{
    auto const pipeline = gimo::and_map([](int const value) { return value + 1; });

    CHECK(43 == *std::invoke(gimo::apply, gimo::testing::NullableFake{42}, pipeline));
}

TEMPLATE_LIST_TEST_CASE(
    "gimo::apply can bind a pipeline.",
    "[pipeline]",
    gimo::testing::with_qualification_list)
{
    using with_qualification = TestType;
    using Nullable = gimo::testing::NullableFake<int>;

    mimicpp::Mock<
        int(int) &,
        int(int) const&,
        int(int) &&,
        int(int) const&&>
        action{};
    SCOPED_EXP with_qualification::cast(action).expect_call(42)
        and finally::returns(1337);

    auto bound = gimo::apply(gimo::and_map(std::move(action)));

    decltype(auto) result = with_qualification::cast(bound)(Nullable{42});
    STATIC_REQUIRE(std::same_as<Nullable, decltype(result)>);
    CHECK(1337 == *result);
    CHECK(!with_qualification::cast(bound)(Nullable{gimo::detail::null_v<Nullable>}));
}

TEST_CASE(
    "A bound pipeline can be used with algorithms.",
    "[pipeline]")
{
    std::array<std::optional<int>, 3u> const inputs{1, std::nullopt, 3};
    std::array<int, 3u> results{};

    std::ranges::transform(
        inputs,
        results.begin(),
        gimo::apply(gimo::and_map([](int const value) { return 2 * value; }) | gimo::value_or(-1)));

    CHECK(std::array{2, -1, 6} == results);
}

TEMPLATE_LIST_TEST_CASE(
    "operator>>= applies the input on the pipeline.",
    "[pipeline]",
    gimo::testing::with_qualification_list)
{
    using with_qualification = TestType;
    using Nullable = gimo::testing::NullableFake<int>;

    SECTION("For any qualification of the input.")
    {
        using InputRef = with_qualification::template type<int>;

        mimicpp::Mock<int(InputRef) const> const action{};
        SCOPED_EXP action.expect_call(42)
            and finally::returns(1337);

        Nullable input{42};
        decltype(auto) result = with_qualification::cast(input) >>= gimo::and_map(std::cref(action));
        STATIC_REQUIRE(std::same_as<Nullable, decltype(result)>);
        CHECK(1337 == *result);
        CHECK(42 == *input);
    }

    SECTION("For any qualification of the pipeline.")
    {
        mimicpp::Mock<
            int(int) &,
            int(int) const&,
            int(int) &&,
            int(int) const&&>
            action{};
        SCOPED_EXP with_qualification::cast(action).expect_call(42)
            and finally::returns(1337);

        auto pipeline = gimo::and_map(std::move(action));
        decltype(auto) result = Nullable{42} >>= with_qualification::cast(pipeline);
        STATIC_REQUIRE(std::same_as<Nullable, decltype(result)>);
        CHECK(1337 == *result);
    }
}

TEST_CASE(
    "operator>>= composes the whole pipeline first.",
    "[pipeline]")
{
    int const value{42};
    int const* input{&value};

    int const result = input >>= gimo::and_then([](int const v) { return std::optional{v + 1}; })
                               | gimo::and_map([](int const v) { return 2 * v; })
                               | gimo::value_or(-1);
    CHECK(86 == result);

    input = nullptr;
    CHECK(-1 == (input >>= gimo::and_then([](int const v) { return std::optional{v}; }) | gimo::value_or(-1)));
}

TEST_CASE(
    "The last step of a pipeline must yield a forwardable result.",
    "[pipeline]")
{
    using Nullable = gimo::testing::NullableFake<std::unique_ptr<int>>;

    auto const tap = gimo::and_tap([](std::unique_ptr<int> const&) {});
    auto const then = gimo::and_then([](std::unique_ptr<int> const& ptr) { return gimo::testing::NullableFake{*ptr}; });

    SECTION("A step, which just passes on an lvalue, can not be the last one.")
    {
        STATIC_CHECK(gimo::processable_by<Nullable, decltype(tap)>);
        STATIC_CHECK(!gimo::processable_by<Nullable&, decltype(tap)>);
        STATIC_CHECK(!gimo::processable_by<Nullable const&, decltype(tap)>);
        STATIC_CHECK(!std::invocable<decltype(tap), Nullable&>);
    }

    SECTION("But it can be followed by another step.")
    {
        STATIC_REQUIRE(gimo::processable_by<Nullable&, decltype(tap | then)>);

        Nullable input{std::make_unique<int>(42)};
        auto const result = gimo::apply(input, tap | then);
        CHECK(42 == *result);
        REQUIRE(input);
        CHECK(42 == **input);
    }

    SECTION("Terminal steps, which yield void, are accepted.")
    {
        STATIC_CHECK(gimo::processable_by<Nullable&, decltype(gimo::and_forward([](std::unique_ptr<int> const&) {}))>);
    }
}

TEMPLATE_LIST_TEST_CASE(
    "Pipelines support observables, which are their own error.",
    "[pipeline]",
    gimo::testing::with_qualification_list)
{
    using with_qualification = TestType;
    using StatusLike = gimo::testing::SelfErrorFake;
    using ExpectedLike = gimo::testing::ExpectedFake<int, StatusLike>;

    auto const forward = []<typename Error>(Error&& error) -> Error&& { return std::forward<Error>(error); };

    mimicpp::Mock<void(StatusLike const&) const> const onError{};
    mimicpp::Mock<ExpectedLike() const> const onSuccess{};
    auto const pipeline = gimo::or_else_error(forward)
                        | gimo::or_tap_error(std::cref(onError))
                        | gimo::or_else_error(forward)
                        | gimo::and_then(std::cref(onSuccess));

    SECTION("When the input is an error, it is propagated.")
    {
        StatusLike const error{"An error."};
        StatusLike source{error};

        SCOPED_EXP onError.expect_call(error);
        decltype(auto) result = gimo::apply(with_qualification::cast(source), pipeline);
        STATIC_REQUIRE(std::same_as<ExpectedLike, decltype(result)>);
        REQUIRE(!result.has_value());
        CHECK(error == result.error());

        if constexpr (!std::same_as<gimo::testing::as_rvalue_ref, with_qualification>)
        {
            CHECK(error == source);
        }
    }

    SECTION("When the input denotes success, no error is handled.")
    {
        StatusLike source{};

        SCOPED_EXP onSuccess.expect_call()
            and finally::returns(ExpectedLike{42});
        decltype(auto) result = gimo::apply(with_qualification::cast(source), pipeline);
        REQUIRE(result.has_value());
        CHECK(42 == *result);
    }
}

TEMPLATE_LIST_TEST_CASE(
    "Pipelines support observables, which are their own value.",
    "[pipeline]",
    gimo::testing::with_qualification_list)
{
    using with_qualification = TestType;
    using NullableLike = gimo::testing::SelfValueFake;

    NullableLike const alternative{"alternative"};

    mimicpp::Mock<void(NullableLike const&) const> const onValue{};
    auto const pipeline = gimo::and_then([]<typename Value>(Value&& value) -> Value&& { return std::forward<Value>(value); })
                        | gimo::and_tap(std::cref(onValue))
                        | gimo::value_or(alternative);

    SECTION("When the input has a value, it is yielded.")
    {
        NullableLike const value{"value"};
        NullableLike source{value};

        SCOPED_EXP onValue.expect_call(value);
        decltype(auto) result = gimo::apply(with_qualification::cast(source), pipeline);
        STATIC_REQUIRE(std::same_as<NullableLike, decltype(result)>);
        CHECK(value == result);

        if constexpr (!std::same_as<gimo::testing::as_rvalue_ref, with_qualification>)
        {
            CHECK(value == source);
        }
    }

    SECTION("When the input is null, the alternative is yielded.")
    {
        NullableLike source{gimo::detail::null_v<NullableLike>};

        decltype(auto) result = gimo::apply(with_qualification::cast(source), pipeline);
        CHECK(alternative == result);
    }
}
