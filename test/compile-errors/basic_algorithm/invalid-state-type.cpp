//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "gimo/algorithm/BasicAlgorithm.hpp"

/*
<begin-expected-compile-error>
The declared state of an algorithm must be of type `gimo::state`\.
<end-expected-compile-error>
*/

namespace
{
    struct Traits
    {
        static constexpr auto state_after_value = true;
    };
}

void check()
{
    [[maybe_unused]] constexpr auto state = gimo::detail::state_after_value_v<Traits>;
}
