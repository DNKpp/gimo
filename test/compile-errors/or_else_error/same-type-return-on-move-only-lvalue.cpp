//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "TestCommons.hpp"
#include "gimo.hpp"

#include <memory>
#include <string>

/*
<begin-expected-compile-error>
The or_else_error algorithm requires the input's value to be propagatable to the returned observable\.
<end-expected-compile-error>
*/

using Expected = gimo::testing::ExpectedFake<std::unique_ptr<int>>;

void check()
{
    Expected expected{std::make_unique<int>(42)};
    std::ignore = gimo::apply(
        expected,
        gimo::or_else_error([](std::string const&) { return Expected{std::make_unique<int>(1337)}; }));
}
