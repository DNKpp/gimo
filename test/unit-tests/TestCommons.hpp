//          Copyright Dominic (DNKpp) Koepke 2025-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#pragma once

#include <tuple>
#include <type_traits>

#include <mimic++/mimic++.hpp>

#include "gimo/Common.hpp"
#include "gimo/Concepts.hpp"

#include "TestFakes.hpp"

namespace gimo::testing
{
    struct as_lvalue_ref
    {
        template <typename T>
        using type = std::remove_cvref_t<T>&;

        template <typename T>
        [[nodiscard]]
        static constexpr type<T> cast(T& obj) noexcept
        {
            return static_cast<type<T>>(obj);
        }
    };

    struct as_const_lvalue_ref
    {
        template <typename T>
        using type = std::remove_cvref_t<T> const&;

        template <typename T>
        [[nodiscard]]
        static constexpr type<T> cast(T& obj) noexcept
        {
            return static_cast<type<T>>(obj);
        }
    };

    struct as_rvalue_ref
    {
        template <typename T>
        using type = std::remove_cvref_t<T>&&;

        template <typename T>
        [[nodiscard]]
        static constexpr type<T> cast(T&& obj) noexcept
        {
            return static_cast<type<T>>(obj);
        }
    };

    struct as_const_rvalue_ref
    {
        template <typename T>
        using type = std::remove_cvref_t<T> const&&;

        template <typename T>
        [[nodiscard]]
        static constexpr type<T> cast(T&& obj) noexcept
        {
            return static_cast<type<T>>(obj);
        }
    };

    using with_qualification_list = std::tuple<
        as_lvalue_ref,
        as_const_lvalue_ref,
        as_rvalue_ref,
        as_const_rvalue_ref>;

    /**
     * \brief Simple value-type, whose move-operations may throw.
     * \details Watcher-violations are reported via exceptions, thus the move-operations must not be `noexcept`.
     * Otherwise, a violation would terminate the whole test-run instead of just failing the affected test-case.
     */
    struct TrackedValue
    {
        int value{};

        // Intentionally not `constexpr`, as `mimicpp::Watched` inherits this constructor, but its watchers can not be
        // constructed in constant expressions (msvc rejects such a constructor with C3615).
        [[nodiscard]]
        explicit TrackedValue(int const v) noexcept
            : value{v}
        {
        }

        TrackedValue(TrackedValue const&) = default;
        TrackedValue& operator=(TrackedValue const&) = default;
        TrackedValue(TrackedValue&&) noexcept(false) = default;
        TrackedValue& operator=(TrackedValue&&) noexcept(false) = default;
    };

    /**
     * \brief Value-type, which reports each move-construction and -assignment to the mimic++ framework.
     * \details Each move must be matched by a previously created relocation-expectation (`expect_relocate()`);
     * otherwise, the test-case fails. Expectations travel with the moved object, thus a chain of moves can be
     * tracked by an expectation on the original object.
     * Copies are not reported; a copy is a fresh instance without any expectations.
     */
    using Tracked = mimicpp::Watched<TrackedValue, mimicpp::RelocationWatcher>;

    /**
     * \brief Stands in for all steps after the next one, as these are only passed on.
     */
    struct RemainingSteps
    {
    };

#define GIMO_TESTING_STEP_OVERLOADS(nullable_type)              \
    ADD_OVERLOAD(Result, (nullable_type, Steps&&), &),          \
        ADD_OVERLOAD(Result, (nullable_type, Steps&&), const&), \
        ADD_OVERLOAD(Result, (nullable_type, Steps&&), &&),     \
        ADD_OVERLOAD(Result, (nullable_type, Steps&&), const&&)

#define GIMO_TESTING_MAKE_STEP_MOCK(target_name, fn_name) \
    MAKE_OVERLOADED_FACADE_EXT(                           \
        ::mimicpp::facade::mock_as_member,                \
        target_name,                                      \
        fn_name,                                          \
        ,                                                 \
        GIMO_TESTING_STEP_OVERLOADS(Nullable&),           \
        GIMO_TESTING_STEP_OVERLOADS(Nullable const&),     \
        GIMO_TESTING_STEP_OVERLOADS(Nullable&&),          \
        GIMO_TESTING_STEP_OVERLOADS(Nullable const&&))

    /**
     * \brief Mocks a whole pipeline step, independent of `BasicAlgorithm`.
     * \tparam Result The result-type of the step.
     * \tparam Nullable The (unqualified) nullable type, which is passed on by the previous step.
     * \tparam Steps The type of the remaining steps, including its value-category.
     * \details Each entry point has its own mock, so it can be verified whether the previous step
     * passes on a known (`on_value_`, `on_null_`) or an unknown state (`on_unknown_`).
     */
    template <typename Result, nullable Nullable, typename Steps = RemainingSteps&>
    class StepMock
    {
    public:
        GIMO_TESTING_MAKE_STEP_MOCK(on_value_, on_value);
        GIMO_TESTING_MAKE_STEP_MOCK(on_null_, on_null);
        GIMO_TESTING_MAKE_STEP_MOCK(on_unknown_, operator());
    };

#undef GIMO_TESTING_MAKE_STEP_MOCK
#undef GIMO_TESTING_STEP_OVERLOADS
}
