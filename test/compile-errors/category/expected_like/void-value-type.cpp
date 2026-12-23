//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include <gimo.hpp>

#include <string>

/*
<begin-expected-compile-error>
An expected-like requires a non-void value-type\. Use gimo::category::status_like instead\.
<end-expected-compile-error>
*/

namespace
{
    // An expected-like, which declares a void value-type.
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
    using category = gimo::category::expected_like<void, std::string>;

    static Observable from_error(std::string error);
};

void check()
{
    std::ignore = gimo::apply(
        Observable{},
        gimo::or_tap([] {}));
}
