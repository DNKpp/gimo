//           Copyright Dominic (DNKpp) Koepke 2025.
//  Distributed under the Boost Software License, Version 1.0.
//     (See accompanying file LICENSE_1_0.txt or copy at
//           https://www.boost.org/LICENSE_1_0.txt)

#pragma once

#include <mimic++/mimic++.hpp>
#include <mimic++_ext/adapters/Catch2.hpp>

namespace finally = mimicpp::finally;
namespace then = mimicpp::then;
namespace expect = mimicpp::expect;
namespace matches = mimicpp::matches;

#include <catch2/catch_all.hpp>

#include <stdexcept>

namespace gimo::testing
{
    class assertion_violation
        : public std::logic_error
    {
    public:
        using std::logic_error::logic_error;
    };
}

// Violated assertions are reported as exceptions, so that they just fail the affected test instead of terminating the whole test-run.
#define GIMO_ASSERT(condition, msg, ...) ((condition) ? void(0) : throw ::gimo::testing::assertion_violation{msg})
