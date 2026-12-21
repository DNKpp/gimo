//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "../test_commons.hpp"

#include <gimo.hpp>
#include <gimo/concepts.hpp>
#include <gimo_ext/boost-outcome-result.hpp>

#include <concepts>
#include <cstddef>
#include <exception>
#include <functional>
#include <stdexcept>
#include <string>
#include <system_error>

#include <boost/outcome/boost_result.hpp>
#include <boost/outcome/std_result.hpp>

namespace
{
    namespace out = BOOST_OUTCOME_V2_NAMESPACE;
}

TEST_CASE(
    "boost::outcome_v2::result satisfies the gimo::expected_like requirements.",
    "[ext][boost::outcome_v2::result]")
{
    using expected = out::std_result<int, std::string>;

    STATIC_CHECK(gimo::expected_like<expected>);
    STATIC_CHECK(gimo::expected_like<expected const>);
    STATIC_CHECK(gimo::expected_like<expected&>);
    STATIC_CHECK(gimo::expected_like<expected const&>);
    STATIC_CHECK(gimo::expected_like<expected&&>);
    STATIC_CHECK(gimo::expected_like<expected const&&>);

    STATIC_CHECK_FALSE(gimo::nullable<expected>);

    STATIC_CHECK(gimo::constructible_from_error<expected, std::string>);
    STATIC_CHECK(gimo::rebindable_value_to<expected, float>);
    STATIC_CHECK(gimo::rebindable_error_to<expected, std::runtime_error>);
    // std::size_t can not be rethrown as an exception_ptr, which would change the policy category.
    STATIC_CHECK_FALSE(gimo::rebindable_error_to<expected, std::size_t>);
    // Boost.Outcome does not support results with the same value- and error-type.
    STATIC_CHECK_FALSE(gimo::rebindable_error_to<expected, int>);

    STATIC_CHECK(gimo::constructible_from_value<expected, int>);
    STATIC_CHECK_FALSE(gimo::constructible_from_value<expected, void>);
}

TEST_CASE(
    "Rebinding a boost::outcome_v2::result never changes its policy category.",
    "[ext][boost::outcome_v2::result]")
{
    SECTION("When the policy throws error-codes, the new error must be an error-code.")
    {
        using expected = out::std_result<int>;

        STATIC_CHECK(std::same_as<out::std_result<float>, gimo::rebind_value_t<expected, float>>);
        STATIC_CHECK(std::same_as<out::boost_result<int>, gimo::rebind_error_t<expected, boost::system::error_code>>);
        STATIC_CHECK_FALSE(gimo::rebindable_error_to<expected, std::string>);
    }

    SECTION("When the policy rethrows exception-ptrs, the new error must be an exception-ptr.")
    {
        using expected = out::std_result<int, std::exception_ptr>;

        STATIC_CHECK(std::same_as<out::std_result<float, std::exception_ptr>, gimo::rebind_value_t<expected, float>>);
        STATIC_CHECK_FALSE(gimo::rebindable_error_to<expected, std::size_t>);
    }

    SECTION("When the policy throws bad_result_access_with, the error is exchanged.")
    {
        using expected = out::std_checked<int, std::string>;

        STATIC_CHECK(std::same_as<out::std_checked<float, std::string>, gimo::rebind_value_t<expected, float>>);
        STATIC_CHECK(std::same_as<out::std_checked<int, std::size_t>, gimo::rebind_error_t<expected, std::size_t>>);
    }

    SECTION("When the policy fails to compile observers, it is kept.")
    {
        using expected = out::std_result<int, std::size_t>;

        STATIC_CHECK(std::same_as<out::std_result<float, std::size_t>, gimo::rebind_value_t<expected, float>>);
        STATIC_CHECK(
            std::same_as<
                out::basic_result<int, std::error_code, out::policy::fail_to_compile_observers>,
                gimo::rebind_error_t<expected, std::error_code>>);
    }

    SECTION("When the policy is all_narrow, it is kept.")
    {
        using expected = out::std_unchecked<int>;

        STATIC_CHECK(std::same_as<out::std_unchecked<float>, gimo::rebind_value_t<expected, float>>);
        STATIC_CHECK(std::same_as<out::std_unchecked<int, std::string>, gimo::rebind_error_t<expected, std::string>>);
    }

    SECTION("When the policy is terminate, it is kept.")
    {
        using expected = out::basic_result<int, std::string, out::policy::terminate>;

        STATIC_CHECK(std::same_as<out::basic_result<float, std::string, out::policy::terminate>, gimo::rebind_value_t<expected, float>>);
        STATIC_CHECK(std::same_as<out::basic_result<int, std::size_t, out::policy::terminate>, gimo::rebind_error_t<expected, std::size_t>>);
    }
}

