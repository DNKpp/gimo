//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include <test_fakes.hpp>

#include <gimo.hpp>

#include <string>

/*
<begin-expected-compile-error>
The or_map_error algorithm requires the input's value to be propagatable to the rebound fallible\.
<end-expected-compile-error>
*/

namespace
{
    // A plain fallible, which can not be created from a value.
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

    template <typename E>
    using rebind_error = Fallible<Value, E>;

    static Fallible<Value, Error> from_error(Error error);
};

void check()
{
    std::ignore = gimo::apply(
        Fallible<int, int>{42},
        gimo::or_map_error([](int const e) { return std::to_string(e); }));
}
