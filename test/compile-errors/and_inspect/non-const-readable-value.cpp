//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "gimo.hpp"

#include <optional>

/*
<begin-expected-compile-error>
The and_inspect algorithm requires a nullable whose value is readable from a const lvalue\.
<end-expected-compile-error>
*/

namespace
{
    // A nullable, whose value is only readable from rvalues.
    struct Nullable
        : public std::optional<int>
    {
        int operator*() &&;
    };
}

template <>
struct gimo::traits<Nullable>
{
    static constexpr auto null{std::nullopt};
};

void check()
{
    std::ignore = gimo::apply(
        Nullable{},
        gimo::and_inspect([](int const) {}));
}
