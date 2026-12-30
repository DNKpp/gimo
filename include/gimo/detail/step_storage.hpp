//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#ifndef GIMO_DETAIL_STEP_STORAGE_HPP
#define GIMO_DETAIL_STEP_STORAGE_HPP

#pragma once

#include "../config.hpp"
#include "compressed.hpp"

#include <cstddef>
#include <functional>
#include <type_traits>
#include <utility>

namespace gimo::detail
{
    template <std::size_t index, typename Step>
    using step_slot = compressed<Step, std::integral_constant<std::size_t, index>>;

    // msvc only respects the attribute on the declaration of the primary template, not on its specializations.
    template <typename Indices, typename... Steps>
    struct GIMO_DETAIL_EMPTY_BASES basic_step_storage;

    /**
     * \brief Stores the steps of a pipeline.
     * \details This is a minimal replacement for `std::tuple`, which is considerably more expensive to compile.
     */
    template <typename... Steps>
    using step_storage = basic_step_storage<std::index_sequence_for<Steps...>, Steps...>;

    template <std::size_t... indices, typename... Steps>
    struct GIMO_DETAIL_EMPTY_BASES basic_step_storage<std::index_sequence<indices...>, Steps...>
        : public step_slot<indices, Steps>...
    {
    };

    template <typename Storage, typename Fun, std::size_t... indices, typename... Steps>
    [[nodiscard]]
    constexpr decltype(auto) apply_impl(
        Storage&& storage,
        Fun&& fun,
        std::type_identity<basic_step_storage<std::index_sequence<indices...>, Steps...>> const /*tag*/)
    {
        return std::invoke(
            std::forward<Fun>(fun),
            std::forward<Storage>(storage).step_slot<indices, Steps>::get()...);
    }

    /**
     * \brief Invokes the function with all steps, which receive the const- and reference-qualification of the storage.
     * \note This should always be called qualified, as it's otherwise ambiguous with `std::apply`.
     */
    template <typename Storage, typename Fun>
    [[nodiscard]]
    constexpr decltype(auto) apply(Storage&& storage, Fun&& fun)
    {
        return detail::apply_impl(
            std::forward<Storage>(storage),
            std::forward<Fun>(fun),
            std::type_identity<std::remove_cvref_t<Storage>>{});
    }

    template <
        typename Prefix,
        typename Suffix,
        std::size_t... prefixIndices,
        typename... PrefixSteps,
        std::size_t... suffixIndices,
        typename... SuffixSteps>
    [[nodiscard]]
    constexpr step_storage<PrefixSteps..., SuffixSteps...> concat_impl(
        Prefix&& prefix,
        Suffix&& suffix,
        std::type_identity<basic_step_storage<std::index_sequence<prefixIndices...>, PrefixSteps...>> const /*tag*/,
        std::type_identity<basic_step_storage<std::index_sequence<suffixIndices...>, SuffixSteps...>> const /*tag*/)
    {
        return {
            {std::forward<Prefix>(prefix).step_slot<prefixIndices, PrefixSteps>::get()}...,
            {std::forward<Suffix>(suffix).step_slot<suffixIndices, SuffixSteps>::get()}...,
        };
    }

    /**
     * \brief Creates a new storage, containing the steps of `prefix` followed by the steps of `suffix`.
     */
    template <typename Prefix, typename Suffix>
    [[nodiscard]]
    constexpr auto concat(Prefix&& prefix, Suffix&& suffix)
    {
        return detail::concat_impl(
            std::forward<Prefix>(prefix),
            std::forward<Suffix>(suffix),
            std::type_identity<std::remove_cvref_t<Prefix>>{},
            std::type_identity<std::remove_cvref_t<Suffix>>{});
    }
}

#endif
