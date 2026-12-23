//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "gimo.hpp"

#include <string>

/*
<begin-expected-compile-error>
A status-like requires a nullary from_value in the gimo::traits, which returns the status-like\.
<end-expected-compile-error>
*/

namespace
{
    // A status-like, whose traits lack the nullary from_value.
    struct Observable
    {
        [[nodiscard]]
        std::string const& error() const;

        [[nodiscard]]
        bool has_value() const;
    };
}

template <>
struct gimo::traits<Observable>
{
    using category = gimo::category::status_like<std::string>;

    static Observable from_error(std::string error);
};

void check()
{
    std::ignore = gimo::apply(
        Observable{},
        gimo::or_tap([] {}));
}
