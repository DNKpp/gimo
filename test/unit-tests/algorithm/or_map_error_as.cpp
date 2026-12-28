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
#include <optional>
#include <string>
#include <string_view>
#include <tuple>
#include <type_traits>
#include <utility>

using namespace gimo;

namespace
{
    struct template_form
    {
        template <typename Value, typename Action>
        [[nodiscard]]
        static constexpr auto create(Action&& action)
        {
            return gimo::or_map_error_as<testing::ExpectedFake>(std::forward<Action>(action));
        }
    };

    struct explicit_form
    {
        template <typename Value, typename Action>
        [[nodiscard]]
        static constexpr auto create(Action&& action)
        {
            return gimo::or_map_error_as<testing::ExpectedFake<Value, int>>(std::forward<Action>(action));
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

    template <template <typename...> typename Target, typename Action>
    using template_pipeline_t = decltype(gimo::or_map_error_as<Target>(std::declval<Action>()));

    template <typename Target, typename Action>
    using explicit_pipeline_t = decltype(gimo::or_map_error_as<Target>(std::declval<Action>()));

    template <typename Value, typename Error, typename Unused = int>
    using ExpectedAlias = testing::ExpectedFake<Value, Error>;

    template <typename Value, typename Error>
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

    // A fallible without a value, which stores its error in-place.
    template <typename Error>
    class InplaceStatus
    {
    public:
        [[nodiscard]]
        InplaceStatus() = default;

        template <typename Arg>
        [[nodiscard]]
        explicit InplaceStatus(std::in_place_t, Arg&& arg)
            : m_Error{std::in_place, std::forward<Arg>(arg)}
        {
        }

        [[nodiscard]]
        bool has_value() const noexcept
        {
            return !m_Error.has_value();
        }

        [[nodiscard]]
        Error const& error() const
        {
            return m_Error.value();
        }

    private:
        std::optional<Error> m_Error{};
    };

    // Only accepts objects of the actual error-type.
    template <typename Error>
    class StrictStatus
        : public InplaceStatus<Error>
    {
    public:
        using InplaceStatus<Error>::InplaceStatus;
    };

    // Can't be created from an error.
    class WithoutFromError
        : public InplaceStatus<int>
    {
    public:
        using InplaceStatus::InplaceStatus;
    };
}

template <typename Error>
struct gimo::traits<InplaceStatus<Error>>
{
    using category = gimo::category::fallible<void, Error>;

    [[nodiscard]]
    static InplaceStatus<Error> from_value()
    {
        return InplaceStatus<Error>{};
    }

    template <typename Arg>
        requires std::constructible_from<Error, Arg&&>
    [[nodiscard]]
    static InplaceStatus<Error> from_error(Arg&& arg)
    {
        return InplaceStatus<Error>{std::in_place, std::forward<Arg>(arg)};
    }
};

template <typename Error>
struct gimo::traits<StrictStatus<Error>>
{
    using category = gimo::category::fallible<void, Error>;

    [[nodiscard]]
    static StrictStatus<Error> from_value()
    {
        return StrictStatus<Error>{};
    }

    [[nodiscard]]
    static StrictStatus<Error> from_error(Error error)
    {
        return StrictStatus<Error>{std::in_place, std::move(error)};
    }
};

template <>
struct gimo::traits<WithoutFromError>
{
    using category = gimo::category::fallible<void, int>;

