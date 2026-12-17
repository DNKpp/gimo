//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "gimo.hpp"

#include <optional>
#include <string>

/*
<begin-expected-compile-error>
The or_tap_error algorithm requires an expected-like whose error is readable from a const lvalue\.
<end-expected-compile-error>
*/

namespace
{
    // An expected-like, whose error is only readable from rvalues.
    struct Expected
        : public std::optional<int>
    {
        std::string error() &&;
    };
}

template <>
struct gimo::traits<Expected>
{
    static constexpr auto null{std::nullopt};
};

void check()
{
    std::ignore = gimo::apply(
        Expected{},
        gimo::or_tap_error([](std::string const&) {}));
}
