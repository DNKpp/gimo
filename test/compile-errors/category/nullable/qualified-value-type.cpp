//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "gimo.hpp"

#include <optional>

/*
<begin-expected-compile-error>
A nullable requires an unqualified value-type\.
<end-expected-compile-error>
*/

namespace
{
    // A nullable, which declares a const-qualified value-type.
    struct Observable
        : public std::optional<int>
    {
        using std::optional<int>::optional;
    };
}

template <>
struct gimo::traits<Observable>
{
    using category = gimo::category::nullable<int const>;

    static constexpr std::nullopt_t null{std::nullopt};
};

void check()
{
    std::ignore = gimo::apply(
        Observable{},
        gimo::or_tap([] {}));
}
