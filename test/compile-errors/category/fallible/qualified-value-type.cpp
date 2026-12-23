//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "gimo.hpp"

#include <string>

/*
<begin-expected-compile-error>
A fallible requires an unqualified value-type\.
<end-expected-compile-error>
*/

namespace
{
    // A fallible, which declares a const-qualified value-type.
    struct Observable
    {
        [[nodiscard]]
        int const& operator*() const;

        [[nodiscard]]
        std::string const& error() const;

        [[nodiscard]]
        bool has_value() const;
    };
}

template <>
struct gimo::traits<Observable>
{
    using category = gimo::category::fallible<int const, std::string>;
};

void check()
{
    std::ignore = gimo::apply(
        Observable{},
        gimo::or_tap([] {}));
}
