//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "gimo.hpp"

#include <optional>
#include <string>
#include <string_view>

/*
<begin-expected-compile-error>
The and_then algorithm requires an action returning an expected-like type with the same error-type\. Use or_map_error to change it\.
<end-expected-compile-error>
*/

namespace
{
    // A minimal expected-like, which does not depend on the availability of std::expected.
    template <typename Error>
    struct Expected
        : public std::optional<int>
    {
        Error const& error() const&;
    };
}

template <typename Error>
struct gimo::traits<Expected<Error>>
{
    static constexpr auto null{std::nullopt};

    static Expected<Error> from_error(Error error);
};

void check()
{
    std::ignore = gimo::apply(
        Expected<std::string>{},
        gimo::and_then([](int) { return Expected<std::string_view>{}; }));
}
