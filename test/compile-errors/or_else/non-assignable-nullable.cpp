//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "gimo.hpp"
#include "gimo_ext/StdOptional.hpp"

/*
<begin-expected-compile-error>
The or_else algorithm requires a forwardable nullable\.
<end-expected-compile-error>
*/

namespace
{
    struct NonAssignable
    {
        NonAssignable(NonAssignable&&) = default;
        NonAssignable& operator=(NonAssignable&&) = delete;
    };
}

static_assert(gimo::nullable<std::optional<NonAssignable>>);

void check()
{
    std::ignore = gimo::apply(
        std::optional<NonAssignable>{},
        gimo::or_else([] {}));
}
