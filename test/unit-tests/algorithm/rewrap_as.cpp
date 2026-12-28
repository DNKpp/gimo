//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "../test_commons.hpp"
#include "../test_fakes.hpp"

#include <gimo.hpp>

#include <concepts>
#include <memory>
#include <string>
#include <tuple>
#include <utility>

using namespace gimo;

namespace
{
    // Another fallible template.
    template <typename Value, typename Error = std::string>
    class OtherExpected
        : public testing::ExpectedFake<Value, Error>
    {
        using Super = testing::ExpectedFake<Value, Error>;

    public:
        using Super::Super;

        [[nodiscard]]
        explicit OtherExpected(Super super)
            : Super{std::move(super)}
        {
        }
    };

    struct template_form
    {
        template <typename Value>
        [[nodiscard]]
        static constexpr auto to_nullable()
        {
            return gimo::rewrap_as<testing::NullableFake>();
        }

        template <typename Value, typename Error>
        [[nodiscard]]
        static constexpr auto to_expected()
        {
            return gimo::rewrap_as<OtherExpected>();
        }
    };

    struct explicit_form
    {
        template <typename Value>
        [[nodiscard]]
        static constexpr auto to_nullable()
        {
            return gimo::rewrap_as<testing::NullableFake<Value>>();
        }

        template <typename Value, typename Error>
        [[nodiscard]]
        static constexpr auto to_expected()
        {
            return gimo::rewrap_as<OtherExpected<Value, Error>>();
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
    using template_pipeline_t = decltype(gimo::rewrap_as<Target>());

    template <typename Target>
    using explicit_pipeline_t = decltype(gimo::rewrap_as<Target>());

    template <typename Value>
    using FixedErrorAlias = testing::ExpectedFake<Value, int>;

    template <typename... Ts>
    struct NonObservable
    {
    };

    struct ExplicitlyConvertible
    {
        int value{};

        [[nodiscard]]
        explicit ExplicitlyConvertible(int const v)
            : value{v}
        {
        }
    };
}

template <typename Value, typename Error>
struct gimo::traits<OtherExpected<Value, Error>>
{
    using category = gimo::category::fallible<Value, Error>;

    [[nodiscard]]
    static OtherExpected<Value, Error> from_value(Value value)
    {
        return OtherExpected<Value, Error>{testing::ExpectedFake<Value, Error>{std::move(value)}};
    }

