//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "gimo.hpp"
#include "gimo_ext/StdUniquePtr.hpp"

#include <memory>

/*
<begin-expected-compile-error>
The and_then algorithm requires an action with a nullable return-type\.
<end-expected-compile-error>
*/

void check()
{
    std::unique_ptr<int> ptr{};
    std::ignore = gimo::apply(
        ptr,
        gimo::and_then([](int const v) { return v; }));
}
