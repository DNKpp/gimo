//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include <test_fakes.hpp>

#include <gimo.hpp>

#include <functional>

/*
<begin-expected-compile-error>
The or_map_error_as algorithm requires a target, which can be created from an error\.
<end-expected-compile-error>
*/

namespace
{
    // A plain fallible, which can not be created from an error.
    template <typename Value, typename Error>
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

    static Fallible<Value, Error> from_value(Value value);
};

void check()
{
    std::ignore = gimo::apply(
        gimo::testing::ExpectedFake<int, int>{42},
        gimo::or_map_error_as<Fallible>(std::identity{}));
}
