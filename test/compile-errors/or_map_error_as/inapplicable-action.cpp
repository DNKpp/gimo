//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include <test_fakes.hpp>

#include <gimo.hpp>

/*
<begin-expected-compile-error>
The or_map_error_as algorithm requires an action invocable with the fallible's error\.
<end-expected-compile-error>
*/

void check()
{
    std::ignore = gimo::apply(
        gimo::testing::ExpectedFake<int, int>{42},
        gimo::or_map_error_as<gimo::testing::ExpectedFake>([] { return 42; }));
}
