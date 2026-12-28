//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include <test_fakes.hpp>

#include <gimo.hpp>

#include <memory>

/*
<begin-expected-compile-error>
The or_map_error_as algorithm requires a target, into which the input's value can be propagated\.
<end-expected-compile-error>
*/

void check()
{
    gimo::testing::ExpectedFake<std::unique_ptr<int>, int> const input{nullptr};
    std::ignore = gimo::apply(
        input,
        gimo::or_map_error_as<gimo::testing::ExpectedFake>([](int const) { return 42.f; }));
}
