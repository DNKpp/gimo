//           Copyright Dominic (DNKpp) Koepke 2025-2026
//  Distributed under the Boost Software License, Version 1.0.
//     (See accompanying file LICENSE_1_0.txt or copy at
//           https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_CONFIG_HPP
#define GIMO_CONFIG_HPP

#ifndef GIMO_ASSERT
    #include <cassert>
    #define GIMO_ASSERT(condition, msg, ...) assert((condition) && msg)
#endif

// msvc reports `C4702: unreachable code`, when an inlined user-action always throws (e.g., in `or_tap`).
// As that's a valid use-case, the warning is disabled around the affected code.
#if defined(_MSC_VER) && !defined(__clang__)
    #define GIMO_DETAIL_SUPPRESS_UNREACHABLE_CODE_BEGIN \
        __pragma(warning(push))                         \
        __pragma(warning(disable : 4702))
    #define GIMO_DETAIL_SUPPRESS_UNREACHABLE_CODE_END __pragma(warning(pop))
#else
    #define GIMO_DETAIL_SUPPRESS_UNREACHABLE_CODE_BEGIN
    #define GIMO_DETAIL_SUPPRESS_UNREACHABLE_CODE_END
#endif

// The msvc abi ignores the standard attribute and, by default, doesn't fully apply the empty-base-class optimization
// to classes with multiple bases.
#if defined(_MSC_VER)
    #define GIMO_DETAIL_NO_UNIQUE_ADDRESS [[msvc::no_unique_address]]
    #define GIMO_DETAIL_EMPTY_BASES __declspec(empty_bases)
#else
    #define GIMO_DETAIL_NO_UNIQUE_ADDRESS [[no_unique_address]]
    #define GIMO_DETAIL_EMPTY_BASES
#endif

#endif
