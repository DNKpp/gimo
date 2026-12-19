//          Copyright Dominic (DNKpp) Koepke 2025.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#pragma once

#include <concepts>
#include <optional>
#include <string>
#include <tuple>
#include <type_traits>
#include <utility>

#include <mimic++/mimic++.hpp>

#include "gimo/Common.hpp"
#include "gimo/algorithm/BasicAlgorithm.hpp"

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

    template <template <typename> typename ResultTemplate>
    struct BasicAlgorithmMockTraits
    {
        template <nullable Nullable>
        using output = ResultTemplate<std::remove_cvref_t<detail::value_result_t<Nullable>>>;

        template <nullable Nullable, typename Action>
        static constexpr bool is_applicable_on = true;

        template <typename Action, nullable Nullable, typename... Steps>
        inline static mimicpp::Mock<std::remove_cvref_t<output<Nullable>>(Action, Nullable, Steps...) const> on_value_{
            {"AlgorithmMock::on_value", 1u}
        };

        template <typename Action, nullable Nullable, typename... Steps>
        [[nodiscard]]
        static constexpr auto on_value(Action&& action, Nullable&& opt, Steps&&... steps)
        {
            return on_value_<Action&&, Nullable&&, Steps&&...>(
                std::forward<Action>(action),
                std::forward<Nullable>(opt),
                std::forward<Steps>(steps)...);
        }

        template <typename Action, nullable Nullable, typename... Steps>
        inline static mimicpp::Mock<std::remove_cvref_t<output<Nullable>>(Action, Nullable, Steps...) const> on_null_{
            {"AlgorithmMock::on_null", 1u}
        };

        template <typename Action, nullable Nullable, typename... Steps>
        [[nodiscard]]
        static constexpr auto on_null(Action&& action, Nullable&& opt, Steps&&... steps)
        {
            return on_null_<Action&&, Nullable&&, Steps&&...>(
                std::forward<Action>(action),
                std::forward<Nullable>(opt),
                std::forward<Steps>(steps)...);
        }
    };

    using AlgorithmMockTraits = BasicAlgorithmMockTraits<std::optional>;

    template <typename Action>
    using AlgorithmMock = BasicAlgorithm<AlgorithmMockTraits, Action>;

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
    MAKE_OVERLOADED_FACADE_EXT(                   \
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

    template <typename Value>
    class NullableFake
    {
    public:
        using value_type = Value;

        struct null_t
        {
            [[nodiscard]]
            friend constexpr bool operator==(NullableFake const& nullable, [[maybe_unused]] null_t const tag) noexcept
            {
                return !nullable;
            }
        };

        [[nodiscard]]
        explicit constexpr NullableFake([[maybe_unused]] null_t const tag) noexcept
        {
        }

        /**
         * \brief Constructs the value in-place from the given argument (like `std::optional`).
         * \details The value is directly constructed from the argument, so no additional copies or moves are introduced.
         * The exception-specification matches the value construction, so that failures (e.g. reported by watchers)
         * do not terminate the program.
         */
        template <typename Arg = Value>
            requires(!std::same_as<std::remove_cvref_t<Arg>, NullableFake>)
                 && (!std::same_as<std::remove_cvref_t<Arg>, null_t>)
                 && std::constructible_from<Value, Arg&&>
        [[nodiscard]]
        explicit constexpr NullableFake(Arg&& arg) noexcept(std::is_nothrow_constructible_v<Value, Arg&&>)
            : m_Value{std::in_place, std::forward<Arg>(arg)}
        {
        }

        [[nodiscard]]
        constexpr value_type& operator*() &
        {
            return m_Value.value();
        }

        [[nodiscard]]
        constexpr value_type const& operator*() const&
        {
            return m_Value.value();
        }

        [[nodiscard]]
        constexpr value_type&& operator*() &&
        {
            return std::move(m_Value).value();
        }

        [[nodiscard]]
        constexpr value_type const&& operator*() const&&
        {
            return std::move(m_Value).value();
        }

        [[nodiscard]]
        explicit constexpr operator bool() const noexcept
        {
            return m_Value.has_value();
        }

        [[nodiscard]]
        friend bool operator==(NullableFake const&, NullableFake const&) = default;

    private:
        std::optional<value_type> m_Value{};
    };

    template <typename Value>
    NullableFake(Value) -> NullableFake<Value>;

    template <typename Value, typename Error = std::string>
    class ExpectedFake
    {
    public:
        using value_type = Value;
        using error_type = Error;

        struct null_t
        {
            [[nodiscard]]
            friend constexpr bool operator==(ExpectedFake const& expected, [[maybe_unused]] null_t const tag) noexcept
            {
                return !expected;
            }
        };

        /**
         * \brief Constructs the value in-place from the given argument (like `std::expected`).
         * \details The value is directly constructed from the argument, so no additional copies or moves are introduced.
         * The exception-specification matches the value construction, so that failures (e.g. reported by watchers)
         * do not terminate the program.
         */
        template <typename Arg = Value>
            requires(!std::same_as<std::remove_cvref_t<Arg>, ExpectedFake>)
                 && std::constructible_from<Value, Arg&&>
        [[nodiscard]]
        explicit constexpr ExpectedFake(Arg&& arg) noexcept(std::is_nothrow_constructible_v<Value, Arg&&>)
            : m_Value{std::in_place, std::forward<Arg>(arg)}
        {
        }

        [[nodiscard]]
        static constexpr ExpectedFake from_error(error_type error) noexcept(std::is_nothrow_move_constructible_v<error_type>)
        {
            return ExpectedFake{error_tag{}, std::move(error)};
        }

        [[nodiscard]]
        constexpr value_type& operator*() &
        {
            return m_Value.value();
        }

        [[nodiscard]]
        constexpr value_type const& operator*() const&
        {
            return m_Value.value();
        }

        [[nodiscard]]
        constexpr value_type&& operator*() &&
        {
            return std::move(m_Value).value();
        }

        [[nodiscard]]
        constexpr value_type const&& operator*() const&&
        {
            return std::move(m_Value).value();
        }

        [[nodiscard]]
        constexpr error_type& error() &
        {
            return m_Error.value();
        }

        [[nodiscard]]
        constexpr error_type const& error() const&
        {
            return m_Error.value();
        }

        [[nodiscard]]
        constexpr error_type&& error() &&
        {
            return std::move(m_Error).value();
        }

        [[nodiscard]]
        constexpr error_type const&& error() const&&
        {
            return std::move(m_Error).value();
        }

        [[nodiscard]]
        explicit constexpr operator bool() const noexcept
        {
            return m_Value.has_value();
        }

        [[nodiscard]]
        friend bool operator==(ExpectedFake const&, ExpectedFake const&) = default;

    private:
        std::optional<value_type> m_Value{};
        std::optional<error_type> m_Error{};

        struct error_tag
        {
        };

        [[nodiscard]]
        explicit constexpr ExpectedFake([[maybe_unused]] error_tag const tag, error_type&& error) noexcept(std::is_nothrow_move_constructible_v<error_type>)
            : m_Error{std::in_place, std::move(error)}
        {
        }
    };

    template <typename Value>
    ExpectedFake(Value) -> ExpectedFake<Value>;
}

template <typename Value>
struct gimo::traits<gimo::testing::NullableFake<Value>>
{
    static constexpr typename testing::NullableFake<Value>::null_t null{};

    template <typename V>
    using rebind_value = testing::NullableFake<V>;
};

template <typename Value, typename Error>
struct gimo::traits<gimo::testing::ExpectedFake<Value, Error>>
{
    using expected = testing::ExpectedFake<Value, Error>;

    static constexpr expected::null_t null{};

    template <typename V>
    using rebind_value = testing::ExpectedFake<V, Error>;

    template <typename E>
    using rebind_error = testing::ExpectedFake<Value, E>;

    static constexpr testing::ExpectedFake<Value, Error> from_error(Error error)
    {
        return testing::ExpectedFake<Value, Error>::from_error(std::move(error));
    }
};
