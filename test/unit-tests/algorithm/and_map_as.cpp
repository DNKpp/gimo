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
#include <type_traits>
#include <utility>

using namespace gimo;

namespace
{
    struct template_form
    {
        template <typename Action>
        [[nodiscard]]
        static constexpr auto to_nullable(Action&& action)
        {
            return gimo::and_map_as<testing::NullableFake>(std::forward<Action>(action));
        }

        template <typename Error = std::string, typename Action>
        [[nodiscard]]
        static constexpr auto to_expected(Action&& action)
        {
            return gimo::and_map_as<testing::ExpectedFake>(std::forward<Action>(action));
        }
    };

    struct explicit_form
    {
        template <typename Action>
        [[nodiscard]]
        static constexpr auto to_nullable(Action&& action)
        {
            return gimo::and_map_as<testing::NullableFake<int>>(std::forward<Action>(action));
        }

        template <typename Error = std::string, typename Action>
        [[nodiscard]]
        static constexpr auto to_expected(Action&& action)
        {
            return gimo::and_map_as<testing::ExpectedFake<int, Error>>(std::forward<Action>(action));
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
    using template_pipeline_t = decltype(gimo::and_map_as<Target>(std::declval<Action>()));

    template <typename Target, typename Action>
    using explicit_pipeline_t = decltype(gimo::and_map_as<Target>(std::declval<Action>()));

    template <typename Value, typename Unused = int>
    using NullableAlias = testing::NullableFake<Value>;

    template <typename Value>
    using FixedErrorAlias = testing::ExpectedFake<Value, int>;

    template <typename T>
    struct NonObservable
    {
        T value{};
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

TEMPLATE_LIST_TEST_CASE(
    "and_map_as algorithm invokes its action with the contained value, when there is any.",
    "[algorithm]",
    form_and_qualification_list)
{
    using form = TestType::form;
    using with_qualification = TestType::with_qualification;
    using Input = testing::PlainNullableFake<float>;

    mimicpp::Mock<
        int(float) &,
        int(float) const&,
        int(float) &&,
        int(float) const&&>
        action{};

    SECTION("When input has a value, the action is invoked.")
    {
        SCOPED_EXP with_qualification::cast(action).expect_call(1337.f)
            and finally::returns(42);

        Input const opt{1337.f};
        auto pipeline = form::to_nullable(std::move(action));
        STATIC_REQUIRE(gimo::processable_by<Input const&, typename with_qualification::template type<decltype(pipeline)>>);

        decltype(auto) result = with_qualification::cast(pipeline)(opt);
        STATIC_REQUIRE(std::same_as<testing::NullableFake<int>, decltype(result)>);
        REQUIRE(result);
        CHECK(42 == *result);
    }

    SECTION("When input is empty, action is not invoked.")
    {
        Input const opt{detail::null_v<Input>};
        auto pipeline = form::to_nullable(std::move(action));

        decltype(auto) result = with_qualification::cast(pipeline)(opt);
        STATIC_REQUIRE(std::same_as<testing::NullableFake<int>, decltype(result)>);
        CHECK(!result);
    }
}

TEMPLATE_LIST_TEST_CASE(
    "and_map_as algorithm accepts nullables with any cv-ref qualification.",
    "[algorithm]",
    form_and_qualification_list)
{
    using form = TestType::form;
    using with_qualification = TestType::with_qualification;
    using Input = testing::PlainNullableFake<float>;

    mimicpp::Mock<
        int(float&) const,
        int(float const&) const,
        int(float&&) const,
        int(float const&&) const> const action{};

    auto const pipeline = form::to_nullable(std::cref(action));
    STATIC_REQUIRE(gimo::processable_by<typename with_qualification::template type<Input>, decltype(pipeline)>);

    using ExpectedRef = with_qualification::template type<float>;
    SCOPED_EXP action.expect_call(matches::type<ExpectedRef>)
        and expect::arg<0>(matches::eq(1337.f))
        and finally::returns(42);

    Input opt{1337.f};
    decltype(auto) result = pipeline(with_qualification::cast(opt));
    STATIC_REQUIRE(std::same_as<testing::NullableFake<int>, decltype(result)>);
    REQUIRE(result);
    CHECK(42 == *result);
}

TEMPLATE_LIST_TEST_CASE(
    "and_map_as algorithm supports expected_like types.",
    "[algorithm]",
    form_and_qualification_list)
{
    using form = TestType::form;
    using with_qualification = TestType::with_qualification;
    using Input = testing::ExpectedFake<float>;

    mimicpp::Mock<
        int(float&) const,
        int(float const&) const,
        int(float&&) const,
        int(float const&&) const> const action{};

    auto const pipeline = form::to_expected(std::cref(action));
    STATIC_REQUIRE(gimo::processable_by<typename with_qualification::template type<Input>, decltype(pipeline)>);

    SECTION("When input has a value, the action is invoked.")
    {
        using ExpectedRef = with_qualification::template type<float>;
        SCOPED_EXP action.expect_call(matches::type<ExpectedRef>)
            and expect::arg<0>(matches::eq(1337.f))
            and finally::returns(42);

        Input expected{1337.f};
        decltype(auto) result = pipeline(with_qualification::cast(expected));
        STATIC_REQUIRE(std::same_as<testing::ExpectedFake<int>, decltype(result)>);
        REQUIRE(result);
        CHECK(42 == *result);
    }

    SECTION("When input holds an error, the error is forwarded.")
    {
        auto expected = Input::from_error("An error.");
        decltype(auto) result = pipeline(with_qualification::cast(expected));
        STATIC_REQUIRE(std::same_as<testing::ExpectedFake<int>, decltype(result)>);
        REQUIRE(!result);
        CHECK("An error." == result.error());
    }
}

TEMPLATE_LIST_TEST_CASE(
    "and_map_as algorithm invokes its action without any arguments, if the input has no value-type.",
    "[algorithm]",
    form_and_qualification_list)
{
    using form = TestType::form;
    using with_qualification = TestType::with_qualification;
    using Input = testing::SelfErrorFake;
    using Result = testing::ExpectedFake<int, Input>;

    mimicpp::Mock<int() const> const action{};
    auto const pipeline = form::template to_expected<Input>(std::cref(action));
    STATIC_REQUIRE(gimo::processable_by<typename with_qualification::template type<Input>, decltype(pipeline)>);

    SECTION("When input denotes success, the action is invoked.")
    {
        SCOPED_EXP action.expect_call()
            and finally::returns(42);

        Input source{};
        decltype(auto) result = pipeline(with_qualification::cast(source));
        STATIC_REQUIRE(std::same_as<Result, decltype(result)>);
        REQUIRE(result);
        CHECK(42 == *result);
    }

    SECTION("When input holds an error, the error is forwarded.")
    {
        Input source{"An error."};
        decltype(auto) result = pipeline(with_qualification::cast(source));
        STATIC_REQUIRE(std::same_as<Result, decltype(result)>);
        REQUIRE(!result);
        CHECK(Input{"An error."} == result.error());
    }
}

TEMPLATE_LIST_TEST_CASE(
    "gimo::and_map_as creates an appropriate pipeline.",
    "[algorithm]",
    form_and_qualification_list)
{
    using form = TestType::form;
    using with_qualification = TestType::with_qualification;
    using Input = testing::PlainNullableFake<float>;

    mimicpp::Mock<int(float) const> const inner{};
    auto action = [&](float const v) { return inner(v); };

    decltype(auto) pipeline = form::to_nullable(with_qualification::cast(action));
    STATIC_CHECK(gimo::pipeline<decltype(pipeline)>);
    STATIC_CHECK(gimo::processable_by<Input, decltype(pipeline)>);

    SCOPED_EXP inner.expect_call(1337.f)
        and finally::returns(42);
    CHECK(testing::NullableFake{42} == pipeline(Input{1337.f}));
}

TEMPLATE_LIST_TEST_CASE(
    "and_map_as algorithm stores an independent value, if the action returns a reference.",
    "[algorithm]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;
    using ResultRef = with_qualification::template type<std::string>;

    std::string source{"Hello, World!"};
    auto const action = [&](int) -> ResultRef { return with_qualification::cast(source); };

    auto const check = [&]<typename Expected>(std::type_identity<Expected>, auto const& input, auto const& pipeline) {
        decltype(auto) result = pipeline(input);
        STATIC_REQUIRE(std::same_as<Expected, decltype(result)>);
        REQUIRE(result);
        CHECK("Hello, World!" == *result);
        CHECK(&source != &*result);
    };

    SECTION("For nullables.")
    {
        using Target = testing::NullableFake<std::string>;
        testing::PlainNullableFake<int> const input{42};

        SECTION("With a template.")
        {
            check(std::type_identity<Target>{}, input, and_map_as<testing::NullableFake>(action));
        }

        SECTION("With an explicit type.")
        {
            check(std::type_identity<Target>{}, input, and_map_as<Target>(action));
        }
    }

    SECTION("For expected-likes.")
    {
        using Target = testing::ExpectedFake<std::string>;
        testing::ExpectedFake<int> const input{42};

        SECTION("With a template.")
        {
            check(std::type_identity<Target>{}, input, and_map_as<testing::ExpectedFake>(action));
        }

        SECTION("With an explicit type.")
        {
            check(std::type_identity<Target>{}, input, and_map_as<Target>(action));
        }
    }
}

TEST_CASE(
    "and_map_as algorithm moves from returned rvalue-references.",
    "[algorithm]")
{
    using Value = std::unique_ptr<int>;
    using Input = testing::PlainNullableFake<Value>;
    using Target = testing::NullableFake<Value>;

    SECTION("With a template.")
    {
        auto const pipeline = and_map_as<testing::NullableFake>(std::identity{});
        STATIC_CHECK(!gimo::processable_by<Input&, decltype(pipeline)>);
        STATIC_REQUIRE(gimo::processable_by<Input, decltype(pipeline)>);

        decltype(auto) result = pipeline(Input{std::make_unique<int>(42)});
        STATIC_REQUIRE(std::same_as<Target, decltype(result)>);
        REQUIRE(result);
        CHECK(42 == **result);
    }

    SECTION("With an explicit type.")
    {
        auto const pipeline = and_map_as<Target>(std::identity{});
        STATIC_CHECK(!gimo::processable_by<Input&, decltype(pipeline)>);
        STATIC_REQUIRE(gimo::processable_by<Input, decltype(pipeline)>);

        decltype(auto) result = pipeline(Input{std::make_unique<int>(42)});
        STATIC_REQUIRE(std::same_as<Target, decltype(result)>);
        REQUIRE(result);
        CHECK(42 == **result);
    }

    SECTION("With an explicit type, which has a different value-type.")
    {
        using ConvertedTarget = testing::NullableFake<std::shared_ptr<int>>;

        auto const pipeline = and_map_as<ConvertedTarget>(std::identity{});
        STATIC_CHECK(!gimo::processable_by<Input&, decltype(pipeline)>);
        STATIC_REQUIRE(gimo::processable_by<Input, decltype(pipeline)>);

        decltype(auto) result = pipeline(Input{std::make_unique<int>(42)});
        STATIC_REQUIRE(std::same_as<ConvertedTarget, decltype(result)>);
        REQUIRE(result);
        CHECK(42 == **result);
    }
}

TEST_CASE(
    "and_map_as algorithm constructs the value directly from the action's result, if the target supports it.",
    "[algorithm]")
{
    using testing::Tracked;
    using Input = testing::PlainNullableFake<int>;
    using Target = testing::NullableFake<Tracked>;

    SECTION("When the action returns a rvalue-reference.")
    {
        Tracked source{42};
        SCOPED_EXP source.expect_relocate()
            and expect::once();

        decltype(auto) result = and_map_as<Target>([&](int) -> Tracked&& { return std::move(source); })(Input{1337});
        REQUIRE(result);
        CHECK(42 == (*result).value);
    }

    SECTION("When the action returns a lvalue-reference, it's just copied.")
    {
        Tracked const source{42};

        decltype(auto) result = and_map_as<Target>([&](int) -> Tracked const& { return source; })(Input{1337});
        REQUIRE(result);
        CHECK(42 == (*result).value);
    }

    SECTION("When the action returns a different type, the value is constructed in-place.")
    {
        decltype(auto) result = and_map_as<Target>(std::identity{})(Input{42});
        REQUIRE(result);
        CHECK(42 == (*result).value);
    }
}

namespace
{
    // Only accepts objects of the actual value-type.
    template <typename Value>
    class StrictNullable
        : public testing::NullableFake<Value>
    {
        using Super = testing::NullableFake<Value>;

    public:
        using Super::Super;

        constexpr StrictNullable& operator=(typename Super::null_t const null) noexcept
        {
            Super::operator=(null);

            return *this;
        }
    };
}

template <typename Value>
struct gimo::traits<StrictNullable<Value>>
{
    using category = gimo::category::nullable<Value>;

    static constexpr typename testing::NullableFake<Value>::null_t null{};

    [[nodiscard]]
    static constexpr StrictNullable<Value> from_value(Value value)
    {
        return StrictNullable<Value>{std::move(value)};
    }
};

TEST_CASE(
    "and_map_as algorithm constructs the value on its own, if the target only accepts its value-type.",
    "[algorithm]")
{
    using Input = testing::PlainNullableFake<int>;
    using Target = StrictNullable<ExplicitlyConvertible>;

    auto const pipeline = and_map_as<Target>(std::identity{});
    STATIC_REQUIRE(gimo::processable_by<Input, decltype(pipeline)>);

    SECTION("When input has a value.")
    {
        decltype(auto) result = pipeline(Input{42});
        STATIC_REQUIRE(std::same_as<Target, decltype(result)>);
        REQUIRE(result);
        CHECK(42 == (*result).value);
    }

    SECTION("When input is empty.")
    {
        decltype(auto) result = pipeline(Input{detail::null_v<Input>});
        STATIC_REQUIRE(std::same_as<Target, decltype(result)>);
        CHECK(!result);
    }
}

TEST_CASE(
    "and_map_as algorithm with a template takes the value-type from the action and the error-type from the input.",
    "[algorithm]")
{
    using Input = testing::ExpectedFake<int, long>;
    using Result = testing::ExpectedFake<char const*, long>;

    constexpr char const* text{"Hello, World!"};
    mimicpp::Mock<char const*(int) const> const action{};
    auto const pipeline = and_map_as<testing::ExpectedFake>(std::cref(action));

    SECTION("When input has a value.")
    {
        SCOPED_EXP action.expect_call(1337)
            and finally::returns(text);

        decltype(auto) result = pipeline(Input{1337});
        STATIC_REQUIRE(std::same_as<Result, decltype(result)>);
        REQUIRE(result);
        CHECK(std::string_view{"Hello, World!"} == *result);
    }

    SECTION("When input holds an error.")
    {
        decltype(auto) result = pipeline(Input::from_error(42));
        STATIC_REQUIRE(std::same_as<Result, decltype(result)>);
        REQUIRE(!result);
        CHECK(42 == result.error());
    }
}

TEST_CASE(
    "and_map_as algorithm supports alias templates.",
    "[algorithm]")
{
    using testing::ExpectedFake;
    using testing::NullableFake;
    using testing::PlainNullableFake;

    SECTION("For nullables.")
    {
        decltype(auto) result = and_map_as<NullableAlias>(std::identity{})(PlainNullableFake<int>{42});
        STATIC_REQUIRE(std::same_as<NullableFake<int>, decltype(result)>);
        REQUIRE(result);
        CHECK(42 == *result);
    }

    SECTION("For fallibles, if the alias has a fixed error-type.")
    {
        using Input = ExpectedFake<float, int>;

        decltype(auto) result = and_map_as<FixedErrorAlias>([](float) { return 42; })(Input{4.2f});
        STATIC_REQUIRE(std::same_as<ExpectedFake<int, int>, decltype(result)>);
        REQUIRE(result);
        CHECK(42 == *result);

        decltype(auto) failed = and_map_as<FixedErrorAlias>([](float) { return 42; })(Input::from_error(1337));
        REQUIRE(!failed);
        CHECK(1337 == failed.error());

        STATIC_CHECK(!gimo::processable_by<ExpectedFake<float, long>, template_pipeline_t<FixedErrorAlias, std::identity>>);
    }
}

TEST_CASE(
    "and_map_as algorithm with an explicit type constructs the value from the action's result.",
    "[algorithm]")
{
    SECTION("For nullables.")
    {
        using Input = testing::PlainNullableFake<int>;
        using Target = testing::NullableFake<std::string_view>;

        std::string const source{"Hello, World!"};
        mimicpp::Mock<std::string const&(int) const> const action{};
        SCOPED_EXP action.expect_call(1337)
            and finally::returns(std::cref(source));

        decltype(auto) result = and_map_as<Target>(std::cref(action))(Input{1337});
        STATIC_REQUIRE(std::same_as<Target, decltype(result)>);
        REQUIRE(result);
        CHECK(source == *result);
        CHECK(source.data() == (*result).data());
    }

    SECTION("For expected-likes.")
    {
        using Input = testing::ExpectedFake<int>;
        using Target = testing::ExpectedFake<std::string>;

        constexpr char const* text{"Hello, World!"};
        mimicpp::Mock<char const*(int) const> const action{};
        SCOPED_EXP action.expect_call(1337)
            and finally::returns(text);

        decltype(auto) result = and_map_as<Target>(std::cref(action))(Input{1337});
        STATIC_REQUIRE(std::same_as<Target, decltype(result)>);
        REQUIRE(result);
        CHECK("Hello, World!" == *result);
    }
}

TEST_CASE(
    "and_map_as algorithm with an explicit type considers explicit constructors, but no casts.",
    "[algorithm]")
{
    using testing::ExpectedFake;
    using testing::NullableFake;
    using testing::PlainNullableFake;

    enum class Enum
    {
    };

    SECTION("For nullables.")
    {
        using Target = NullableFake<ExplicitlyConvertible>;

        decltype(auto) result = and_map_as<Target>(std::identity{})(PlainNullableFake<int>{42});
        STATIC_REQUIRE(std::same_as<Target, decltype(result)>);
        REQUIRE(result);
        CHECK(42 == (*result).value);
    }

    SECTION("For expected-likes.")
    {
        using Target = ExpectedFake<ExplicitlyConvertible>;

        decltype(auto) result = and_map_as<Target>(std::identity{})(ExpectedFake<int>{42});
        STATIC_REQUIRE(std::same_as<Target, decltype(result)>);
        REQUIRE(result);
        CHECK(42 == (*result).value);
    }

    STATIC_CHECK(!gimo::processable_by<PlainNullableFake<int>, explicit_pipeline_t<NullableFake<std::string>, std::identity>>);
    STATIC_CHECK(!gimo::processable_by<PlainNullableFake<int>, explicit_pipeline_t<NullableFake<Enum>, std::identity>>);
    STATIC_CHECK(!gimo::processable_by<ExpectedFake<int>, explicit_pipeline_t<ExpectedFake<Enum>, std::identity>>);
}

TEST_CASE(
    "and_map_as algorithm with an explicit type requires the exact error-type of the input.",
    "[algorithm]")
{
    using testing::ExpectedFake;

    STATIC_CHECK(gimo::processable_by<ExpectedFake<int, int>, explicit_pipeline_t<ExpectedFake<int, int>, std::identity>>);
    STATIC_CHECK(!gimo::processable_by<ExpectedFake<int, int>, explicit_pipeline_t<ExpectedFake<int, long>, std::identity>>);
    STATIC_CHECK(!gimo::processable_by<
                 ExpectedFake<int, std::string>,
                 explicit_pipeline_t<ExpectedFake<int, std::string_view>, std::identity>>);
}

TEST_CASE(
    "and_map_as algorithm requires an action accepting the value and returning a value.",
    "[algorithm]")
{
    using testing::ExpectedFake;
    using testing::NullableFake;
    using testing::PlainNullableFake;

    using Nullary = decltype([] { return 42; });
    using Unary = decltype([](int) { return 42; });
    using ReturningVoid = decltype([](int) {});

    SECTION("With a template.")
    {
        STATIC_CHECK(!gimo::processable_by<PlainNullableFake<int>, template_pipeline_t<NullableFake, Nullary>>);
        STATIC_CHECK(!gimo::processable_by<PlainNullableFake<int>, template_pipeline_t<NullableFake, ReturningVoid>>);
        STATIC_CHECK(!gimo::processable_by<ExpectedFake<int>, template_pipeline_t<ExpectedFake, ReturningVoid>>);
        STATIC_CHECK(!gimo::processable_by<ExpectedFake<void>, template_pipeline_t<ExpectedFake, Unary>>);
    }

    SECTION("With an explicit type.")
    {
        STATIC_CHECK(!gimo::processable_by<PlainNullableFake<int>, explicit_pipeline_t<NullableFake<int>, Nullary>>);
        STATIC_CHECK(!gimo::processable_by<PlainNullableFake<int>, explicit_pipeline_t<NullableFake<int>, ReturningVoid>>);
        STATIC_CHECK(!gimo::processable_by<ExpectedFake<int>, explicit_pipeline_t<ExpectedFake<int>, ReturningVoid>>);
        STATIC_CHECK(!gimo::processable_by<ExpectedFake<int>, explicit_pipeline_t<ExpectedFake<void>, ReturningVoid>>);
        STATIC_CHECK(!gimo::processable_by<ExpectedFake<void>, explicit_pipeline_t<ExpectedFake<int>, Unary>>);
    }
}

TEST_CASE(
    "and_map_as algorithm requires a target of the same kind as the input, which can be created from a value.",
    "[algorithm]")
{
    using testing::ExpectedFake;
    using testing::NullableFake;
    using testing::PlainNullableFake;

    SECTION("When the target is not an observable.")
    {
        STATIC_CHECK(!gimo::processable_by<NullableFake<int>, template_pipeline_t<NonObservable, std::identity>>);
        STATIC_CHECK(!gimo::processable_by<NullableFake<int>, explicit_pipeline_t<NonObservable<int>, std::identity>>);
        STATIC_CHECK(!gimo::processable_by<NullableFake<int>, explicit_pipeline_t<int, std::identity>>);
    }

    SECTION("When the target is of a different kind.")
    {
        STATIC_CHECK(!gimo::processable_by<NullableFake<int>, template_pipeline_t<ExpectedFake, std::identity>>);
        STATIC_CHECK(!gimo::processable_by<NullableFake<int>, explicit_pipeline_t<ExpectedFake<int>, std::identity>>);
        STATIC_CHECK(!gimo::processable_by<ExpectedFake<int>, template_pipeline_t<NullableFake, std::identity>>);
        STATIC_CHECK(!gimo::processable_by<ExpectedFake<int>, explicit_pipeline_t<NullableFake<int>, std::identity>>);
    }

    SECTION("When the target can not be created from a value.")
    {
        STATIC_CHECK(!gimo::processable_by<NullableFake<int>, template_pipeline_t<PlainNullableFake, std::identity>>);
        STATIC_CHECK(!gimo::processable_by<NullableFake<int>, explicit_pipeline_t<PlainNullableFake<int>, std::identity>>);
        STATIC_CHECK(!gimo::processable_by<ExpectedFake<int>, explicit_pipeline_t<ExpectedFake<void>, std::identity>>);
    }
}
