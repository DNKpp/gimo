//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include <gimo.hpp>
#include <gimo_ext/std-unique-ptr.hpp>

/*
<begin-expected-compile-error>
The last step of a pipeline must yield a forwardable result, as the pipeline returns it by value\.
<end-expected-compile-error>
*/

void check()
{
    std::unique_ptr ptr = std::make_unique<int>(42);
    std::ignore = gimo::apply(
        ptr,
        gimo::and_tap([](int const) {}));
}
