//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include <gimo.hpp>

#include <optional>

/*
<begin-expected-compile-error>
A nullable requires a null in the gimo::traits\.
<end-expected-compile-error>
*/

namespace
{
    // A nullable, whose traits lack the null.
    struct Observable
        : public std::optional<int>
    {
        using std::optional<int>::optional;
    };
}

template <>
struct gimo::traits<Observable>
{
    using category = gimo::category::nullable<int>;
};

void check()
{
    std::ignore = gimo::apply(
        Observable{},
        gimo::or_tap([] {}));
}
