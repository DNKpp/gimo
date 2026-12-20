//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "gimo.hpp"

/*
<begin-expected-compile-error>
The value_or\(_else\) algorithm requires a nullable with a non-void value-type\.
<end-expected-compile-error>
*/

namespace
{
    struct VoidNullable
    {
        struct null_t
        {
            [[nodiscard]]
            friend constexpr bool operator==(VoidNullable const& /*nullable*/, null_t const /*tag*/) noexcept
            {
                return true;
            }
        };
    };
}

template <>
struct gimo::traits<VoidNullable>
{
    static constexpr VoidNullable::null_t null{};

    static constexpr void value(VoidNullable const& /*nullable*/) noexcept
    {
    }
};

void check()
{
    std::ignore = gimo::apply(
        VoidNullable{},
        gimo::value_or(42));
}
