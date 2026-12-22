//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "gimo.hpp"
#include "gimo_ext/StdOptional.hpp"

#include <functional>
#include <optional>

/*
<begin-expected-compile-error>
Both paths of an algorithm must yield the same type \(except for its value-category\)\.
<end-expected-compile-error>
*/

namespace
{
    struct Traits
    {
        template <gimo::nullable Nullable, typename Action, bool loud>
        static consteval bool verify()
        {
            return true;
        }

        template <typename Action, gimo::nullable Nullable>
        static constexpr std::optional<int> const& on_value(Action&&, Nullable const& opt)
        {
            return opt;
        }

        template <typename Action, gimo::nullable Nullable>
        static constexpr std::optional<long> on_null(Action&&, Nullable const&)
        {
            return 42L;
        }
    };
}

void check()
{
    std::optional<int> const opt{};
    gimo::BasicAlgorithm<Traits, std::identity> const algorithm{};
    std::ignore = algorithm(
        opt,
        gimo::detail::and_map_t<decltype([](int const v) { return v; })>{});
}
