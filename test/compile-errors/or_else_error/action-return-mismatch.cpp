//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include <test_fakes.hpp>

#include <gimo.hpp>

#include <string>

/*
<begin-expected-compile-error>
The or_else_error algorithm requires an action returning an observable with the same value-type\.
<end-expected-compile-error>
*/

void check()
{
    std::ignore = gimo::apply(
        gimo::testing::ExpectedFake<int>{42},
        gimo::or_else_error([](std::string const&) { return gimo::testing::NullableFake<float>{4.2f}; }));
}
