//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "../test_commons.hpp"
#include "../test_fakes.hpp"

#include <gimo.hpp>
#include <gimo/concepts.hpp>
#include <gimo_ext/boost-system-error-code.hpp>

#include <boost/system/errc.hpp>
#include <boost/system/error_category.hpp>
#include <boost/system/system_category.hpp>

#include <concepts>
#include <functional>
#include <string>

TEST_CASE(
    "boost::system::error_code satisfies the gimo::status_like requirements.",
    "[ext][boost::system::error_code]")
{
    STATIC_CHECK(gimo::status_like<boost::system::error_code>);
    STATIC_CHECK(gimo::status_like<boost::system::error_code const>);
    STATIC_CHECK(gimo::status_like<boost::system::error_code&>);
    STATIC_CHECK(gimo::status_like<boost::system::error_code const&>);
    STATIC_CHECK(gimo::status_like<boost::system::error_code&&>);
    STATIC_CHECK(gimo::status_like<boost::system::error_code const&&>);

    STATIC_CHECK_FALSE(gimo::nullable<boost::system::error_code>);

    STATIC_CHECK(gimo::constructible_from_value<boost::system::error_code, void>);
    STATIC_CHECK_FALSE(gimo::constructible_from_value<boost::system::error_code, int>);
    STATIC_CHECK(gimo::constructible_from_error<boost::system::error_code, boost::system::error_code>);
    STATIC_CHECK_FALSE(gimo::constructible_from_error<boost::system::error_code, boost::system::errc::errc_t>);

    STATIC_CHECK_FALSE(gimo::rebindable_value_to<boost::system::error_code, int>);
    STATIC_CHECK_FALSE(gimo::rebindable_error_to<boost::system::error_code, int>);
}

TEST_CASE(
    "boost::system::error_code has a value, if it denotes success.",
    "[ext][boost::system::error_code]")
{
    CHECK(gimo::detail::has_value(boost::system::error_code{}));
    CHECK(gimo::detail::has_value(boost::system::error_code{0, boost::system::system_category()}));
    CHECK_FALSE(gimo::detail::has_value(boost::system::errc::make_error_code(boost::system::errc::io_error)));
}

namespace
{
    class lenient_category final
        : public boost::system::error_category
    {
    public:
        [[nodiscard]]
        char const* name() const noexcept override
        {
            return "lenient";
        }

        [[nodiscard]]
        std::string message(int const /*value*/) const override
        {
            return "message";
        }

        [[nodiscard]]
        bool failed(int const value) const noexcept override
        {
            return 100 <= value;
        }
    };
}

TEST_CASE(
    "boost::system::error_code respects the category's definition of success.",
    "[ext][boost::system::error_code]")
{
    lenient_category const category{};

    CHECK(gimo::detail::has_value(boost::system::error_code{99, category}));
    CHECK_FALSE(gimo::detail::has_value(boost::system::error_code{100, category}));
}

TEMPLATE_LIST_TEST_CASE(
    "boost::system::error_code can be processed by a pipeline.",
    "[ext][boost::system::error_code][algorithm]",
    gimo::testing::with_qualification_list)
{
    using with_qualification = TestType;
    using expected = gimo::testing::ExpectedFake<int, boost::system::error_code>;

    mimicpp::Mock<boost::system::error_code()> validate{};
    mimicpp::Mock<boost::system::error_code(boost::system::error_code const&)> recover{};
    mimicpp::Mock<void(boost::system::error_code const&)> onError{};
    auto const pipeline = gimo::and_then(std::ref(validate))
                        | gimo::or_else_error(std::ref(recover))
                        | gimo::or_tap_error(std::ref(onError))
                        | gimo::and_then([] { return expected{42}; });
    STATIC_REQUIRE(gimo::processable_by<typename with_qualification::template type<boost::system::error_code>, decltype(pipeline)>);

    auto const ioError = boost::system::errc::make_error_code(boost::system::errc::io_error);
    auto const timedOut = boost::system::errc::make_error_code(boost::system::errc::timed_out);

    SECTION("When all steps succeed, the value is yielded.")
    {
        boost::system::error_code source{};

        SCOPED_EXP validate.expect_call()
            and finally::returns(boost::system::error_code{});

        decltype(auto) result = gimo::apply(with_qualification::cast(source), pipeline);
        STATIC_REQUIRE(std::same_as<expected, decltype(result)>);
        REQUIRE(result.has_value());
        CHECK(42 == *result);
    }

    SECTION("When a step fails, its error is yielded.")
    {
        boost::system::error_code source{};

        mimicpp::ScopedSequence sequence{};
        sequence += validate.expect_call()
                and finally::returns(ioError);
        sequence += recover.expect_call(ioError)
                and finally::returns(timedOut);
        sequence += onError.expect_call(timedOut);

        decltype(auto) result = gimo::apply(with_qualification::cast(source), pipeline);
        REQUIRE(!result.has_value());
        CHECK(timedOut == result.error());
    }

    SECTION("When the input already holds an error, it can be recovered.")
    {
        boost::system::error_code source{ioError};

        SCOPED_EXP recover.expect_call(ioError)
            and finally::returns(boost::system::error_code{});

        decltype(auto) result = gimo::apply(with_qualification::cast(source), pipeline);
        REQUIRE(result.has_value());
        CHECK(42 == *result);
    }
}

TEST_CASE(
    "boost::system::error_code can be constructed from other fallibles.",
    "[ext][boost::system::error_code]")
{
    SECTION("When the input holds an error, that error is propagated.")
    {
        using source = gimo::testing::ExpectedFake<int, boost::system::error_code>;

        auto const error = boost::system::errc::make_error_code(boost::system::errc::io_error);
        auto const algorithm = gimo::and_then([](int const /*value*/) { return boost::system::error_code{}; });

        decltype(auto) result = gimo::apply(source::from_error(error), algorithm);
        STATIC_REQUIRE(std::same_as<boost::system::error_code, decltype(result)>);
        CHECK(error == result);
    }

    SECTION("When the input succeeded, success is propagated.")
    {
        using source = gimo::testing::ExpectedFake<void, std::string>;

        auto const algorithm = gimo::or_else_error([](std::string const& /*error*/) { return boost::system::errc::make_error_code(boost::system::errc::io_error); });

        decltype(auto) result = gimo::apply(source{}, algorithm);
        STATIC_REQUIRE(std::same_as<boost::system::error_code, decltype(result)>);
        CHECK(boost::system::error_code{} == result);
    }
}
