//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "gimo.hpp"
#include "gimo_ext/StdOptional.hpp"

/*
<begin-expected-compile-error>
The and_then algorithm requires an action returning a nullable, which is constructible from null\.
<end-expected-compile-error>
*/

namespace
{
    struct NonNullConstructible
    {
        struct null_t
        {
            friend constexpr bool operator==(NonNullConstructible const& /*nullable*/, null_t const /*tag*/) noexcept
            {
                return true;
            }
        };

        int value;

        constexpr int const& operator*() const noexcept
        {
            return value;
        }
    };
}

template <>
struct gimo::traits<NonNullConstructible>
{
    static constexpr NonNullConstructible::null_t null{};
};

void check()
{
    std::ignore = gimo::apply(
        std::optional{1337},
        gimo::and_then([](int const v) { return NonNullConstructible{v}; }));
}
