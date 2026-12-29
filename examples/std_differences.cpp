//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include <gimo.hpp>
#include <gimo_ext/raw-pointer.hpp>
#include <gimo_ext/std-optional.hpp>

#include <catch2/catch_test_macros.hpp>

#include <concepts>
#include <optional>
#include <string>

TEST_CASE(
    "std::optional::value_or silently converts the alternative.",
    "[example][example::std-differences]")
{
    // --8<-- [start:std-conversion]
    std::optional<int> const empty{};
    int const result = empty.value_or(1.5);

    CHECK(1 == result); // silently truncated
    // --8<-- [end:std-conversion]
}

TEST_CASE(
    "gimo::value_or requires exactly the value-type.",
    "[example][example::std-differences]")
{
    // --8<-- [start:gimo-conversion]
    std::optional<std::string> const empty{};

    // gimo::value_or("unknown") would be rejected, as it's not a std::string.
    std::string const result = gimo::apply(
        empty,
        gimo::value_or(std::string{"unknown"}));
    // --8<-- [end:gimo-conversion]

    CHECK("unknown" == result);
    STATIC_CHECK(!std::invocable<decltype(gimo::value_or("unknown")), std::optional<std::string> const&>);
    STATIC_CHECK(!std::invocable<decltype(gimo::value_or(1.5)), std::optional<int> const&>);
}

TEST_CASE(
    "gimo::and_map_as converts explicitly.",
    "[example][example::std-differences]")
{
    // --8<-- [start:explicit-conversion]
    std::optional<std::string> const result = gimo::apply(
        std::optional{42},
        gimo::and_map_as<std::optional<std::string>>(
            [](int const value) { return 42 == value ? "answer" : "other"; }));
    // --8<-- [end:explicit-conversion]

    CHECK("answer" == result);
}

namespace
{
    struct User
    {
        std::string name{};
    };
}

TEST_CASE(
    "gimo::and_map always yields an owning observable.",
    "[example][example::std-differences]")
{
    // --8<-- [start:ownership]
    std::optional const user{User{.name = "Alice"}};

    // The member is accessed by reference, but the result contains a copy of it.
    std::optional<std::string> const name = gimo::apply(
        user,
        gimo::and_map(&User::name));
    // --8<-- [end:ownership]

    CHECK("Alice" == name);
    STATIC_CHECK(std::same_as<std::optional<std::string>, decltype(gimo::apply(user, gimo::and_map(&User::name)))>);
}

TEST_CASE(
    "gimo::and_then may be used to refer to a value.",
    "[example][example::std-differences]")
{
    // --8<-- [start:reference]
    User const user{.name = "Alice"};

    std::string const* const name = gimo::apply(
        &user,
        gimo::and_then([](User const& value) { return &value.name; }));
    // --8<-- [end:reference]

    CHECK(&user.name == name);
}

TEST_CASE(
    "gimo::or_else may yield a different observable.",
    "[example][example::std-differences]")
{
    // --8<-- [start:or-else]
    int const* const cached{nullptr};

    std::optional<int> const result = gimo::apply(
        cached,
        gimo::or_else([] { return std::optional{42}; }));
    // --8<-- [end:or-else]

    CHECK(42 == result);
}
