//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "gimo.hpp"
#include "gimo_ext/StdOptional.hpp"

#include <optional>

/*
<begin-expected-compile-error>
A terminal algorithm must be the last step of a pipeline\.
<end-expected-compile-error>
*/

void check()
{
    std::ignore = gimo::apply(
        std::optional<int>{},
        gimo::value_or(42)
            | gimo::and_map([](int const v) { return v; }));
}
