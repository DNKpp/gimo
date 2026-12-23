//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "../test_commons.hpp"
#include "../test_fakes.hpp"

#include <gimo.hpp>
#include <gimo/concepts.hpp>
#include <gimo_ext/std-exception-ptr.hpp>

#include <concepts>
#include <exception>
#include <functional>
#include <stdexcept>
#include <string>

TEST_CASE(
    "std::exception_ptr satisfies the gimo::status_like requirements.",
    "[ext][std::exception_ptr]")
{
    STATIC_CHECK(gimo::status_like<std::exception_ptr>);
    STATIC_CHECK(gimo::status_like<std::exception_ptr const>);
    STATIC_CHECK(gimo::status_like<std::exception_ptr&>);
    STATIC_CHECK(gimo::status_like<std::exception_ptr const&>);
    STATIC_CHECK(gimo::status_like<std::exception_ptr&&>);
    STATIC_CHECK(gimo::status_like<std::exception_ptr const&&>);

    STATIC_CHECK_FALSE(gimo::nullable<std::exception_ptr>);

    STATIC_CHECK(gimo::constructible_from_value<std::exception_ptr, void>);
    STATIC_CHECK_FALSE(gimo::constructible_from_value<std::exception_ptr, int>);
    STATIC_CHECK(gimo::constructible_from_error<std::exception_ptr, std::exception_ptr>);
    STATIC_CHECK_FALSE(gimo::constructible_from_error<std::exception_ptr, std::runtime_error>);

    STATIC_CHECK_FALSE(gimo::rebindable_value_to<std::exception_ptr, int>);
    STATIC_CHECK_FALSE(gimo::rebindable_error_to<std::exception_ptr, int>);
}

TEST_CASE(
    "The error of std::exception_ptr is read by reference and is only mutable for rvalues.",
    "[ext][std::exception_ptr]")
{
    using gimo::detail::error_result_t;

    STATIC_CHECK(std::same_as<std::exception_ptr const&, error_result_t<std::exception_ptr&>>);
    STATIC_CHECK(std::same_as<std::exception_ptr const&, error_result_t<std::exception_ptr const&>>);
    STATIC_CHECK(std::same_as<std::exception_ptr&&, error_result_t<std::exception_ptr&&>>);
    STATIC_CHECK(std::same_as<std::exception_ptr const&, error_result_t<std::exception_ptr const&&>>);
}

TEST_CASE(
    "std::exception_ptr has a value, if it is null.",
    "[ext][std::exception_ptr]")
{
    CHECK(gimo::detail::has_value(std::exception_ptr{}));
    CHECK_FALSE(gimo::detail::has_value(std::make_exception_ptr(42)));
}

TEMPLATE_LIST_TEST_CASE(
    "std::exception_ptr can be processed by a pipeline.",
    "[ext][std::exception_ptr]",
    gimo::testing::with_qualification_list)
{
    using with_qualification = TestType;
    using expected = gimo::testing::ExpectedFake<int, std::exception_ptr>;

    mimicpp::Mock<std::exception_ptr()> validate{};
    mimicpp::Mock<std::exception_ptr(std::exception_ptr const&)> recover{};
    mimicpp::Mock<void(std::exception_ptr const&)> onError{};
    auto const pipeline = gimo::and_then(std::ref(validate))
                        | gimo::or_else_error(std::ref(recover))
                        | gimo::or_tap_error(std::ref(onError))
                        | gimo::and_then([] { return expected{42}; });
    STATIC_REQUIRE(gimo::processable_by<typename with_qualification::template type<std::exception_ptr>, decltype(pipeline)>);

    auto const first = std::make_exception_ptr(std::runtime_error{"first"});
    auto const second = std::make_exception_ptr(std::runtime_error{"second"});

    SECTION("When all steps succeed, the value is yielded.")
    {
        std::exception_ptr source{};

        SCOPED_EXP validate.expect_call()
            and finally::returns(std::exception_ptr{});

        decltype(auto) result = gimo::apply(with_qualification::cast(source), pipeline);
        STATIC_REQUIRE(std::same_as<expected, decltype(result)>);
        REQUIRE(result.has_value());
        CHECK(42 == *result);
    }

    SECTION("When a step fails, its error is yielded.")
    {
        std::exception_ptr source{};

        mimicpp::ScopedSequence sequence{};
        sequence += validate.expect_call()
                and finally::returns(first);
        sequence += recover.expect_call(first)
                and finally::returns(second);
        sequence += onError.expect_call(second);

        decltype(auto) result = gimo::apply(with_qualification::cast(source), pipeline);
        REQUIRE(!result.has_value());
        CHECK(second == result.error());
    }

    SECTION("When the input already holds an error, it can be recovered.")
    {
        std::exception_ptr source{first};

        SCOPED_EXP recover.expect_call(first)
            and finally::returns(std::exception_ptr{});

        decltype(auto) result = gimo::apply(with_qualification::cast(source), pipeline);
        REQUIRE(result.has_value());
        CHECK(42 == *result);
    }
}

TEST_CASE(
    "The actual exception of a std::exception_ptr can be handled by an action.",
    "[ext][std::exception_ptr]")
{
    using status = gimo::testing::ExpectedFake<void, std::string>;

    auto const toMessage = gimo::or_else_error([](std::exception_ptr const& error) {
        try
        {
            std::rethrow_exception(error);
        }
        catch (std::exception const& e)
        {
            return status::from_error(e.what());
        }
        catch (...)
        {
            return status::from_error("Unknown exception.");
        }
    });

    CHECK(status{} == gimo::apply(std::exception_ptr{}, toMessage));
    CHECK(status::from_error("An error.") == gimo::apply(std::make_exception_ptr(std::runtime_error{"An error."}), toMessage));
    CHECK(status::from_error("Unknown exception.") == gimo::apply(std::make_exception_ptr(42), toMessage));
}

TEST_CASE(
    "std::exception_ptr can be constructed from other fallibles.",
    "[ext][std::exception_ptr]")
{
    SECTION("When the input holds an error, that error is propagated.")
    {
        using source = gimo::testing::ExpectedFake<int, std::exception_ptr>;

        auto const error = std::make_exception_ptr(42);
        auto const algorithm = gimo::and_then([](int const /*value*/) { return std::exception_ptr{}; });

        decltype(auto) result = gimo::apply(source::from_error(error), algorithm);
        STATIC_REQUIRE(std::same_as<std::exception_ptr, decltype(result)>);
        CHECK(error == result);
    }

    SECTION("When the input succeeded, success is propagated.")
    {
        using source = gimo::testing::ExpectedFake<void, std::string>;

        auto const algorithm = gimo::or_else_error([](std::string const& /*error*/) { return std::make_exception_ptr(42); });

        decltype(auto) result = gimo::apply(source{}, algorithm);
        STATIC_REQUIRE(std::same_as<std::exception_ptr, decltype(result)>);
        CHECK(std::exception_ptr{} == result);
    }
}
