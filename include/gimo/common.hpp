//          Copyright Dominic (DNKpp) Koepke 2025-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_COMMON_HPP
#define GIMO_COMMON_HPP

#pragma once

namespace gimo
{
    /**
     * \brief Support for third-party types, which is available via the headers in `gimo_ext`.
     * \defgroup INTEGRATION Integrations
     */

    /**
     * \brief The central customization point for the library.
     * \tparam Observable The type to be adapted.
     * \details
     * To adapt a custom type for use with the monadic algorithms, you must specialize this struct.
     * The specialization declares the kind of the type via one of the `gimo::category` tags
     * (always fully qualified, e.g. `using category = gimo::category::optional_like<T>;`)
     * and provides the hooks, which that category requires.
     * Types without a specialization are not observable.
     */
    template <typename Observable>
    struct traits
    {
        using is_unspecialized = void;
    };
}

#endif
