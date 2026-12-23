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
The or_else_error algorithm requires an action whose result can be forwarded into an independent object\.
<end-expected-compile-error>
*/

using Expected = gimo::testing::ExpectedFake<std::unique_ptr<int>>;

void check()
{
    static Expected other{std::make_unique<int>(1337)};
    std::ignore = gimo::apply(
        Expected{std::make_unique<int>(42)},
        gimo::or_else_error([](std::string const&) -> Expected& { return other; }));
}
