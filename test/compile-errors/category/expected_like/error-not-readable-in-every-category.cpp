//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "gimo.hpp"

#include <string>

/*
<begin-expected-compile-error>
An expected-like requires an error, which is readable as its declared error-type in every value-category\.
<end-expected-compile-error>
*/

namespace
{
    // An expected-like, whose error is only readable from a mutable rvalue.
    struct Observable
    {
        [[nodiscard]]
        int const& operator*() const;

        [[nodiscard]]
        std::string&& error() &&;

        [[nodiscard]]
        bool has_value() const;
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