    [[nodiscard]]
    static OtherExpected<Value, Error> from_error(Error error)
    {
        return OtherExpected<Value, Error>{testing::ExpectedFake<Value, Error>::from_error(std::move(error))};
    }
};

TEMPLATE_LIST_TEST_CASE(
    "rewrap_as algorithm supports nullables with any cv-ref qualification.",
    "[algorithm]",
    form_and_qualification_list)
{
    using form = TestType::form;
    using with_qualification = TestType::with_qualification;
    using Input = testing::PlainNullableFake<std::string>;
    using Output = testing::NullableFake<std::string>;

    auto const pipeline = form::template to_nullable<std::string>();
    STATIC_REQUIRE(gimo::processable_by<typename with_qualification::template type<Input>, decltype(pipeline)>);

    SECTION("When input has a value.")
    {
        Input input{"Hello, World!"};

        decltype(auto) result = pipeline(with_qualification::cast(input));
        STATIC_REQUIRE(std::same_as<Output, decltype(result)>);
        REQUIRE(result);
        CHECK("Hello, World!" == *result);
    }

    SECTION("When input is empty.")
    {
        Input input{detail::null_v<Input>};

        decltype(auto) result = pipeline(with_qualification::cast(input));
        STATIC_REQUIRE(std::same_as<Output, decltype(result)>);
        CHECK(!result);
    }
}

TEMPLATE_LIST_TEST_CASE(
    "rewrap_as algorithm supports fallibles with any cv-ref qualification.",
    "[algorithm]",
    form_and_qualification_list)
{
    using form = TestType::form;
    using with_qualification = TestType::with_qualification;
    using Input = testing::ExpectedFake<int>;
    using Output = OtherExpected<int>;

    auto const pipeline = form::template to_expected<int, std::string>();
    STATIC_REQUIRE(gimo::processable_by<typename with_qualification::template type<Input>, decltype(pipeline)>);

    SECTION("When input has a value.")
    {
        Input input{42};

        decltype(auto) result = pipeline(with_qualification::cast(input));
        STATIC_REQUIRE(std::same_as<Output, decltype(result)>);
        REQUIRE(result);
        CHECK(42 == *result);
    }

    SECTION("When input holds an error.")
    {
        auto input = Input::from_error("An error.");

        decltype(auto) result = pipeline(with_qualification::cast(input));
        STATIC_REQUIRE(std::same_as<Output, decltype(result)>);
        REQUIRE(!result);
        CHECK("An error." == result.error());
    }
}

TEMPLATE_LIST_TEST_CASE(
    "rewrap_as algorithm supports fallibles without a value-type.",
    "[algorithm]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;
    using Input = testing::SelfErrorFake;
    using Output = testing::ExpectedFake<void, Input>;

    auto const check = [](auto const& pipeline) {
        Input succeeded{};
        decltype(auto) success = pipeline(with_qualification::cast(succeeded));
        STATIC_REQUIRE(std::same_as<Output, decltype(success)>);
        CHECK(success);

        Input failed{"An error."};
        decltype(auto) failure = pipeline(with_qualification::cast(failed));
        STATIC_REQUIRE(std::same_as<Output, decltype(failure)>);
        REQUIRE(!failure);
        CHECK(Input{"An error."} == failure.error());
    };

    SECTION("With a template.")
    {
        check(gimo::rewrap_as<testing::ExpectedFake>());
    }

    SECTION("With an explicit type.")
    {
        check(gimo::rewrap_as<Output>());
    }
}

TEMPLATE_LIST_TEST_CASE(
    "gimo::rewrap_as creates an appropriate pipeline.",
    "[algorithm]",
    form_and_qualification_list)
{
    using form = TestType::form;
    using with_qualification = TestType::with_qualification;
    using Input = testing::PlainNullableFake<int>;

    auto pipeline = form::template to_nullable<int>();
    STATIC_CHECK(gimo::pipeline<decltype(pipeline)>);
    STATIC_CHECK(gimo::processable_by<Input, typename with_qualification::template type<decltype(pipeline)>>);

    CHECK(testing::NullableFake{42} == with_qualification::cast(pipeline)(Input{42}));
}

TEST_CASE(
    "rewrap_as algorithm can be combined with other algorithms.",
    "[algorithm]")
{
    using Input = testing::PlainNullableFake<int>;

    auto const pipeline = gimo::rewrap_as<testing::NullableFake>()
                        | gimo::and_map([](int const v) { return 2 * v; })
                        | gimo::value_or(1337);

    CHECK(42 == gimo::apply(Input{21}, pipeline));
    CHECK(1337 == gimo::apply(Input{detail::null_v<Input>}, pipeline));
}

TEMPLATE_LIST_TEST_CASE(
    "rewrap_as algorithm passes on the input, if the target is the same type.",
    "[algorithm]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;

    // Neither constructible from a value, nor rebindable.
    using Input = testing::PlainNullableFake<int>;

    auto const pipeline = gimo::rewrap_as<Input>();
    STATIC_REQUIRE(gimo::processable_by<typename with_qualification::template type<Input>, decltype(pipeline)>);

    Input input{42};
    decltype(auto) result = pipeline(with_qualification::cast(input));
    STATIC_REQUIRE(std::same_as<Input, decltype(result)>);
    REQUIRE(result);
    CHECK(42 == *result);
}

TEST_CASE(
    "rewrap_as algorithm with an explicit type may construct both, value and error.",
    "[algorithm]")
{
    using Input = testing::ExpectedFake<int, char const*>;
    using Target = testing::ExpectedFake<ExplicitlyConvertible, std::string>;

    auto const pipeline = gimo::rewrap_as<Target>();
    STATIC_REQUIRE(gimo::processable_by<Input, decltype(pipeline)>);
    STATIC_REQUIRE(gimo::processable_by<Input const&, decltype(pipeline)>);

    decltype(auto) success = pipeline(Input{42});
    STATIC_REQUIRE(std::same_as<Target, decltype(success)>);
    REQUIRE(success);
    CHECK(42 == (*success).value);

    decltype(auto) failure = pipeline(Input::from_error("An error."));
    STATIC_REQUIRE(std::same_as<Target, decltype(failure)>);
    REQUIRE(!failure);
    CHECK("An error." == failure.error());
}

TEST_CASE(
    "rewrap_as algorithm supports alias templates with a fixed error-type.",
    "[algorithm]")
{
    using Input = OtherExpected<int, int>;

    decltype(auto) result = gimo::rewrap_as<FixedErrorAlias>()(Input{42});
    STATIC_REQUIRE(std::same_as<testing::ExpectedFake<int, int>, decltype(result)>);
    REQUIRE(result);
    CHECK(42 == *result);
}

TEST_CASE(
    "rewrap_as algorithm requires value and error to be constructible from those of the input.",
    "[algorithm]")
{
    using testing::ExpectedFake;
    using testing::NullableFake;
    using testing::PlainNullableFake;
    using MoveOnly = std::unique_ptr<int>;

    enum class Enum
    {
    };

    STATIC_CHECK(!gimo::processable_by<NullableFake<int>, explicit_pipeline_t<NullableFake<std::string>>>);
    STATIC_CHECK(!gimo::processable_by<NullableFake<int>, explicit_pipeline_t<NullableFake<Enum>>>);
    STATIC_CHECK(!gimo::processable_by<NullableFake<int>, explicit_pipeline_t<PlainNullableFake<int>>>);
    STATIC_CHECK(!gimo::processable_by<ExpectedFake<int, int>, explicit_pipeline_t<ExpectedFake<std::string, int>>>);
    STATIC_CHECK(!gimo::processable_by<ExpectedFake<int, int>, explicit_pipeline_t<ExpectedFake<int, std::string>>>);
    STATIC_CHECK(!gimo::processable_by<ExpectedFake<int, int>, explicit_pipeline_t<ExpectedFake<int, Enum>>>);

    STATIC_CHECK(gimo::processable_by<PlainNullableFake<MoveOnly>, template_pipeline_t<NullableFake>>);
    STATIC_CHECK(!gimo::processable_by<PlainNullableFake<MoveOnly>&, template_pipeline_t<NullableFake>>);
    STATIC_CHECK(!gimo::processable_by<NullableFake<MoveOnly>&, template_pipeline_t<NullableFake>>);
    STATIC_CHECK(!gimo::processable_by<ExpectedFake<int, MoveOnly>&, template_pipeline_t<OtherExpected>>);
}

TEST_CASE(
    "rewrap_as algorithm requires a target of the same kind and never drops or invents anything.",
    "[algorithm]")
{
    using testing::ExpectedFake;
    using testing::NullableFake;
    using testing::SelfErrorFake;

    SECTION("When the target is not an observable.")
    {
        STATIC_CHECK(!gimo::processable_by<NullableFake<int>, template_pipeline_t<NonObservable>>);
        STATIC_CHECK(!gimo::processable_by<NullableFake<int>, template_pipeline_t<std::pair>>);
        STATIC_CHECK(!gimo::processable_by<NullableFake<int>, explicit_pipeline_t<int>>);
        STATIC_CHECK(!gimo::processable_by<ExpectedFake<int>, explicit_pipeline_t<int>>);
    }

    SECTION("When the target is of a different kind.")
    {
        STATIC_CHECK(!gimo::processable_by<NullableFake<int>, template_pipeline_t<ExpectedFake>>);
        STATIC_CHECK(!gimo::processable_by<NullableFake<int>, explicit_pipeline_t<ExpectedFake<int>>>);
        STATIC_CHECK(!gimo::processable_by<ExpectedFake<int>, template_pipeline_t<NullableFake>>);
        STATIC_CHECK(!gimo::processable_by<ExpectedFake<int>, explicit_pipeline_t<NullableFake<int>>>);
        STATIC_CHECK(!gimo::processable_by<SelfErrorFake, template_pipeline_t<NullableFake>>);
    }

    SECTION("When just one of them has a value-type.")
    {
        STATIC_CHECK(!gimo::processable_by<ExpectedFake<int>, explicit_pipeline_t<ExpectedFake<void>>>);
        STATIC_CHECK(!gimo::processable_by<ExpectedFake<void>, explicit_pipeline_t<ExpectedFake<int>>>);
    }
}