    static WithoutFromError from_value();
};

TEMPLATE_LIST_TEST_CASE(
    "or_map_error_as algorithm invokes its action with the error, when there is any.",
    "[algorithm]",
    form_and_qualification_list)
{
    using form = TestType::form;
    using with_qualification = TestType::with_qualification;
    using Input = testing::ExpectedFake<float>;
    using Output = testing::ExpectedFake<float, int>;

    mimicpp::Mock<
        int(std::string) &,
        int(std::string) const&,
        int(std::string) &&,
        int(std::string) const&&>
        action{};

    SECTION("When input holds an error, the action is invoked.")
    {
        SCOPED_EXP with_qualification::cast(action).expect_call("An error.")
            and finally::returns(42);

        Input const input{Input::from_error("An error.")};
        auto pipeline = form::template create<float>(std::move(action));
        STATIC_REQUIRE(gimo::processable_by<Input const&, typename with_qualification::template type<decltype(pipeline)>>);

        decltype(auto) result = with_qualification::cast(pipeline)(input);
        STATIC_REQUIRE(std::same_as<Output, decltype(result)>);
        REQUIRE(!result);
        CHECK(42 == result.error());
    }

    SECTION("When input has a value, the action is not invoked.")
    {
        Input const input{1337.f};
        auto pipeline = form::template create<float>(std::move(action));

        decltype(auto) result = with_qualification::cast(pipeline)(input);
        STATIC_REQUIRE(std::same_as<Output, decltype(result)>);
        REQUIRE(result);
        CHECK(1337.f == *result);
    }
}

TEMPLATE_LIST_TEST_CASE(
    "or_map_error_as algorithm accepts fallibles with any cv-ref qualification.",
    "[algorithm]",
    form_and_qualification_list)
{
    using form = TestType::form;
    using with_qualification = TestType::with_qualification;
    using Input = testing::ExpectedFake<float>;

    mimicpp::Mock<
        int(std::string&) const,
        int(std::string const&) const,
        int(std::string&&) const,
        int(std::string const&&) const> const action{};

    auto const pipeline = form::template create<float>(std::cref(action));
    STATIC_REQUIRE(gimo::processable_by<typename with_qualification::template type<Input>, decltype(pipeline)>);

    using ExpectedRef = with_qualification::template type<std::string>;
    SCOPED_EXP action.expect_call(matches::type<ExpectedRef>)
        and expect::arg<0>(matches::str::eq("An error."))
        and finally::returns(42);

    auto input = Input::from_error("An error.");
    decltype(auto) result = pipeline(with_qualification::cast(input));
    STATIC_REQUIRE(std::same_as<testing::ExpectedFake<float, int>, decltype(result)>);
    REQUIRE(!result);
    CHECK(42 == result.error());
}

TEMPLATE_LIST_TEST_CASE(
    "or_map_error_as algorithm supports void value-types and doesn't require a rebindable input.",
    "[algorithm]",
    form_and_qualification_list)
{
    using form = TestType::form;
    using with_qualification = TestType::with_qualification;
    using Input = testing::SelfErrorFake;
    using Output = testing::ExpectedFake<void, int>;
    STATIC_REQUIRE(!gimo::rebindable_error_to<Input, int>);

    mimicpp::Mock<int(Input const&) const> const action{};
    auto const pipeline = form::template create<void>(std::cref(action));
    STATIC_REQUIRE(gimo::processable_by<typename with_qualification::template type<Input>, decltype(pipeline)>);

    SECTION("When input denotes success, it's transferred into the result.")
    {
        Input input{};

        decltype(auto) result = pipeline(with_qualification::cast(input));
        STATIC_REQUIRE(std::same_as<Output, decltype(result)>);
        CHECK(result);
    }

    SECTION("When input holds an error, the action is invoked.")
    {
        SCOPED_EXP action.expect_call(Input{"An error."})
            and finally::returns(42);

        Input input{"An error."};
        decltype(auto) result = pipeline(with_qualification::cast(input));
        STATIC_REQUIRE(std::same_as<Output, decltype(result)>);
        REQUIRE(!result);
        CHECK(42 == result.error());
    }
}

TEMPLATE_LIST_TEST_CASE(
    "gimo::or_map_error_as creates an appropriate pipeline.",
    "[algorithm]",
    form_and_qualification_list)
{
    using form = TestType::form;
    using with_qualification = TestType::with_qualification;
    using Input = testing::ExpectedFake<float>;

    mimicpp::Mock<int(std::string const&) const> const inner{};
    auto action = [&](std::string const& error) { return inner(error); };

    decltype(auto) pipeline = form::template create<float>(with_qualification::cast(action));
    STATIC_CHECK(gimo::pipeline<decltype(pipeline)>);
    STATIC_CHECK(gimo::processable_by<Input, decltype(pipeline)>);

    SCOPED_EXP inner.expect_call("An error.")
        and finally::returns(42);
    CHECK(testing::ExpectedFake<float, int>::from_error(42) == pipeline(Input::from_error("An error.")));
}

TEMPLATE_LIST_TEST_CASE(
    "or_map_error_as algorithm stores an independent error, if the action returns a reference.",
    "[algorithm]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;
    using ResultRef = with_qualification::template type<std::string>;
    using Input = testing::ExpectedFake<int, int>;
    using Output = testing::ExpectedFake<int, std::string>;

    std::string source{"An error."};
    auto const action = [&](int) -> ResultRef { return with_qualification::cast(source); };

    auto const check = [&](auto const& pipeline) {
        decltype(auto) result = pipeline(Input::from_error(42));
        STATIC_REQUIRE(std::same_as<Output, decltype(result)>);
        REQUIRE(!result);
        CHECK("An error." == result.error());
        CHECK(&source != &result.error());
    };

    SECTION("With a template.")
    {
        check(or_map_error_as<testing::ExpectedFake>(action));
    }

    SECTION("With an explicit type.")
    {
        check(or_map_error_as<Output>(action));
    }
}

TEST_CASE(
    "or_map_error_as algorithm constructs the error directly from the action's result, if the target supports it.",
    "[algorithm]")
{
    using testing::Tracked;
    using Input = testing::ExpectedFake<void, int>;
    using Target = InplaceStatus<Tracked>;

    SECTION("When the action returns a rvalue-reference.")
    {
        Tracked source{42};
        SCOPED_EXP source.expect_relocate()
            and expect::once();

        decltype(auto) result = or_map_error_as<Target>([&](int) -> Tracked&& { return std::move(source); })(Input::from_error(1337));
        STATIC_REQUIRE(std::same_as<Target, decltype(result)>);
        REQUIRE(!result.has_value());
        CHECK(42 == result.error().value);
    }

    SECTION("When the action returns a different type, the error is constructed in-place.")
    {
        decltype(auto) result = or_map_error_as<Target>(std::identity{})(Input::from_error(42));
        STATIC_REQUIRE(std::same_as<Target, decltype(result)>);
        REQUIRE(!result.has_value());
        CHECK(42 == result.error().value);
    }
}

TEST_CASE(
    "or_map_error_as algorithm constructs the error on its own, if the target only accepts its error-type.",
    "[algorithm]")
{
    using Input = testing::ExpectedFake<void, int>;
    using Target = StrictStatus<ExplicitlyConvertible>;

    auto const pipeline = or_map_error_as<Target>(std::identity{});
    STATIC_REQUIRE(!gimo::constructible_from_error<Target, int>);
    STATIC_REQUIRE(gimo::processable_by<Input, decltype(pipeline)>);

    SECTION("When input holds an error.")
    {
        decltype(auto) result = pipeline(Input::from_error(42));
        STATIC_REQUIRE(std::same_as<Target, decltype(result)>);
        REQUIRE(!result.has_value());
        CHECK(42 == result.error().value);
    }

    SECTION("When input denotes success.")
    {
        decltype(auto) result = pipeline(Input{});
        STATIC_REQUIRE(std::same_as<Target, decltype(result)>);
        CHECK(result.has_value());
    }
}

TEST_CASE(
    "or_map_error_as algorithm with an explicit type considers explicit constructors, but no casts.",
    "[algorithm]")
{
    using testing::ExpectedFake;
    using Input = ExpectedFake<float, int>;

    enum class Enum
    {
    };

    using Target = ExpectedFake<float, ExplicitlyConvertible>;
    decltype(auto) result = or_map_error_as<Target>(std::identity{})(Input::from_error(42));
    STATIC_REQUIRE(std::same_as<Target, decltype(result)>);
    REQUIRE(!result);
    CHECK(42 == result.error().value);

    STATIC_CHECK(!gimo::processable_by<Input, explicit_pipeline_t<ExpectedFake<float, std::string>, std::identity>>);
    STATIC_CHECK(!gimo::processable_by<Input, explicit_pipeline_t<ExpectedFake<float, Enum>, std::identity>>);
}

TEST_CASE(
    "or_map_error_as algorithm supports alias templates.",
    "[algorithm]")
{
    using Input = testing::ExpectedFake<float, int>;
    using Output = testing::ExpectedFake<float, std::string>;

    decltype(auto) result = or_map_error_as<ExpectedAlias>([](int const code) { return std::to_string(code); })(Input::from_error(42));
    STATIC_REQUIRE(std::same_as<Output, decltype(result)>);
    REQUIRE(!result);
    CHECK("42" == result.error());
}

TEST_CASE(
    "or_map_error_as algorithm requires the exact value-type of the input.",
    "[algorithm]")
{
    using testing::ExpectedFake;

    STATIC_CHECK(gimo::processable_by<ExpectedFake<int, int>, explicit_pipeline_t<ExpectedFake<int, int>, std::identity>>);
    STATIC_CHECK(!gimo::processable_by<ExpectedFake<int, int>, explicit_pipeline_t<ExpectedFake<long, int>, std::identity>>);
    STATIC_CHECK(!gimo::processable_by<ExpectedFake<int, int>, explicit_pipeline_t<ExpectedFake<void, int>, std::identity>>);
    STATIC_CHECK(!gimo::processable_by<ExpectedFake<void, int>, explicit_pipeline_t<ExpectedFake<int, int>, std::identity>>);
    STATIC_CHECK(!gimo::processable_by<
                 ExpectedFake<std::string, int>,
                 explicit_pipeline_t<ExpectedFake<std::string_view, int>, std::identity>>);
}

TEST_CASE(
    "or_map_error_as algorithm requires the value to be propagatable to the target.",
    "[algorithm]")
{
    using testing::ExpectedFake;
    using Input = ExpectedFake<std::unique_ptr<int>, int>;
    using Action = decltype([](int) { return 42.f; });

    STATIC_CHECK(gimo::processable_by<Input, template_pipeline_t<ExpectedFake, Action>>);
    STATIC_CHECK(!gimo::processable_by<Input&, template_pipeline_t<ExpectedFake, Action>>);
    STATIC_CHECK(!gimo::processable_by<Input const&, template_pipeline_t<ExpectedFake, Action>>);

    decltype(auto) result = or_map_error_as<ExpectedFake>(Action{})(Input{std::make_unique<int>(42)});
    STATIC_REQUIRE(std::same_as<ExpectedFake<std::unique_ptr<int>, float>, decltype(result)>);
    REQUIRE(result);
    CHECK(42 == **result);
}

TEST_CASE(
    "or_map_error_as algorithm requires an action accepting the error and returning an error.",
    "[algorithm]")
{
    using testing::ExpectedFake;
    using Input = ExpectedFake<int, int>;

    using Nullary = decltype([] { return 42; });
    using ReturningVoid = decltype([](int) {});

    STATIC_CHECK(!gimo::processable_by<Input, template_pipeline_t<ExpectedFake, Nullary>>);
    STATIC_CHECK(!gimo::processable_by<Input, template_pipeline_t<ExpectedFake, ReturningVoid>>);
    STATIC_CHECK(!gimo::processable_by<Input, explicit_pipeline_t<Input, Nullary>>);
    STATIC_CHECK(!gimo::processable_by<Input, explicit_pipeline_t<Input, ReturningVoid>>);
}

TEST_CASE(
    "or_map_error_as algorithm requires a fallible input and a fallible target, which can be created from an error.",
    "[algorithm]")
{
    using testing::ExpectedFake;
    using testing::NullableFake;
    using Input = ExpectedFake<int, int>;

    SECTION("When the input is a nullable.")
    {
        STATIC_CHECK(!gimo::processable_by<NullableFake<int>, template_pipeline_t<ExpectedFake, std::identity>>);
        STATIC_CHECK(!gimo::processable_by<NullableFake<int>, explicit_pipeline_t<Input, std::identity>>);
        STATIC_CHECK(!gimo::processable_by<NullableFake<int>, explicit_pipeline_t<NullableFake<int>, std::identity>>);
    }

    SECTION("When the target is not a fallible.")
    {
        STATIC_CHECK(!gimo::processable_by<Input, template_pipeline_t<NullableFake, std::identity>>);
        STATIC_CHECK(!gimo::processable_by<Input, template_pipeline_t<NonObservable, std::identity>>);
        STATIC_CHECK(!gimo::processable_by<Input, explicit_pipeline_t<NullableFake<int>, std::identity>>);
        STATIC_CHECK(!gimo::processable_by<Input, explicit_pipeline_t<int, std::identity>>);
    }

    SECTION("When the target can not be created from an error.")
    {
        STATIC_CHECK(!gimo::processable_by<ExpectedFake<void, int>, explicit_pipeline_t<WithoutFromError, std::identity>>);
    }
}
