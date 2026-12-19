//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "gimo.hpp"

#include "gimo_ext/StdOptional.hpp"

#include <optional>
#include <string>

/*
<begin-expected-compile-error>
The or_else_error algorithm requires an action returning a nullable with the same value-type\.
<end-expected-compile-error>
*/

namespace
{
    // A minimal expected-like, which does not depend on the availability of std::expected.
    struct Expected
        : public std::optional<int>
    {
        std::string const& error() const&;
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
        gimo::or_else_error([](std::string const&) { return std::optional<float>{}; }));
}
