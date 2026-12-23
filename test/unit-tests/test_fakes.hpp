//          Copyright Dominic (DNKpp) Koepke 2025-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#pragma once

#include <gimo/category.hpp>
#include <gimo/common.hpp>

#include <concepts>
#include <optional>
#include <string>
#include <type_traits>
#include <utility>

namespace gimo::testing
{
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

    /**
     * \brief A status, which is its own error (like `std::error_code`), but hands itself out by reference.
     * \details A moved-from object denotes success, so reading the state after the error has been consumed is noticed.
     */
    class SelfErrorFake
    {
    public:
        [[nodiscard]]
        SelfErrorFake() = default;

        [[nodiscard]]
        explicit SelfErrorFake(std::string message) noexcept
            : m_Content{std::move(message)}
        {
        }

        SelfErrorFake(SelfErrorFake const&) = default;
        SelfErrorFake& operator=(SelfErrorFake const&) = default;

        SelfErrorFake(SelfErrorFake&& other) noexcept
            : m_Content{std::exchange(other.m_Content, std::nullopt)}
        {
        }

        SelfErrorFake& operator=(SelfErrorFake&& other) noexcept
        {
            m_Content = std::exchange(other.m_Content, std::nullopt);

            return *this;
        }

        [[nodiscard]]
        SelfErrorFake& error() & noexcept
        {
            return *this;
        }

        [[nodiscard]]
        SelfErrorFake const& error() const& noexcept
        {
            return *this;
        }

        [[nodiscard]]
        SelfErrorFake&& error() && noexcept
        {
            return std::move(*this);
        }

        [[nodiscard]]
        SelfErrorFake const&& error() const&& noexcept
        {
            return std::move(*this);
        }

        [[nodiscard]]
        bool has_value() const noexcept
        {
            return !m_Content.has_value();
        }

        [[nodiscard]]
        friend bool operator==(SelfErrorFake const&, SelfErrorFake const&) = default;

    private:
        std::optional<std::string> m_Content{};
    };

    /**
     * \brief A nullable, which is its own value and hands itself out by reference.
     * \details A moved-from object is null, so reading the state after the value has been consumed is noticed.
     */
    class SelfValueFake
    {
    public:
        struct null_t
        {
        };

        [[nodiscard]]
        explicit SelfValueFake(null_t const /*tag*/) noexcept
        {
        }

        SelfValueFake& operator=(null_t const /*tag*/) noexcept
        {
            m_Content.reset();

            return *this;
        }

        [[nodiscard]]
        explicit SelfValueFake(std::string content) noexcept
            : m_Content{std::move(content)}
        {
        }

        SelfValueFake(SelfValueFake const&) = default;
        SelfValueFake& operator=(SelfValueFake const&) = default;

        SelfValueFake(SelfValueFake&& other) noexcept
            : m_Content{std::exchange(other.m_Content, std::nullopt)}
        {
        }

        SelfValueFake& operator=(SelfValueFake&& other) noexcept
        {
            m_Content = std::exchange(other.m_Content, std::nullopt);

            return *this;
        }

        [[nodiscard]]
        SelfValueFake& operator*() & noexcept
        {
            return *this;
        }

        [[nodiscard]]
        SelfValueFake const& operator*() const& noexcept
        {
            return *this;
        }

        [[nodiscard]]
        SelfValueFake&& operator*() && noexcept
        {
            return std::move(*this);
        }

        [[nodiscard]]
        SelfValueFake const&& operator*() const&& noexcept
        {
            return std::move(*this);
        }

        [[nodiscard]]
        friend bool operator==(SelfValueFake const&, SelfValueFake const&) = default;

        [[nodiscard]]
        friend bool operator==(SelfValueFake const& nullable, null_t const /*tag*/) noexcept
        {
            return !nullable.m_Content.has_value();
        }

    private:
        std::optional<std::string> m_Content{};
    };
}

template <>
struct gimo::traits<gimo::testing::SelfErrorFake>
{
    using category = gimo::category::status_like<testing::SelfErrorFake>;

    [[nodiscard]]
    static testing::SelfErrorFake from_value() noexcept
    {
        return testing::SelfErrorFake{};
    }

    [[nodiscard]]
    static testing::SelfErrorFake from_error(testing::SelfErrorFake error) noexcept
    {
        return error;
    }
};

template <>
struct gimo::traits<gimo::testing::SelfValueFake>
{
    using category = gimo::category::optional_like<testing::SelfValueFake>;

    static constexpr testing::SelfValueFake::null_t null{};

    [[nodiscard]]
    static testing::SelfValueFake from_value(testing::SelfValueFake value) noexcept
    {
        return value;
    }
};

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
