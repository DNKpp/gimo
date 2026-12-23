//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include <gimo.hpp>

#include <optional>

/*
<begin-expected-compile-error>
An optional-like requires a value, which is readable as its declared value-type in every value-category\.
<end-expected-compile-error>
*/

namespace
{
    // An optional-like, whose value is only readable from a mutable rvalue.
    struct Observable
        : public std::optional<int>
    {
        using std::optional<int>::optional;

        [[nodiscard]]
        int&& operator*() &&;
    };
}

template <>
struct gimo::traits<Observable>
{
    using category = gimo::category::optional_like<int>;

    static constexpr std::nullopt_t null{std::nullopt};

    static Observable from_value(int value);
};

void check()
{
    std::ignore = gimo::apply(
        Observable{},
        gimo::or_tap([] {}));
}
