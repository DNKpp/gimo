//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include <gimo.hpp>

/*
<begin-expected-compile-error>
The gimo::traits specialization must declare its category \(e\.g\. `using category = gimo::category::optional_like<T>.`\)\.
<end-expected-compile-error>
*/

namespace
{
    struct Observable
    {
    };
}

template <>
struct gimo::traits<Observable>
{
};

void check()
{
    std::ignore = gimo::apply(
        Observable{},
        gimo::or_tap([] {}));
}
