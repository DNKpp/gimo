//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "gimo.hpp"
#include "gimo_ext/StdOptional.hpp"

#include <optional>

/*
<begin-expected-compile-error>
The or_tap_error algorithm requires an expected-like input\. Use or_tap for plain nullables\.
<end-expected-compile-error>
*/

void check()
{
    std::ignore = gimo::apply(
        std::optional<int>{},
        gimo::or_tap_error([](auto const&) {}));
}
