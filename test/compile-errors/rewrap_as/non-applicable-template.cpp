//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include <test_fakes.hpp>

#include <gimo.hpp>

#include <utility>

/*
<begin-expected-compile-error>
The rewrap_as algorithm requires a target template, which accepts the input's value-type \(and its error-type, if it's a fallible\)\.
<end-expected-compile-error>
*/

void check()
{
    std::ignore = gimo::apply(
        gimo::testing::NullableFake<int>{42},
        gimo::rewrap_as<std::pair>());
}
