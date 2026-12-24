//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "../test_commons.hpp"

#include <gimo.hpp>
#include <gimo/concepts.hpp>
#include <gimo_ext/boost-shared-ptr.hpp>

#include <concepts>
#include <functional>
#include <memory>
#include <string>

TEMPLATE_TEST_CASE(
    "boost::shared_ptr<T> satisfies the gimo::nullable requirements.",
    "[ext][boost::shared_ptr]",
    boost::shared_ptr<int>,
    boost::shared_ptr<int const>,
    boost::shared_ptr<std::unique_ptr<int>>)
{
    STATIC_CHECK(gimo::nullable<TestType>);
    STATIC_CHECK(gimo::nullable<TestType const>);
    STATIC_CHECK(gimo::nullable<TestType&>);
    STATIC_CHECK(gimo::nullable<TestType const&>);
    STATIC_CHECK(gimo::nullable<TestType&&>);
    STATIC_CHECK(gimo::nullable<TestType const&&>);
    STATIC_CHECK_FALSE(gimo::fallible<TestType>);

    // Values are neither copied into nor moved out of a newly allocated object.
    STATIC_CHECK_FALSE(gimo::constructible_from_value<TestType, typename TestType::element_type>);
    STATIC_CHECK_FALSE(gimo::rebindable_value_to<TestType, int>);
}

TEST_CASE(
    "The value of boost::shared_ptr<T> is read with the value-category of the pointer.",
    "[ext][boost::shared_ptr]")
{
    using gimo::detail::value_result_t;

    STATIC_CHECK(std::same_as<int&, value_result_t<boost::shared_ptr<int>&>>);
    STATIC_CHECK(std::same_as<int&, value_result_t<boost::shared_ptr<int> const&>>);
    STATIC_CHECK(std::same_as<int&, value_result_t<boost::shared_ptr<int>&&>>);
    STATIC_CHECK(std::same_as<int const&, value_result_t<boost::shared_ptr<int const>&&>>);
}

TEMPLATE_TEST_CASE(
    "boost::shared_ptr to arrays and void is not supported.",
    "[ext][boost::shared_ptr]",
    boost::shared_ptr<int[]>,
    boost::shared_ptr<int[3]>,
    boost::shared_ptr<void>,
    boost::shared_ptr<void const>)
{
    STATIC_CHECK_FALSE(gimo::nullable<TestType>);
}

TEMPLATE_LIST_TEST_CASE(
    "boost::shared_ptr can be processed by a pipeline.",
    "[ext][boost::shared_ptr][algorithm]",
    gimo::testing::with_qualification_list)
{
    using with_qualification = TestType;

    mimicpp::Mock<void(int)> onValue{};
    mimicpp::Mock<void()> onNull{};
    auto const pipeline = gimo::and_tap(std::ref(onValue))
                        | gimo::or_tap(std::ref(onNull))
                        | gimo::and_then([](int const value) { return boost::shared_ptr<std::string>{new std::string{std::to_string(value)}}; })
                        | gimo::or_else([] { return boost::shared_ptr<std::string>{new std::string{"fallback"}}; })
                        | gimo::value_or(std::string{});
    STATIC_REQUIRE(gimo::processable_by<typename with_qualification::template type<boost::shared_ptr<int>>, decltype(pipeline)>);

    SECTION("When a value is contained.")
    {
        boost::shared_ptr<int> source{new int{42}};

        SCOPED_EXP onValue.expect_call(42);
        decltype(auto) result = gimo::apply(with_qualification::cast(source), pipeline);
        STATIC_REQUIRE(std::same_as<std::string, decltype(result)>);
        CHECK("42" == result);
    }

    SECTION("When no value is contained.")
    {
        boost::shared_ptr<int> source{};

        SCOPED_EXP onNull.expect_call();
        decltype(auto) result = gimo::apply(with_qualification::cast(source), pipeline);
        STATIC_REQUIRE(std::same_as<std::string, decltype(result)>);
        CHECK("fallback" == result);
    }
}

TEST_CASE(
    "boost::shared_ptr<T> tests its value-state against its null.",
    "[ext][boost::shared_ptr]")
{
    using nullable = boost::shared_ptr<int>;

    CHECK(gimo::detail::has_value(nullable{new int{42}}));
    CHECK_FALSE(gimo::detail::has_value(nullable{}));
}