namespace
{
    struct custom_policy
        : out::policy::base
    {
    };
}

TEST_CASE(
    "boost::outcome_v2::result with an unknown policy is not rebindable.",
    "[ext][boost::outcome_v2::result]")
{
    using expected = out::basic_result<int, std::string, custom_policy>;

    STATIC_CHECK(gimo::expected_like<expected>);
    STATIC_CHECK_FALSE(gimo::rebindable_value_to<expected, float>);
    STATIC_CHECK_FALSE(gimo::rebindable_error_to<expected, std::size_t>);
}

TEMPLATE_LIST_TEST_CASE(
    "boost::outcome_v2::result can be processed by a pipeline.",
    "[ext][boost::outcome_v2::result][algorithm]",
    gimo::testing::with_qualification_list)
{
    using with_qualification = TestType;
    using expected = out::std_result<int, std::string>;

    mimicpp::Mock<void(int)> onValue{};
    mimicpp::Mock<void(std::string const&)> onError{};
    auto const pipeline = gimo::and_tap(std::ref(onValue))
                        | gimo::or_tap_error(std::ref(onError))
                        | gimo::and_map([](int const value) { return 2 * value; })
                        | gimo::and_then([](int const value) {
                              return value < 0
                                       ? expected{out::failure(std::string{"Negative."})}
                                       : expected{value};
                          })
                        | gimo::or_map_error([](std::string const& error) { return std::runtime_error{error}; });
    STATIC_REQUIRE(gimo::processable_by<typename with_qualification::template type<expected>, decltype(pipeline)>);

    SECTION("When all steps succeed, the value is yielded.")
    {
        expected source{21};

        SCOPED_EXP onValue.expect_call(21);
        decltype(auto) result = gimo::apply(with_qualification::cast(source), pipeline);
        STATIC_REQUIRE(std::same_as<out::std_result<int, std::runtime_error>, decltype(result)>);
        REQUIRE(result.has_value());
        CHECK(42 == result.assume_value());
    }

    SECTION("When a step fails, its error is yielded.")
    {
        expected source{-1};

        SCOPED_EXP onValue.expect_call(-1);
        decltype(auto) result = gimo::apply(with_qualification::cast(source), pipeline);
        REQUIRE(!result.has_value());
        CHECK(std::string{"Negative."} == result.assume_error().what());
    }

    SECTION("When the input already holds an error, it is propagated.")
    {
        expected source{out::failure(std::string{"An error."})};

        SCOPED_EXP onError.expect_call("An error.");
        decltype(auto) result = gimo::apply(with_qualification::cast(source), pipeline);
        REQUIRE(!result.has_value());
        CHECK(std::string{"An error."} == result.assume_error().what());
    }
}

TEST_CASE(
    "boost::outcome_v2::result with void value-type satisfies the gimo::status_like requirements.",
    "[ext][boost::outcome_v2::result]")
{
    using expected = out::std_result<void, std::string>;

    STATIC_CHECK(gimo::status_like<expected>);
    STATIC_CHECK(gimo::status_like<expected const&>);
    STATIC_CHECK(gimo::constructible_from_value<expected, void>);
    STATIC_CHECK_FALSE(gimo::constructible_from_value<expected, int>);
}

