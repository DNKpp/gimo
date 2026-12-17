//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#undef GIMO_ASSERT

#include "gimo.hpp"
#include "gimo_ext/StdOptional.hpp"
#include "gimo_ext/StdSharedPtr.hpp"
#include "gimo_ext/StdUniquePtr.hpp"

#include <array>
#include <memory>
#include <optional>
#include <vector>

TEST_CASE("Testing gimo integration.")
{
    int misses{};
    std::vector<int> inspected{};
    int const result = gimo::apply(
        std::make_unique<int>(1337),
        gimo::and_then([](int const /*x*/) { return std::optional{42.f}; })
            | gimo::or_inspect([] { throw 42; })
            | gimo::transform([](float const x) { return static_cast<int>(x); })
            | gimo::and_inspect([&](int const x) { inspected.emplace_back(x); })
            | gimo::and_then([](int const /*x*/) { return std::shared_ptr<int>{}; })
            | gimo::and_inspect([&](int const x) { inspected.emplace_back(x); })
            | gimo::or_inspect([&] { ++misses; })
            | gimo::or_else([] { return std::optional{7}; })
            | gimo::and_inspect([&](int const x) { inspected.emplace_back(x); })
            | gimo::transform([](int const x) { return 6 * x; })
            | gimo::value_or(-42));
    CHECK(42 == result);
    CHECK(1 == misses);
    CHECK_THAT(inspected, Catch::Matchers::RangeEquals(std::array{42, 7}));
}
