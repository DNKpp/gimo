//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "gimo.hpp"

/*
<begin-expected-compile-error>
The and_map algorithm requires a nullable whose rebound type is constructible from null\.
<end-expected-compile-error>
*/

namespace
{
    template <typename T>
    struct NonNullConstructible
    {
        struct null_t
        {
            friend constexpr bool operator==(NonNullConstructible const& /*nullable*/, null_t const /*null*/) noexcept
            {
                return true;
            }
        };

        explicit constexpr NonNullConstructible(T v) noexcept
            : value{std::move(v)}
        {
        }

        T value;

        constexpr T const& operator*() const noexcept
        {
            return value;
        }
    };
}

template <typename T>
struct gimo::traits<NonNullConstructible<T>>
{
    static constexpr typename NonNullConstructible<T>::null_t null{};

    template <typename V>
    using rebind_value = NonNullConstructible<V>;

    [[nodiscard]]
    static constexpr NonNullConstructible<T> from_value(T value)
    {
        return NonNullConstructible<T>{std::move(value)};
    }
};

void check()
{
    std::ignore = gimo::apply(
        NonNullConstructible{1337},
        gimo::and_map([](int const v) { return static_cast<float>(v); }));
}
