//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include <test_fakes.hpp>

#include <gimo.hpp>

/*
<begin-expected-compile-error>
The or_tap_error algorithm requires an action invocable with the fallible's error, as read from a const lvalue\.
<end-expected-compile-error>
*/

void check()
{
    std::ignore = gimo::apply(
        gimo::testing::ExpectedFake<int>{42},
        gimo::or_tap_error([] {}));
}
