//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include <gimo.hpp>
#include <gimo_ext/raw-pointer.hpp>
#include <gimo_ext/std-optional.hpp>

#include <catch2/catch_test_macros.hpp>

#include <optional>
#include <string>
#include <string_view>

namespace
{
    struct User
    {
        std::string name{};
    };
}

TEST_CASE(
    "and_map_as stores the transformed value in an observable of the specified template.",
    "[example][example::and_map_as]")
{
    //! [map into template]
    auto const pipeline = gimo::and_map_as<std::optional>(&User::name);

    User const user{.name = "Alice"};
    std::optional<std::string> const result = gimo::apply(&user, pipeline);
    CHECK("Alice" == result);

    User const* const nobody{nullptr};
    std::optional<std::string> const empty = gimo::apply(nobody, pipeline);
    CHECK(std::nullopt == empty);
    //! [map into template]
}

TEST_CASE(
    "and_map_as constructs the value of the specified type from the action's result.",
    "[example][example::and_map_as]")
{
    //! [map into type]
    User const user{.name = "Alice"};

    // The view refers to the name of the user, thus no string is copied.
    std::optional<std::string_view> const result = gimo::apply(
        &user,
        gimo::and_map_as<std::optional<std::string_view>>(&User::name));

    CHECK("Alice" == result);
    CHECK(user.name.data() == result->data());
    //! [map into type]
}
