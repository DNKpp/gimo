//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "gimo.hpp"
#include "gimo_ext/StdOptional.hpp"

/*
<begin-expected-compile-error>
The or_else algorithm requires an action returning a nullable with the same value-type\.
<end-expected-compile-error>
*/

void check()
{
    std::optional<int> opt{1337};
    std::ignore = gimo::apply(
        opt,
        gimo::or_else([] { return std::optional<float>{}; }));
}
