//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include <test_fakes.hpp>

#include <gimo.hpp>

/*
<begin-expected-compile-error>
The drop_value_as algorithm requires a target, into which the input's error can be propagated\.
<end-expected-compile-error>
*/

namespace
{
    class Status
        : public gimo::testing::ExpectedFake<void, int>
    {
    };
}

template <>
struct gimo::traits<Status>
{
    using category = gimo::category::fallible<void, int>;

    static Status from_value();
};

void check()
{
    std::ignore = gimo::apply(
        gimo::testing::ExpectedFake<int, int>{42},
        gimo::drop_value_as<Status>());
}
