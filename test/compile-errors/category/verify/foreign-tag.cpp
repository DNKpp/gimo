//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include <gimo.hpp>

/*
<begin-expected-compile-error>
The category declared by the gimo::traits specialization does not satisfy the requirements of a category tag\. It must be \(derived from\) one of the tags from the gimo::category namespace\.
<end-expected-compile-error>
*/

namespace
{
    struct ForeignTag
    {
    };

    struct Observable
    {
    };
}

template <>
struct gimo::traits<Observable>
{
    using category = ForeignTag;
};

void check()
{
    std::ignore = gimo::apply(
        Observable{},
        gimo::or_tap([] {}));
}
