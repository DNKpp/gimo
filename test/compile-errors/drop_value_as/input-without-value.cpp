//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include <test_fakes.hpp>

#include <gimo.hpp>

/*
<begin-expected-compile-error>
The drop_value_as algorithm requires an input, which has a value-type\. Use rewrap_as to just change the fallible\.
<end-expected-compile-error>
*/

void check()
{
    std::ignore = gimo::apply(
        gimo::testing::ExpectedFake<void>{},
        gimo::drop_value_as<gimo::testing::ExpectedFake>());
}