TEMPLATE_LIST_TEST_CASE(
    "boost::outcome_v2::result with void value-type can be processed by a pipeline.",
    "[ext][boost::outcome_v2::result][algorithm]",
    gimo::testing::with_qualification_list)
{
    using with_qualification = TestType;
    using expected = out::std_result<void, std::string>;

    mimicpp::Mock<void()> observer{};
    mimicpp::Mock<expected()> validate{};
    auto const pipeline = gimo::and_tap(std::ref(observer))
                        | gimo::and_then(std::ref(validate))
                        | gimo::or_map_error([](std::string const& error) { return std::runtime_error{error}; })
                        | gimo::and_map([] { return 1337; });
    STATIC_REQUIRE(gimo::processable_by<typename with_qualification::template type<expected>, decltype(pipeline)>);

    SECTION("When all steps succeed, the value is yielded.")
    {
        expected source{out::success()};

        mimicpp::ScopedSequence sequence{};
        sequence += observer.expect_call();
        sequence += validate.expect_call()
                and finally::returns(out::success());

        decltype(auto) result = gimo::apply(with_qualification::cast(source), pipeline);
        STATIC_REQUIRE(std::same_as<out::std_result<int, std::runtime_error>, decltype(result)>);
        REQUIRE(result.has_value());
        CHECK(1337 == result.assume_value());
    }

    SECTION("When a step fails, its error is yielded.")
    {
        expected source{out::success()};

        SCOPED_EXP observer.expect_call();
        SCOPED_EXP validate.expect_call()
            and finally::returns(out::failure(std::string{"Invalid."}));

        decltype(auto) result = gimo::apply(with_qualification::cast(source), pipeline);
        REQUIRE(!result.has_value());
        CHECK(std::string{"Invalid."} == result.assume_error().what());
    }

    SECTION("When the input already holds an error, no action is invoked.")
    {
        expected source{out::failure(std::string{"An error."})};

        decltype(auto) result = gimo::apply(with_qualification::cast(source), pipeline);
        REQUIRE(!result.has_value());
        CHECK(std::string{"An error."} == result.assume_error().what());
    }
}

TEST_CASE(
    "boost::outcome_v2::result provides readable values, errors and value-states.",
    "[ext][boost::outcome_v2::result]")
{
    using expected = out::std_result<int, std::string>;
    using void_expected = out::std_result<void, std::string>;

    STATIC_CHECK(gimo::readable_value<expected>);
    STATIC_CHECK(gimo::readable_value<expected const>);
    STATIC_CHECK(gimo::readable_value<expected&>);
    STATIC_CHECK(gimo::readable_value<expected const&>);
    STATIC_CHECK(gimo::readable_value<expected&&>);
    STATIC_CHECK(gimo::readable_value<expected const&&>);
    STATIC_CHECK(gimo::readable_error<expected>);
    STATIC_CHECK(gimo::readable_error<expected const>);
    STATIC_CHECK(gimo::readable_error<expected&>);
    STATIC_CHECK(gimo::readable_error<expected const&>);
    STATIC_CHECK(gimo::readable_error<expected&&>);
    STATIC_CHECK(gimo::readable_error<expected const&&>);

    STATIC_CHECK_FALSE(gimo::readable_value<void_expected>);
    STATIC_CHECK(gimo::readable_error<void_expected>);

    CHECK(gimo::detail::has_value(expected{42}));
    CHECK_FALSE(gimo::detail::has_value(expected{out::failure(std::string{"error"})}));
    CHECK(gimo::detail::has_value(void_expected{out::success()}));
    CHECK_FALSE(gimo::detail::has_value(void_expected{out::failure(std::string{"error"})}));
}
