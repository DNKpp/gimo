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
        [[nodiscard]]
        static constexpr auto create()
        {
            return gimo::drop_value_as<testing::ExpectedFake>();
        }
    };

    struct explicit_form
    {
        [[nodiscard]]
        static constexpr auto create()
        {
            return gimo::drop_value_as<testing::ExpectedFake<void>>();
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
    using template_pipeline_t = decltype(gimo::drop_value_as<Target>());

    template <typename Target>
    using explicit_pipeline_t = decltype(gimo::drop_value_as<Target>());

    template <typename Value, typename Error, typename Unused = int>
    using ExpectedAlias = testing::ExpectedFake<Value, Error>;

    // Lacks both, from_value and from_error.
    class PlainStatus
        : public testing::ExpectedFake<void, int>
    {
    };

    // Lacks from_error.
    class WithoutFromError
        : public testing::ExpectedFake<void, int>
    {
    };
}

template <>
struct gimo::traits<PlainStatus>
{
    using category = gimo::category::fallible<void, int>;
};

template <>
struct gimo::traits<WithoutFromError>
{
    using category = gimo::category::fallible<void, int>;

    static WithoutFromError from_value();
};

TEMPLATE_LIST_TEST_CASE(
    "drop_value_as algorithm accepts fallibles with any cv-ref qualification.",
    "[algorithm]",
    form_and_qualification_list)
{
    using form = TestType::form;
    using with_qualification = TestType::with_qualification;
    using Input = testing::ExpectedFake<int>;
    using Output = testing::ExpectedFake<void>;

    auto const pipeline = form::create();
    STATIC_REQUIRE(gimo::processable_by<typename with_qualification::template type<Input>, decltype(pipeline)>);

    SECTION("When input has a value, the result denotes success.")
    {
        Input input{42};

        decltype(auto) result = pipeline(with_qualification::cast(input));
        STATIC_REQUIRE(std::same_as<Output, decltype(result)>);
        CHECK(result);
    }

    SECTION("When input holds an error, it's passed on.")
    {
        auto input = Input::from_error("An error.");

        decltype(auto) result = pipeline(with_qualification::cast(input));
        STATIC_REQUIRE(std::same_as<Output, decltype(result)>);
        REQUIRE(!result);
        CHECK("An error." == result.error());
    }
}

TEMPLATE_LIST_TEST_CASE(
    "gimo::drop_value_as creates an appropriate pipeline.",
    "[algorithm]",
    form_and_qualification_list)
{
    using form = TestType::form;
    using with_qualification = TestType::with_qualification;
    using Input = testing::ExpectedFake<int>;

    auto pipeline = form::create();
    STATIC_CHECK(gimo::pipeline<decltype(pipeline)>);
    STATIC_CHECK(gimo::processable_by<Input, typename with_qualification::template type<decltype(pipeline)>>);

    CHECK(testing::ExpectedFake<void>{} == with_qualification::cast(pipeline)(Input{42}));
}

TEMPLATE_LIST_TEST_CASE(
    "drop_value_as algorithm supports targets, which are their own error.",
    "[algorithm]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;
    using Target = testing::SelfErrorFake;
    using Input = testing::ExpectedFake<int, Target>;

    auto const pipeline = gimo::drop_value_as<Target>();

    Input succeeded{42};
    decltype(auto) success = pipeline(with_qualification::cast(succeeded));
    STATIC_REQUIRE(std::same_as<Target, decltype(success)>);
    CHECK(success.has_value());

    auto failed = Input::from_error(Target{"An error."});
    CHECK(Target{"An error."} == pipeline(with_qualification::cast(failed)));
}

TEST_CASE(
    "drop_value_as algorithm can be combined with other algorithms.",
    "[algorithm]")
{
    using Input = testing::ExpectedFake<int>;

    auto const pipeline = gimo::drop_value_as<testing::ExpectedFake>()
                        | gimo::and_map([] { return 42; })
                        | gimo::value_or(1337);

    CHECK(42 == gimo::apply(Input{21}, pipeline));
    CHECK(1337 == gimo::apply(Input::from_error("An error."), pipeline));
}

TEST_CASE(
    "drop_value_as algorithm requires the error, but not the value, to be propagatable.",
    "[algorithm]")
{
    using testing::ExpectedFake;
    using MoveOnly = std::unique_ptr<int>;
    using Pipeline = template_pipeline_t<ExpectedFake>;

    STATIC_CHECK(gimo::processable_by<ExpectedFake<MoveOnly>, Pipeline>);
    STATIC_CHECK(gimo::processable_by<ExpectedFake<MoveOnly>&, Pipeline>);
    STATIC_CHECK(gimo::processable_by<ExpectedFake<MoveOnly> const&, Pipeline>);

    STATIC_CHECK(gimo::processable_by<ExpectedFake<int, MoveOnly>, Pipeline>);
    STATIC_CHECK(!gimo::processable_by<ExpectedFake<int, MoveOnly>&, Pipeline>);
    STATIC_CHECK(!gimo::processable_by<ExpectedFake<int, MoveOnly> const&, Pipeline>);
}

TEST_CASE(
    "drop_value_as algorithm supports alias templates.",
    "[algorithm]")
{
    decltype(auto) result = gimo::drop_value_as<ExpectedAlias>()(testing::ExpectedFake<int>{42});
    STATIC_REQUIRE(std::same_as<testing::ExpectedFake<void>, decltype(result)>);
    CHECK(result);
}

TEST_CASE(
    "drop_value_as algorithm requires the exact error-type of the input.",
    "[algorithm]")
{
    using testing::ExpectedFake;

    STATIC_CHECK(gimo::processable_by<ExpectedFake<int, int>, explicit_pipeline_t<ExpectedFake<void, int>>>);
    STATIC_CHECK(!gimo::processable_by<ExpectedFake<int, int>, explicit_pipeline_t<ExpectedFake<void, long>>>);
    STATIC_CHECK(!gimo::processable_by<ExpectedFake<int, std::string>, explicit_pipeline_t<ExpectedFake<void, std::string_view>>>);
}

TEST_CASE(
    "drop_value_as algorithm requires a fallible input, which has a value-type.",
    "[algorithm]")
{
    using testing::ExpectedFake;
    using testing::NullableFake;
    using testing::SelfErrorFake;

    STATIC_CHECK(!gimo::processable_by<NullableFake<int>, template_pipeline_t<ExpectedFake>>);
    STATIC_CHECK(!gimo::processable_by<NullableFake<int>, explicit_pipeline_t<ExpectedFake<void>>>);
    STATIC_CHECK(!gimo::processable_by<ExpectedFake<void>, template_pipeline_t<ExpectedFake>>);
    STATIC_CHECK(!gimo::processable_by<ExpectedFake<void>, explicit_pipeline_t<ExpectedFake<void>>>);
    STATIC_CHECK(!gimo::processable_by<SelfErrorFake, explicit_pipeline_t<SelfErrorFake>>);
}

TEST_CASE(
    "drop_value_as algorithm requires a fallible target without a value-type, which can be created from success and error.",
    "[algorithm]")
{
    using testing::ExpectedFake;
    using testing::NullableFake;
    using Input = ExpectedFake<int, int>;

    STATIC_CHECK(!gimo::processable_by<Input, template_pipeline_t<NullableFake>>);
    STATIC_CHECK(!gimo::processable_by<Input, template_pipeline_t<std::pair>>);
    STATIC_CHECK(!gimo::processable_by<Input, explicit_pipeline_t<NullableFake<int>>>);
    STATIC_CHECK(!gimo::processable_by<Input, explicit_pipeline_t<Input>>);
    STATIC_CHECK(!gimo::processable_by<Input, explicit_pipeline_t<int>>);
    STATIC_CHECK(!gimo::processable_by<Input, explicit_pipeline_t<PlainStatus>>);
    STATIC_CHECK(!gimo::processable_by<Input, explicit_pipeline_t<WithoutFromError>>);
}
