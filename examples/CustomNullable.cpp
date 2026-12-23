//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "gimo.hpp"

#include <catch2/catch_test_macros.hpp>

#include <string>
#include <type_traits>
#include <utility>

namespace my
{
    struct Nothing
    {
    };

    // A very basic optional-like type.
    template <typename T>
    class Maybe
    {
    public:
        constexpr Maybe(Nothing const /*nothing*/)
        {
        }

        explicit constexpr Maybe(T value)
            : m_HasValue{true},
              m_Value{std::move(value)}
        {
        }

        constexpr T const& operator*() const&
        {
            return m_Value;
        }

        constexpr T&& operator*() &&
        {
            return std::move(m_Value);
        }

        friend constexpr bool operator==(Maybe const& maybe, Nothing const /*nothing*/) noexcept
        {
            return !maybe.m_HasValue;
        }

    private:
        bool m_HasValue{false};
        T m_Value{};
    };
}

//! [custom traits]
template <typename T>
struct gimo::traits<my::Maybe<T>>
{
    // Declares the kind of the type and its value-type.
    // The tag must be fully qualified, as the member is named `category`, too.
    using category = gimo::category::optional_like<T>;

    static constexpr my::Nothing null{};

    template <typename V>
    using rebind_value = my::Maybe<V>;

    static constexpr my::Maybe<T> from_value(T value)
    {
        return my::Maybe<T>{std::move(value)};
    }
};

//! [custom traits]

TEST_CASE(
    "Custom nullables can be used after specializing gimo::traits.",
    "[example][example::custom-nullable]")
{
    auto const pipeline = gimo::and_map([](int const value) { return std::to_string(value); })
                        | gimo::value_or(std::string{"nothing"});

    CHECK("42" == (my::Maybe{42} >>= pipeline));
    CHECK("nothing" == (my::Maybe<int>{my::Nothing{}} >>= pipeline));
}
