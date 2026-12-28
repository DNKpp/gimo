//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include <test_fakes.hpp>

#include <gimo.hpp>

/*
<begin-expected-compile-error>
The drop_value algorithm requires a fallible whose value-type can be rebound to void\. Use drop_value_as to choose the resulting fallible explicitly\.
<end-expected-compile-error>
*/

namespace
{
    class NonRebindable
        : public gimo::testing::ExpectedFake<int, int>
    {
    public:
        using ExpectedFake::ExpectedFake;
    };
}

template <>
struct gimo::traits<NonRebindable>
{
    using category = gimo::category::fallible<int, int>;
};

void check()
{
    std::ignore = gimo::apply(
        NonRebindable{42},
        gimo::drop_value());
}
