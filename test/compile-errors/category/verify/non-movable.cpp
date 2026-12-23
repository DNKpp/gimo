//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "gimo.hpp"

#include <optional>

/*
<begin-expected-compile-error>
An observable requires a movable type\.
<end-expected-compile-error>
*/

namespace
{
    // An otherwise valid nullable, which can not be moved.
    struct Observable
        : public std::optional<int>
    {
        using std::optional<int>::optional;

        Observable(Observable&&) = delete;
        Observable& operator=(Observable&&) = delete;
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
    Observable observable{};
    std::ignore = gimo::apply(
        observable,
        gimo::and_forward([](int const /*value*/) {}));
}
