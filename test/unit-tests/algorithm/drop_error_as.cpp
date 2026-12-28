//          Copyright Dominic (DNKpp) Koepke 2026.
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
#include <string_view>
#include <tuple>
#include <utility>

using namespace gimo;

namespace
{
    struct template_form
    {
        template <typename Value>
        [[nodiscard]]
        static constexpr auto create()
        {
            return gimo::drop_error_as<testing::NullableFake>();
        }
    };

    struct explicit_form
    {
        template <typename Value>
        [[nodiscard]]
        static constexpr auto create()
        {
            return gimo::drop_error_as<testing::NullableFake<Value>>();
        }
    };

    template <typename Form, typename Qualification>
    struct TestParam
    {
        using form = Form;
        using with_qualification = Qualification;
    };

    using form_and_qualification_list = std::tuple<
        TestParam<template_form, testing::as_lvalue_ref>,
        TestParam<template_form, testing::as_const_lvalue_ref>,
        TestParam<template_form, testing::as_rvalue_ref>,
        TestParam<template_form, testing::as_const_rvalue_ref>,
        TestParam<explicit_form, testing::as_lvalue_ref>,
        TestParam<explicit_form, testing::as_const_lvalue_ref>,
        TestParam<explicit_form, testing::as_rvalue_ref>,
        TestParam<explicit_form, testing::as_const_rvalue_ref>>;

    template <template <typename...> typename Target>
    using template_pipeline_t = decltype(gimo::drop_error_as<Target>());

    template <typename Target>
    using explicit_pipeline_t = decltype(gimo::drop_error_as<Target>());

    template <typename Value, typename Unused = int>
    using NullableAlias = testing::NullableFake<Value>;

    template <typename T>
    struct NonObservable
    {
    };
}

TEMPLATE_LIST_TEST_CASE(
    "drop_error_as algorithm accepts fallibles with any cv-ref qualification.",
    "[algorithm]",
    form_and_qualification_list)
{
    using form = TestType::form;
    using with_qualification = TestType::with_qualification;
    using Input = testing::ExpectedFake<std::string, int>;
    using Output = testing::NullableFake<std::string>;

    auto const pipeline = form::template create<std::string>();
    STATIC_REQUIRE(gimo::processable_by<typename with_qualification::template type<Input>, decltype(pipeline)>);

    SECTION("When input has a value, it's passed on.")
    {
        Input input{"Hello, World!"};

        decltype(auto) result = pipeline(with_qualification::cast(input));
        STATIC_REQUIRE(std::same_as<Output, decltype(result)>);
        REQUIRE(result);
        CHECK("Hello, World!" == *result);
    }

    SECTION("When input holds an error, the result is null.")
    {
        auto input = Input::from_error(42);

        decltype(auto) result = pipeline(with_qualification::cast(input));
        STATIC_REQUIRE(std::same_as<Output, decltype(result)>);
        CHECK(!result);
    }
}

TEMPLATE_LIST_TEST_CASE(
    "gimo::drop_error_as creates an appropriate pipeline.",
    "[algorithm]",
    form_and_qualification_list)
{
    using form = TestType::form;
    using with_qualification = TestType::with_qualification;
    using Input = testing::ExpectedFake<int>;

    auto pipeline = form::template create<int>();
    STATIC_CHECK(gimo::pipeline<decltype(pipeline)>);
    STATIC_CHECK(gimo::processable_by<Input, typename with_qualification::template type<decltype(pipeline)>>);

    CHECK(testing::NullableFake{42} == with_qualification::cast(pipeline)(Input{42}));
}

TEST_CASE(
    "drop_error_as algorithm can be combined with other algorithms.",
    "[algorithm]")
{
    using Input = testing::ExpectedFake<int>;

    auto const pipeline = gimo::and_map([](int const v) { return 2 * v; })
                        | gimo::drop_error_as<testing::NullableFake>()
                        | gimo::and_map([](int const v) { return v + 1; })
                        | gimo::value_or(1337);

    CHECK(43 == gimo::apply(Input{21}, pipeline));
    CHECK(1337 == gimo::apply(Input::from_error("An error."), pipeline));
}

