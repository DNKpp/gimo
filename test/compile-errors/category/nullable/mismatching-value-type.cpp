//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "gimo.hpp"

#include <optional>

/*
<begin-expected-compile-error>
A nullable requires a value, which is readable as its declared value-type\.
<end-expected-compile-error>
*/

namespace
{
    // A nullable, whose value is of a different type than the declared one.
    struct Observable
        : public std::optional<long>
    {
        using std::optional<long>::optional;
    };
}

template <>
struct gimo::traits<Observable>
{
    using category = gimo::category::nullable<int>;

    static constexpr std::nullopt_t null{std::nullopt};
};

void check()
{
    std::ignore = gimo::apply(
        Observable{},
        gimo::or_tap([] {}));
}
