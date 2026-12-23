//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include <gimo.hpp>
#include <gimo_ext/std-unique-ptr.hpp>

/*
<begin-expected-compile-error>
The or_else algorithm requires an action whose result can be forwarded into an independent object\.
<end-expected-compile-error>
*/

void check()
{
    static std::unique_ptr<int> other{};
    std::ignore = gimo::apply(
        std::unique_ptr<int>{},
        gimo::or_else([]() -> std::unique_ptr<int>& { return other; }));
}
