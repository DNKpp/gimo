//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include <gimo.hpp>
#include <gimo_ext/std-default-sentinel.hpp>
#include <gimo_ext/std-optional.hpp>

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <iterator>
#include <ranges>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace
{
    //! [counted helper]
    // Provides the elements via iterators, which know their own end.
    template <std::ranges::sized_range Range>
    [[nodiscard]]
    constexpr auto counted(Range& range)
    {
        return std::ranges::subrange{
            std::counted_iterator{std::ranges::begin(range), std::ranges::ssize(range)},
            std::default_sentinel
        };
    }

    //! [counted helper]

    struct User
    {
        int id{};
        std::string name{};
    };
}

TEST_CASE(
    "The result of a range algorithm can directly be processed by a pipeline.",
    "[example][example::find]")
{
    //! [find element]
    std::vector<User> const users{
        {.id = 1, .name = "Alice"},
        {.id = 2,   .name = "Bob"},
    };

    auto const nameOf = [&](int const id) {
        return std::ranges::find(counted(users), id, &User::id) //
           >>= gimo::and_then([](User const& user) { return std::optional<std::string_view>{user.name}; })
             | gimo::value_or(std::string_view{"unknown"});
    };

    CHECK("Bob" == nameOf(2));
    CHECK("unknown" == nameOf(3));
    //! [find element]
}

TEST_CASE(
    "The found element can be modified in-place.",
    "[example][example::find]")
{
    //! [modify element]
    std::vector<User> users{
        {.id = 1, .name = "Alice"},
        {.id = 2,   .name = "Bob"},
    };

    auto const rename = [&](int const id, std::string const& name) {
        return std::ranges::find(counted(users), id, &User::id) //
           >>= gimo::and_then([&](User& user) { return std::optional{std::exchange(user.name, name)}; });
    };

    CHECK("Bob" == rename(2, "Charlie"));
    CHECK("Charlie" == users[1].name);
    CHECK(std::nullopt == rename(3, "Dave"));
    //! [modify element]
}
