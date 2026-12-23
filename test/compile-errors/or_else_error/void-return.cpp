//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "TestCommons.hpp"
#include "gimo.hpp"

#include <string>

/*
<begin-expected-compile-error>
The or_else_error algorithm requires an action returning an observable\. Use or_tap_error for side effects\.
<end-expected-compile-error>
*/

void check()
{
    std::ignore = gimo::apply(
        gimo::testing::ExpectedFake<int>{42},
        gimo::or_else_error([](std::string const&) {}));
}
