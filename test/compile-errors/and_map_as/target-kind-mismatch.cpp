//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include <test_fakes.hpp>

#include <gimo.hpp>

#include <functional>

/*
<begin-expected-compile-error>
The and_map_as algorithm requires a target, which is an observable of the same kind as the input \(nullable or fallible\)\.
<end-expected-compile-error>
*/

void check()
{
    std::ignore = gimo::apply(
        gimo::testing::ExpectedFake<int>{42},
        gimo::and_map_as<gimo::testing::NullableFake<int>>(std::identity{}));
}
