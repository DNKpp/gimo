//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include <gimo.hpp>

#include <string>

/*
<begin-expected-compile-error>
An expected-like requires all requirements of a fallible\.
<end-expected-compile-error>
*/

namespace
{
    // An expected-like without any has_value.
    struct Observable
    {
        [[nodiscard]]
        int const& operator*() const;

        [[nodiscard]]
        std::string const& error() const;
    };
}

template <>
struct gimo::traits<Observable>
{
    using category = gimo::category::expected_like<int, std::string>;

    static Observable from_value(int value);

    static Observable from_error(std::string error);
};

void check()
{
    std::ignore = gimo::apply(
        Observable{},
        gimo::or_tap([] {}));
}
