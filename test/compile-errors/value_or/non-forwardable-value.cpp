//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include <gimo.hpp>
#include <gimo_ext/std-optional.hpp>

#include <memory>

/*
<begin-expected-compile-error>
The value_or\(_else\) algorithm requires an observable, whose value is forwardable\.
<end-expected-compile-error>
*/

void check()
{
    // The move-only value would need to be copied out of the lvalue.
    std::optional<std::unique_ptr<int>> opt{};
    std::ignore = gimo::apply(
        opt,
        gimo::value_or(nullptr));
}
