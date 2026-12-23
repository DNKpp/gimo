//          Copyright Dominic (DNKpp) Koepke 2025-2026.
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
#include "gimo/Concepts.hpp"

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

    template <typename Value>
    class NullableFake
    {
    public:
        using value_type = Value;

        struct null_t
        {
            [[nodiscard]]
            friend constexpr bool operator==(NullableFake const& nullable, null_t const /*tag*/) noexcept
            {
                return !nullable;
            }
        };

        [[nodiscard]]
        explicit constexpr NullableFake(null_t const /*tag*/) noexcept
        {
        }

        constexpr NullableFake& operator=(null_t const /*tag*/) noexcept
        {
            m_Value.reset();

            return *this;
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

    /**
     * \brief A plain nullable (like a pointer), which can not be created from a value.
     * \details It is copyable, if its value-type is (e.g. `PlainNullableFake<std::unique_ptr<int>>` is move-only, like `std::unique_ptr`).
     */
    template <typename Value>
    class PlainNullableFake
    {
    public:
        using value_type = Value;

        struct null_t
        {
            [[nodiscard]]
            friend constexpr bool operator==(PlainNullableFake const& nullable, null_t const /*tag*/) noexcept
            {
                return !nullable;
            }
        };

        [[nodiscard]]
        explicit constexpr PlainNullableFake(null_t const /*tag*/) noexcept
        {
        }

        constexpr PlainNullableFake& operator=(null_t const /*tag*/) noexcept
        {
            m_Value.reset();

            return *this;
        }

        /**
         * \brief Constructs the value in-place from the given argument (like `std::optional`).
         * \details The value is directly constructed from the argument, so no additional copies or moves are introduced.
         * The exception-specification matches the value construction, so that failures (e.g. reported by watchers)
         * do not terminate the program.
         */
        template <typename Arg = Value>
            requires(!std::same_as<std::remove_cvref_t<Arg>, PlainNullableFake>)
                 && (!std::same_as<std::remove_cvref_t<Arg>, null_t>)
                 && std::constructible_from<Value, Arg&&>
        [[nodiscard]]
        explicit constexpr PlainNullableFake(Arg&& arg) noexcept(std::is_nothrow_constructible_v<Value, Arg&&>)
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
        friend bool operator==(PlainNullableFake const&, PlainNullableFake const&) = default;

    private:
        std::optional<value_type> m_Value{};
    };

    template <typename Value, typename Error = std::string>
    class ExpectedFake
    {
    public:
        using value_type = Value;
        using error_type = Error;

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
        constexpr bool has_value() const noexcept
        {
            return m_Value.has_value();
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
        explicit constexpr ExpectedFake(error_tag const /*tag*/, error_type&& error) noexcept(std::is_nothrow_move_constructible_v<error_type>)
            : m_Error{std::in_place, std::move(error)}
        {
        }
    };

    template <typename Value>
    ExpectedFake(Value) -> ExpectedFake<Value>;

    template <typename Error>
    class ExpectedFake<void, Error>
    {
    public:
        using error_type = Error;

        [[nodiscard]]
        constexpr ExpectedFake() noexcept = default;

        [[nodiscard]]
        static constexpr ExpectedFake from_error(error_type error)
        {
            ExpectedFake expected{};
            expected.m_Error.emplace(std::move(error));

            return expected;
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
        constexpr bool has_value() const noexcept
        {
            return !m_Error.has_value();
        }

        [[nodiscard]]
        explicit constexpr operator bool() const noexcept
        {
            return !m_Error.has_value();
        }

        [[nodiscard]]
        friend bool operator==(ExpectedFake const&, ExpectedFake const&) = default;

    private:
        std::optional<error_type> m_Error{};
    };
}

template <typename Value>
struct gimo::traits<gimo::testing::NullableFake<Value>>
{
    using category = gimo::category::optional_like<Value>;

    static constexpr typename testing::NullableFake<Value>::null_t null{};

    template <typename V>
    using rebind_value = testing::NullableFake<V>;

    template <typename V>
        requires std::constructible_from<testing::NullableFake<Value>, V&&>
    [[nodiscard]]
    static constexpr testing::NullableFake<Value> from_value(V&& value) noexcept(std::is_nothrow_constructible_v<testing::NullableFake<Value>, V&&>)
    {
        return testing::NullableFake<Value>{std::forward<V>(value)};
    }
};

template <typename Value>
struct gimo::traits<gimo::testing::PlainNullableFake<Value>>
{
    using category = gimo::category::nullable<Value>;

    static constexpr typename testing::PlainNullableFake<Value>::null_t null{};
};

template <typename Value, typename Error>
struct gimo::traits<gimo::testing::ExpectedFake<Value, Error>>
{
    using category = gimo::category::expected_like<Value, Error>;
    using expected = testing::ExpectedFake<Value, Error>;

    template <typename V>
    using rebind_value = testing::ExpectedFake<V, Error>;

    template <typename E>
    using rebind_error = testing::ExpectedFake<Value, E>;

    template <typename V>
        requires std::constructible_from<expected, V&&>
    [[nodiscard]]
    static constexpr expected from_value(V&& value) noexcept(std::is_nothrow_constructible_v<expected, V&&>)
    {
        return expected{std::forward<V>(value)};
    }

    static constexpr testing::ExpectedFake<Value, Error> from_error(Error error)
    {
        return testing::ExpectedFake<Value, Error>::from_error(std::move(error));
    }
};

template <typename Error>
struct gimo::traits<gimo::testing::ExpectedFake<void, Error>>
{
    using category = gimo::category::status_like<Error>;
    using expected = testing::ExpectedFake<void, Error>;

    template <typename V>
    using rebind_value = testing::ExpectedFake<V, Error>;

    template <typename E>
    using rebind_error = testing::ExpectedFake<void, E>;

    [[nodiscard]]
    static constexpr expected from_value() noexcept
    {
        return expected{};
    }

    static constexpr expected from_error(Error error)
    {
        return expected::from_error(std::move(error));
    }
};
