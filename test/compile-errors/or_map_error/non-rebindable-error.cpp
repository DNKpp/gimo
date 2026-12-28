//          Copyright Dominic (DNKpp) Koepke 2025-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include <test_fakes.hpp>

#include <gimo.hpp>

#include <string>

/*
<begin-expected-compile-error>
The or_map_error algorithm requires a fallible whose error-type can be rebound\. Use or_map_error_as to choose the resulting fallible explicitly\.
<end-expected-compile-error>
*/

namespace
{
    // A plain fallible, which can not be created from a value or an error.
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
};

void check()
{
    std::ignore = gimo::apply(
        Fallible<int>{42},
        gimo::or_map_error([](std::string const& e) { return e.size(); }));
}
