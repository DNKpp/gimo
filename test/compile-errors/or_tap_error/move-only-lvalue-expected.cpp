//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "gimo.hpp"

#include <memory>
#include <optional>
#include <string>

/*
<begin-expected-compile-error>
The or_tap_error algorithm requires a forwardable expected-like\.
<end-expected-compile-error>
*/

namespace
{
    // A minimal move-only expected-like, which does not depend on the availability of std::expected.
    struct Expected
        : public std::optional<std::unique_ptr<int>>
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
    Expected expected{};
    std::ignore = gimo::apply(
        expected,
        gimo::or_tap_error([](std::string const&) {}));
}
