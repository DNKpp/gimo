//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include <gimo.hpp>
#include <gimo_ext/std-optional.hpp>

/*
<begin-expected-compile-error>
The value_or_else algorithm requires an action invocable without any arguments\.
<end-expected-compile-error>
*/

void check()
{
    // The mutable lambda is not invocable as const, which it becomes by applying the const pipeline.
    auto const pipeline = gimo::value_or_else([counter = 0]() mutable { return ++counter; });
    std::ignore = gimo::apply(std::optional<int>{}, pipeline);
}
