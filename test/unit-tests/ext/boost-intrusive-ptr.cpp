//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "../test_commons.hpp"

#include <gimo.hpp>
#include <gimo/concepts.hpp>
#include <gimo_ext/boost-intrusive-ptr.hpp>

#include <boost/smart_ptr/intrusive_ref_counter.hpp>

#include <concepts>
#include <functional>
#include <string>
#include <utility>

namespace
{
    template <typename T>
    struct counted
        : public boost::intrusive_ref_counter<counted<T>>
    {
        T value{};

        [[nodiscard]]
        explicit counted(T v)
            : value{std::move(v)}
        {
        }
    };

    using counted_int = counted<int>;
    using counted_string = counted<std::string>;
}

TEMPLATE_TEST_CASE(
    "boost::intrusive_ptr<T> satisfies the gimo::nullable requirements.",
    "[ext][boost::intrusive_ptr]",
    boost::intrusive_ptr<counted_int>,
    boost::intrusive_ptr<counted_int const>)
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
    STATIC_CHECK_FALSE(gimo::rebindable_value_to<TestType, counted_string>);
}

TEST_CASE(
    "The value of boost::intrusive_ptr<T> is read with the value-category of the pointer.",
    "[ext][boost::intrusive_ptr]")
{
    using gimo::detail::value_result_t;

    STATIC_CHECK(std::same_as<counted_int&, value_result_t<boost::intrusive_ptr<counted_int>&>>);
    STATIC_CHECK(std::same_as<counted_int&, value_result_t<boost::intrusive_ptr<counted_int> const&>>);
    STATIC_CHECK(std::same_as<counted_int&, value_result_t<boost::intrusive_ptr<counted_int>&&>>);
    STATIC_CHECK(std::same_as<counted_int const&, value_result_t<boost::intrusive_ptr<counted_int const>&&>>);
}

TEMPLATE_TEST_CASE(
    "boost::intrusive_ptr to arrays is not supported.",
    "[ext][boost::intrusive_ptr]",
    boost::intrusive_ptr<counted_int[]>,
    boost::intrusive_ptr<counted_int[3]>)
{
    STATIC_CHECK_FALSE(gimo::nullable<TestType>);
}

TEMPLATE_LIST_TEST_CASE(
    "boost::intrusive_ptr can be processed by a pipeline.",
    "[ext][boost::intrusive_ptr][algorithm]",
    gimo::testing::with_qualification_list)
{
    using with_qualification = TestType;
    using source_ptr = boost::intrusive_ptr<counted_int>;
    using string_ptr = boost::intrusive_ptr<counted_string>;

    mimicpp::Mock<void(counted_int const&)> onValue{};
    mimicpp::Mock<void()> onNull{};
    auto const pipeline = gimo::and_tap(std::ref(onValue))
                        | gimo::or_tap(std::ref(onNull))
                        | gimo::and_then([](counted_int const& source) { return string_ptr{new counted_string{std::to_string(source.value)}}; })
                        | gimo::or_else([] { return string_ptr{new counted_string{"fallback"}}; })
                        | gimo::value_or(counted_string{""});
    STATIC_REQUIRE(gimo::processable_by<typename with_qualification::template type<source_ptr>, decltype(pipeline)>);

    SECTION("When a value is contained.")
    {
        source_ptr source{new counted_int{42}};

        SCOPED_EXP onValue.expect_call(matches::instance(*source));
        decltype(auto) result = gimo::apply(with_qualification::cast(source), pipeline);
        STATIC_REQUIRE(std::same_as<counted_string, decltype(result)>);
        CHECK("42" == result.value);
    }

    SECTION("When no value is contained.")
    {
        source_ptr source{};

        SCOPED_EXP onNull.expect_call();
        decltype(auto) result = gimo::apply(with_qualification::cast(source), pipeline);
        STATIC_REQUIRE(std::same_as<counted_string, decltype(result)>);
        CHECK("fallback" == result.value);
    }
}

TEST_CASE(
    "boost::intrusive_ptr<T> tests its value-state against its null.",
    "[ext][boost::intrusive_ptr]")
{
    using nullable = boost::intrusive_ptr<counted_int>;

    CHECK(gimo::detail::has_value(nullable{new counted_int{42}}));
    CHECK_FALSE(gimo::detail::has_value(nullable{}));
}
