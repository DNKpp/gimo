//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "TestCommons.hpp"
#include "gimo.hpp"

#include <string>

/*
<begin-expected-compile-error>
The and_map algorithm requires a rebound observable, into which the input's null-state can be propagated\.
<end-expected-compile-error>
*/

namespace
{
    // A plain fallible, which can not be created from an error.
    template <typename Value, typename Error = std::string>
    struct Fallible
        : public gimo::testing::ExpectedFake<Value, Error>
    {
        using gimo::testing::ExpectedFake<Value, Error>::ExpectedFake;
    };
}

template <typename Value, typename Error>
struct gimo::traits<Fallible<Value, Error>>
{
    using category = gimo::category::fallible<Value, Error>;

    template <typename V>
    using rebind_value = Fallible<V, Error>;

    static Fallible<Value, Error> from_value(Value value);
};

void check()
{
    std::ignore = gimo::apply(
        Fallible<int>{42},
        gimo::and_map([](int const v) { return static_cast<float>(v); }));
}
