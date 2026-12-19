//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "gimo.hpp"
#include "gimo_ext/StdOptional.hpp"

/*
<begin-expected-compile-error>
The and_then algorithm requires an action returning an unqualified nullable\.
<end-expected-compile-error>
*/

void check()
{
    static std::optional<int> result{};
    std::ignore = gimo::apply(
        std::optional{1337},
        gimo::and_then([](int) -> std::optional<int>& { return result; }));
}