TEST_CASE(
    "drop_error_as algorithm moves the value of a mutable rvalue input only once and copies other ones.",
    "[algorithm]")
{
    using testing::Tracked;
    using Input = testing::ExpectedFake<Tracked>;

    auto const pipeline = gimo::drop_error_as<testing::NullableFake>();
    Input input{42};

    SECTION("When input is a mutable rvalue.")
    {
        SCOPED_EXP(*input).expect_relocate()
            and expect::once();

        decltype(auto) result = pipeline(std::move(input));
        REQUIRE(result);
        CHECK(42 == (*result).value);
    }

    SECTION("When input is a lvalue.")
    {
        decltype(auto) result = pipeline(input);
        REQUIRE(result);
        CHECK(42 == (*result).value);
        CHECK(42 == (*input).value);
    }
}

TEST_CASE(
    "drop_error_as algorithm requires the value to be propagatable to the target.",
    "[algorithm]")
{
    using testing::ExpectedFake;
    using testing::NullableFake;
    using testing::PlainNullableFake;

    SECTION("When the value is move-only.")
    {
        using Input = ExpectedFake<std::unique_ptr<int>>;

        STATIC_CHECK(gimo::processable_by<Input, template_pipeline_t<NullableFake>>);
        STATIC_CHECK(!gimo::processable_by<Input&, template_pipeline_t<NullableFake>>);
        STATIC_CHECK(!gimo::processable_by<Input const&, template_pipeline_t<NullableFake>>);
        STATIC_CHECK(!gimo::processable_by<Input const&&, template_pipeline_t<NullableFake>>);
    }

    SECTION("When the target can not be created from a value.")
    {
        STATIC_CHECK(!gimo::processable_by<ExpectedFake<int>, template_pipeline_t<PlainNullableFake>>);
        STATIC_CHECK(!gimo::processable_by<ExpectedFake<int>, explicit_pipeline_t<PlainNullableFake<int>>>);
    }
}

TEST_CASE(
    "drop_error_as algorithm supports alias templates.",
    "[algorithm]")
{
    decltype(auto) result = gimo::drop_error_as<NullableAlias>()(testing::ExpectedFake<int>{42});
    STATIC_REQUIRE(std::same_as<testing::NullableFake<int>, decltype(result)>);
    REQUIRE(result);
    CHECK(42 == *result);
}

TEST_CASE(
    "drop_error_as algorithm requires the exact value-type of the input.",
    "[algorithm]")
{
    using testing::ExpectedFake;
    using testing::NullableFake;

    STATIC_CHECK(gimo::processable_by<ExpectedFake<int>, explicit_pipeline_t<NullableFake<int>>>);
    STATIC_CHECK(!gimo::processable_by<ExpectedFake<int>, explicit_pipeline_t<NullableFake<long>>>);
    STATIC_CHECK(!gimo::processable_by<ExpectedFake<std::string>, explicit_pipeline_t<NullableFake<std::string_view>>>);
}

TEST_CASE(
    "drop_error_as algorithm requires a fallible input, which has a value-type.",
    "[algorithm]")
{
    using testing::ExpectedFake;
    using testing::NullableFake;
    using testing::SelfErrorFake;

    STATIC_CHECK(!gimo::processable_by<NullableFake<int>, template_pipeline_t<NullableFake>>);
    STATIC_CHECK(!gimo::processable_by<NullableFake<int>, explicit_pipeline_t<NullableFake<int>>>);
    STATIC_CHECK(!gimo::processable_by<ExpectedFake<void>, template_pipeline_t<NullableFake>>);
    STATIC_CHECK(!gimo::processable_by<ExpectedFake<void>, explicit_pipeline_t<NullableFake<int>>>);
    STATIC_CHECK(!gimo::processable_by<SelfErrorFake, template_pipeline_t<NullableFake>>);
}

TEST_CASE(
    "drop_error_as algorithm requires a nullable target.",
    "[algorithm]")
{
    using testing::ExpectedFake;

    STATIC_CHECK(!gimo::processable_by<ExpectedFake<int>, template_pipeline_t<ExpectedFake>>);
    STATIC_CHECK(!gimo::processable_by<ExpectedFake<int>, explicit_pipeline_t<ExpectedFake<int>>>);
    STATIC_CHECK(!gimo::processable_by<ExpectedFake<int>, template_pipeline_t<NonObservable>>);
    STATIC_CHECK(!gimo::processable_by<ExpectedFake<int>, explicit_pipeline_t<int>>);
    STATIC_CHECK(!gimo::processable_by<ExpectedFake<int>, template_pipeline_t<std::pair>>);
}
