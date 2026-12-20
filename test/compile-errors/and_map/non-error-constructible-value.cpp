//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "gimo.hpp"

/*
<begin-expected-compile-error>
The and_map algorithm requires an expected-like whose rebound type is constructible from the input's error\.
<end-expected-compile-error>
*/

namespace
{
    template <typename T>
    class ExpectedWithoutFromError
    {
    public:
        struct null_t
        {
            [[nodiscard]]
            friend constexpr bool operator==(ExpectedWithoutFromError const& /*expected*/, null_t const /*tag*/) noexcept
            {
                return true;
            }
        };

        explicit constexpr ExpectedWithoutFromError(T value) noexcept
            : m_Value{std::move(value)}
        {
        }

        [[nodiscard]]
        constexpr T const& operator*() const noexcept
        {
            return m_Value;
        }

        [[nodiscard]]
        constexpr int error() const noexcept
        {
            return 1337;
        }

    private:
        T m_Value;
    };
}

template <typename T>
struct gimo::traits<ExpectedWithoutFromError<T>>
{
    static constexpr typename ExpectedWithoutFromError<T>::null_t null{};

    template <typename V>
    using rebind_value = ExpectedWithoutFromError<V>;

    [[nodiscard]]
    static constexpr ExpectedWithoutFromError<T> from_value(T value)
    {
        return ExpectedWithoutFromError<T>{std::move(value)};
    }
};

static_assert(gimo::expected_like<ExpectedWithoutFromError<int>>);
static_assert(gimo::rebindable_value_to<ExpectedWithoutFromError<int>, float>);

void check()
{
    std::ignore = gimo::apply(
        ExpectedWithoutFromError{42},
        gimo::and_map([](int const v) { return static_cast<float>(v); }));
}
