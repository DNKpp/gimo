//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include <gimo.hpp>
#include <gimo_ext/std-optional.hpp>

#include <memory>

/*
<begin-expected-compile-error>
The value_or\(_else\) algorithm requires an alternative that can be forwarded into an independent object\.
<end-expected-compile-error>
*/

void check()
{
    // The alternative is move-only, but can not be moved out of the const pipeline.
    auto const pipeline = gimo::value_or(std::make_unique<int>(42));
    std::ignore = gimo::apply(std::optional<std::unique_ptr<int>>{}, pipeline);
}
