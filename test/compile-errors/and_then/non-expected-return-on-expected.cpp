//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "gimo.hpp"
#include "gimo_ext/StdOptional.hpp"

/*
<begin-expected-compile-error>
The and_then algorithm requires an action returning an expected-like type, when applied on an expected-like type\.
<end-expected-compile-error>
*/

namespace
{
    struct ExpectedWithoutFromError
    {
        struct null_t
        {
            [[nodiscard]]
            friend constexpr bool operator==(ExpectedWithoutFromError const& /*expected*/, null_t const /*tag*/) noexcept
            {
                return true;
            }
        };

        [[nodiscard]]
        constexpr int operator*() const
        {
            return 42;
        }

        [[nodiscard]]
        constexpr int error() const
        {
            return 1337;
        }
    };
}

template <>
struct gimo::traits<ExpectedWithoutFromError>
{
    static constexpr ExpectedWithoutFromError::null_t null{};
};

static_assert(gimo::expected_like<ExpectedWithoutFromError>);

void check()
{
    std::ignore = gimo::apply(
        ExpectedWithoutFromError{},
        gimo::and_then([](int const v) { return std::optional{v}; }));
}
