//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "gimo.hpp"
#include "gimo_ext/RawPointer.hpp"
#include "gimo_ext/StdOptional.hpp"

#include <catch2/catch_test_macros.hpp>

#include <array>
#include <optional>
#include <string>

namespace
{
    struct User
    {
        int id;
        std::optional<int> age;
    };

    [[nodiscard]]
    User const* find_user(int const id)
    {
        static constexpr std::array users{
            User{.id = 1,           .age = 36},
            User{.id = 2, .age = std::nullopt}
        };

        for (User const& user : users)
        {
            if (user.id == id)
            {
                return &user;
            }
        }

        return nullptr;
    }

    //! [introduction]
    std::string describe_age(int const id)
    {
        return find_user(id) >>= gimo::and_then(&User::age)
                               | gimo::and_map([](int const age) { return std::to_string(age) + " years"; })
                               | gimo::value_or_else([] { return std::string{"unknown"}; });
    }

    //! [introduction]
}

TEST_CASE(
    "Different nullables can be used in a single pipeline.",
    "[example][example::introduction]")
{
    CHECK("36 years" == describe_age(1));
    CHECK("unknown" == describe_age(2));
    CHECK("unknown" == describe_age(3));
}
