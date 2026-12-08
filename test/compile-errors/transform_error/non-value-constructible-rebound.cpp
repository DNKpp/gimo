//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "gimo.hpp"

#include <string>

/*
<begin-expected-compile-error>
The transform_error algorithm requires an expected-like whose rebound type is constructible from the input's value\.
<end-expected-compile-error>
*/

namespace
{
    template <typename Value, typename Error>
    class ErrorOnlyConstructible
    {
    public:
        struct null_t
        {
            [[nodiscard]]
            friend constexpr bool operator==(ErrorOnlyConstructible const& expected, [[maybe_unused]] null_t const tag) noexcept
            {
                return !expected.m_HasValue;
            }
        };

        [[nodiscard]]
        static constexpr ErrorOnlyConstructible make_error(Error error)
        {
            ErrorOnlyConstructible expected{};
            expected.m_Error = std::move(error);

            return expected;
        }

        [[nodiscard]]
        constexpr Value const& operator*() const noexcept
        {
            return m_Value;
        }

        [[nodiscard]]
        constexpr Error const& error() const noexcept
        {
            return m_Error;
        }

    private:
        bool m_HasValue{};
        Value m_Value{};
        Error m_Error{};
    };
}

template <typename Value, typename Error>
struct gimo::traits<ErrorOnlyConstructible<Value, Error>>
{
    static constexpr typename ErrorOnlyConstructible<Value, Error>::null_t null{};

    template <typename E>
    using rebind_error = ErrorOnlyConstructible<Value, E>;

    template <typename E>
        requires std::constructible_from<Error, E&&>
    [[nodiscard]]
    static constexpr ErrorOnlyConstructible<Value, Error> from_error(E&& error)
    {
        return ErrorOnlyConstructible<Value, Error>::make_error(Error(std::forward<E>(error)));
    }
};

static_assert(gimo::rebindable_error_to<ErrorOnlyConstructible<int, int>, std::string>);
static_assert(!gimo::constructible_from_value<ErrorOnlyConstructible<int, std::string>, int const&>);

void check()
{
    std::ignore = gimo::apply(
        ErrorOnlyConstructible<int, int>{},
        gimo::transform_error([](int const e) { return std::to_string(e); }));
}
