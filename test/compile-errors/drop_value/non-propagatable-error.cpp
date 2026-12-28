//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include <test_fakes.hpp>

#include <gimo.hpp>

#include <memory>

/*
<begin-expected-compile-error>
The drop_value algorithm requires the input's error to be propagatable to the rebound fallible\.
<end-expected-compile-error>
*/

void check()
{
    gimo::testing::ExpectedFake<int, std::unique_ptr<int>> const input{42};
    std::ignore = gimo::apply(
        input,
        gimo::drop_value());
}
