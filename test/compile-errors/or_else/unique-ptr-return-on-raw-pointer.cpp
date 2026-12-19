//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "gimo.hpp"
#include "gimo_ext/RawPointer.hpp"
#include "gimo_ext/StdUniquePtr.hpp"

#include <memory>

/*
<begin-expected-compile-error>
The or_else algorithm requires the returned nullable to be constructible from the input's value\.
<end-expected-compile-error>
*/

void check()
{
    // Neither may the pointee be copied into a new allocation, nor may the ownership of a raw-pointer be taken over.
    int value{1337};
    std::ignore = gimo::apply(
        &value,
        gimo::or_else([] { return std::make_unique<int>(42); }));
}
