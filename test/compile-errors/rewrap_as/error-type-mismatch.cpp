//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include <test_fakes.hpp>

#include <gimo.hpp>

#include <string>

/*
<begin-expected-compile-error>
The rewrap_as algorithm requires a target, which can be created from the input's null-state or error\.
<end-expected-compile-error>
*/

void check()
{
    std::ignore = gimo::apply(
        gimo::testing::ExpectedFake<int, int>{42},
        gimo::rewrap_as<gimo::testing::ExpectedFake<int, std::string>>());
}
