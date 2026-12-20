//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "gimo.hpp"
#include "gimo_ext/StdOptional.hpp"

#include <catch2/catch_test_macros.hpp>

#include <optional>
#include <string>

// clang-format off
// Prevent number from getting decorated with '.
#if defined(__cpp_lib_optional) \
    && __cpp_lib_optional >= 202110L
// clang-format on

TEST_CASE(
    "std::optional::transform can be chained.",
    "[example][example::zero-cost-abstraction]")
{
    //! [std transform chain]
    std::optional<std::string> const result =
        std::optional{1337}
            .transform([](int const v) { return static_cast<float>(v); })
            .transform([](float const v) { return std::to_string(v); });
    //! [std transform chain]

    CHECK(std::to_string(1337.f) == result);
}
#endif

TEST_CASE(
    "gimo::and_map can be chained.",
    "[example][example::zero-cost-abstraction]")
{
    //! [gimo map chain]
    std::optional<std::string> const result =
        std::optional{1337} >>= gimo::and_map([](int const v) { return static_cast<float>(v); })
                              | gimo::and_map([](float const v) { return std::to_string(v); });
    //! [gimo map chain]

    CHECK(std::to_string(1337.f) == result);
}
