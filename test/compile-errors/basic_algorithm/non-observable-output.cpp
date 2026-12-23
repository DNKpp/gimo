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
An algorithm, which is followed by another step, must yield an observable\.
<end-expected-compile-error>
*/

namespace
{
    // A non-terminal algorithm, which yields a non-observable on both paths.
    struct Traits
    {
        template <gimo::observable Observable, typename Action, bool loud>
        static consteval bool verify()
        {
            return true;
        }

        template <typename Action, gimo::observable Observable>
        static constexpr int on_value(Action&&, Observable&&)
        {
            return 42;
        }

        template <typename Action, gimo::observable Observable>
        static constexpr int on_null(Action&&, Observable&&)
        {
            return 1337;
        }
    };
}

void check()
{
    gimo::BasicAlgorithm<Traits, std::identity> const algorithm{};
    std::ignore = algorithm(
        std::optional<int>{},
        gimo::detail::and_map_t<decltype([](int const v) { return v; })>{});
}
