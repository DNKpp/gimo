//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "gimo.hpp"
#include "gimo_ext/RawPointer.hpp"
#include "gimo_ext/StdOptional.hpp"

/*
<begin-expected-compile-error>
The or_else algorithm requires the returned nullable to be constructible from the input's value\.
<end-expected-compile-error>
*/

void check()
{
    // `int*` has the same value-type as `std::optional<int>`, but can not be constructed from an `int`.
    static int fallback{42};
    std::ignore = gimo::apply(
        std::optional{1337},
        gimo::or_else([] { return &fallback; }));
}
