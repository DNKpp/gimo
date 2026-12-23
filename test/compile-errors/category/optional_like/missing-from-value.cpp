//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include <gimo.hpp>

#include <optional>

/*
<begin-expected-compile-error>
An optional-like requires a from_value in the gimo::traits, which accepts the value and returns the optional-like\.
<end-expected-compile-error>
*/

namespace
{
    // An optional-like, whose traits lack the from_value.
    struct Observable
        : public std::optional<int>
    {
        using std::optional<int>::optional;
    };
}

template <>
struct gimo::traits<Observable>
{
    using category = gimo::category::optional_like<int>;

    static constexpr std::nullopt_t null{std::nullopt};
};

void check()
{
    std::ignore = gimo::apply(
        Observable{},
        gimo::or_tap([] {}));
}
