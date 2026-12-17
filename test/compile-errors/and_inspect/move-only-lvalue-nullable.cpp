//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "gimo.hpp"
#include "gimo_ext/StdUniquePtr.hpp"

/*
<begin-expected-compile-error>
The and_inspect algorithm requires a forwardable nullable\.
<end-expected-compile-error>
*/

void check()
{
    std::unique_ptr ptr = std::make_unique<int>(42);
    std::ignore = gimo::apply(
        ptr,
        gimo::and_inspect([](int const) {}));
}
