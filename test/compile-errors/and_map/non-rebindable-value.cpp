//          Copyright Dominic (DNKpp) Koepke 2025-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include <gimo.hpp>
#include <gimo_ext/raw-pointer.hpp>

/*
<begin-expected-compile-error>
The and_map algorithm requires an observable whose value-type can be rebound\. Use and_map_as to choose the resulting observable explicitly\.
<end-expected-compile-error>
*/

void check()
{
    constexpr int x{};
    std::ignore = gimo::apply(
        &x,
        gimo::and_map([](int const v) { return static_cast<float>(42); }));
}
