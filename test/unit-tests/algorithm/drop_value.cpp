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

using namespace gimo;

namespace
{
    class NonRebindable
        : public testing::ExpectedFake<int, int>
    {
    };

    // Doesn't keep its error-type.
    class ErrorChanging
        : public testing::ExpectedFake<int, int>
    {
    };

    // Rebinds to a type, which still has a value-type.
    class WronglyRebindable
        : public testing::ExpectedFake<int, int>
    {
    };
}

template <>
struct gimo::traits<NonRebindable>
{
    using category = gimo::category::fallible<int, int>;
};

template <>
struct gimo::traits<WronglyRebindable>
{
    using category = gimo::category::fallible<int, int>;

    template <typename V>
    using rebind_value = testing::ExpectedFake<int, int>;
};

template <>
struct gimo::traits<ErrorChanging>
{
    using category = gimo::category::fallible<int, int>;

    template <typename V>
    using rebind_value = testing::ExpectedFake<V, long>;
};

TEMPLATE_LIST_TEST_CASE(
    "drop_value algorithm rebinds the value-type to void.",
    "[algorithm]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;
    using Input = testing::ExpectedFake<int>;
    using Output = testing::ExpectedFake<void>;

    auto const pipeline = gimo::drop_value();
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
    "gimo::drop_value creates an appropriate pipeline.",
    "[algorithm]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;
    using Input = testing::ExpectedFake<int>;

    auto pipeline = gimo::drop_value();
    STATIC_CHECK(gimo::pipeline<decltype(pipeline)>);
    STATIC_CHECK(gimo::processable_by<Input, typename with_qualification::template type<decltype(pipeline)>>);

    CHECK(testing::ExpectedFake<void>{} == with_qualification::cast(pipeline)(Input{42}));
}

TEST_CASE(
    "drop_value algorithm requires a fallible input with a value-type, which can be rebound to void.",
    "[algorithm]")
{
    using testing::ExpectedFake;
    using Pipeline = decltype(gimo::drop_value());

    STATIC_CHECK(gimo::processable_by<ExpectedFake<std::unique_ptr<int>> const&, Pipeline>);

    STATIC_CHECK(!gimo::processable_by<testing::NullableFake<int>, Pipeline>);
    STATIC_CHECK(!gimo::processable_by<ExpectedFake<void>, Pipeline>);
    STATIC_CHECK(!gimo::processable_by<testing::SelfErrorFake, Pipeline>);
    STATIC_CHECK(!gimo::processable_by<NonRebindable, Pipeline>);
    STATIC_CHECK(!gimo::processable_by<WronglyRebindable, Pipeline>);
    STATIC_CHECK(!gimo::processable_by<ErrorChanging, Pipeline>);
    STATIC_CHECK(!gimo::processable_by<ExpectedFake<int, std::unique_ptr<int>>&, Pipeline>);
}
