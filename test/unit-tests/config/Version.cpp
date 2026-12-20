//          Copyright Dominic (DNKpp) Koepke 2025-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "gimo/Version.hpp"

TEST_CASE(
    "gimo::version_major is an integral number.",
    "[config]")
{
    constexpr int version{gimo::version_major};
    STATIC_REQUIRE(0 <= version);
}

TEST_CASE(
    "gimo::version_minor is an integral number.",
    "[config]")
{
    constexpr int version{gimo::version_minor};
    STATIC_REQUIRE(0 <= version);
}

TEST_CASE(
    "gimo::version_patch is an integral number.",
    "[config]")
{
    constexpr int version{gimo::version_patch};
    STATIC_REQUIRE(0 <= version);
}

TEST_CASE(
    "Accumulated version is greater 0.",
    "[config]")
{
    constexpr int accumulatedVersion{gimo::version_major + gimo::version_minor + gimo::version_patch};
    STATIC_REQUIRE(0 < accumulatedVersion);
}
