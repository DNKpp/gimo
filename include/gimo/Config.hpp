//           Copyright Dominic (DNKpp) Koepke 2025
//  Distributed under the Boost Software License, Version 1.0.
//     (See accompanying file LICENSE_1_0.txt or copy at
//           https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_CONFIG_HPP
#define GIMO_CONFIG_HPP

#ifndef GIMO_ASSERT
    #include <cassert>
    #define GIMO_ASSERT(condition, msg, ...) assert((condition) && msg)
#endif

#if defined(__cpp_exceptions) \
    || defined(_CPPUNWIND)
    #define GIMO_DETAIL_HAS_EXCEPTIONS 1
#else
    #define GIMO_DETAIL_HAS_EXCEPTIONS 0
#endif

#endif
