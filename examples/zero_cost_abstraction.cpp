//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include <gimo.hpp>
#include <gimo_ext/std-optional.hpp>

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
    // --8<-- [start:std-transform-chain]
    std::optional<std::string> const result =
        std::optional{1337}
            .transform([](int const v) { return static_cast<float>(v); })
            .transform([](float const v) { return std::to_string(v); });
    // --8<-- [end:std-transform-chain]

    CHECK(std::to_string(1337.f) == result);
}
#endif

TEST_CASE(
    "gimo::and_map can be chained.",
    "[example][example::zero-cost-abstraction]")
{
    // --8<-- [start:gimo-map-chain]
    std::optional<std::string> const result =
        std::optional{1337} >>= gimo::and_map([](int const v) { return static_cast<float>(v); })
                              | gimo::and_map([](float const v) { return std::to_string(v); });
    // --8<-- [end:gimo-map-chain]

    CHECK(std::to_string(1337.f) == result);
}

namespace
{
    std::optional<std::string> std_equivalent()
    {
        // --8<-- [start:std-equivalent]
        std::optional const opt{1337};

        std::optional<float> intermediate{};
        if (opt)
        {
            intermediate = static_cast<float>(*opt);
        }

        std::optional<std::string> result{};
        if (intermediate) // The outcome is already known here.
        {
            result = std::to_string(*intermediate);
        }

        return result;
        // --8<-- [end:std-equivalent]
    }

    std::optional<std::string> gimo_equivalent()
    {
        // --8<-- [start:gimo-equivalent]
        std::optional const opt{1337};

        if (opt)
        {
            auto const intermediate = static_cast<float>(*opt);
            return std::to_string(intermediate);
        }

        return std::nullopt;
        // --8<-- [end:gimo-equivalent]
    }
}

TEST_CASE(
    "The branching structures yield the same result as the chains.",
    "[example][example::zero-cost-abstraction]")
{
    CHECK(std::to_string(1337.f) == std_equivalent());
    CHECK(std::to_string(1337.f) == gimo_equivalent());
}
