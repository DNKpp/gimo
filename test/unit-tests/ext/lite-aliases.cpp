//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

// Uses the default configuration, in which the lite libraries may just be aliases for the std types.

// expected-lite only checks for the <expected> header, which exists but is empty, e.g. for clang-17 and -18 with libstdc++.
#include <version>
#ifndef __cpp_lib_expected
    #define nsel_CONFIG_SELECT_EXPECTED nsel_EXPECTED_NONSTD
#endif

#include <gimo.hpp>
#include <gimo_ext/expected-lite.hpp>
#include <gimo_ext/optional-lite.hpp>

#include <concepts>
#include <string>

TEST_CASE(
    "The optional-lite integration can be used, when nonstd::optional is just an alias for std::optional.",
    "[ext][optional-lite]")
{
    STATIC_REQUIRE(optional_USES_STD_OPTIONAL);
    STATIC_REQUIRE(std::same_as<std::optional<int>, nonstd::optional<int>>);

    STATIC_CHECK(gimo::nullable<nonstd::optional<int>>);
    STATIC_CHECK(gimo::rebindable_value_to<nonstd::optional<int>, std::string>);
}

// expected-lite only aliases std::expected, if that's available.
#if nsel_USES_STD_EXPECTED

TEST_CASE(
    "The expected-lite integration can be used, when nonstd::expected is just an alias for std::expected.",
    "[ext][expected-lite]")
{
    STATIC_REQUIRE(std::same_as<std::expected<int, std::string>, nonstd::expected<int, std::string>>);

    STATIC_CHECK(gimo::expected_like<nonstd::expected<int, std::string>>);
    STATIC_CHECK(gimo::rebindable_value_to<nonstd::expected<int, std::string>, float>);
    STATIC_CHECK(gimo::rebindable_error_to<nonstd::expected<int, std::string>, int>);
}

#endif
