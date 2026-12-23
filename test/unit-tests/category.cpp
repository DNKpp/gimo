//          Copyright Dominic (DNKpp) Koepke 2025-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "test_commons.hpp"
#include "test_fakes.hpp"

#include <gimo/category.hpp>
#include <gimo/concepts.hpp>

#include <concepts>
#include <optional>
#include <string>
#include <utility>

namespace
{
    struct int_optional
        : public gimo::category::optional_like<int>
    {
    };

    struct ForeignTag
    {
    };
}

TEST_CASE(
    "category::is_a determines whether a tag is an instance of the given tag template or of one of its refinements.",
    "[concept]")
{
    using gimo::category::expected_like;
    using gimo::category::fallible;
    using gimo::category::is_a;
    using gimo::category::nullable;
    using gimo::category::optional_like;
    using gimo::category::status_like;

    SECTION("For nullable tags.")
    {
        STATIC_CHECK(is_a<nullable<int>, nullable>);
        STATIC_CHECK_FALSE(is_a<nullable<int>, optional_like>);
        STATIC_CHECK_FALSE(is_a<nullable<int>, fallible>);

        STATIC_CHECK(is_a<optional_like<int>, optional_like>);
        STATIC_CHECK(is_a<optional_like<int>, nullable>);
        STATIC_CHECK_FALSE(is_a<optional_like<int>, fallible>);
        STATIC_CHECK_FALSE(is_a<optional_like<int>, expected_like>);
    }

    SECTION("For fallible tags.")
    {
        STATIC_CHECK(is_a<fallible<int, long>, fallible>);
        STATIC_CHECK_FALSE(is_a<fallible<int, long>, nullable>);
        STATIC_CHECK_FALSE(is_a<fallible<int, long>, expected_like>);
        STATIC_CHECK_FALSE(is_a<fallible<void, long>, status_like>);

        STATIC_CHECK(is_a<expected_like<int, long>, expected_like>);
        STATIC_CHECK(is_a<expected_like<int, long>, fallible>);
        STATIC_CHECK_FALSE(is_a<expected_like<int, long>, status_like>);

        STATIC_CHECK(is_a<status_like<long>, status_like>);
        STATIC_CHECK(is_a<status_like<long>, fallible>);
        STATIC_CHECK_FALSE(is_a<status_like<long>, expected_like>);
        STATIC_CHECK_FALSE(is_a<status_like<long>, nullable>);
    }

    SECTION("For derived tags.")
    {
        STATIC_CHECK(is_a<int_optional, optional_like>);
        STATIC_CHECK(is_a<int_optional, nullable>);
        STATIC_CHECK_FALSE(is_a<int_optional, fallible>);
    }

    SECTION("For other types.")
    {
        STATIC_CHECK_FALSE(is_a<int, nullable>);
        STATIC_CHECK_FALSE(is_a<ForeignTag, nullable>);
    }
}

namespace dummy
{
    namespace
    {
        // Serves as base for most of the dummies below; its gimo::traits are always specialized explicitly.
        template <int id>
        struct Observable
        {
            int value{};
            std::string error{};
            bool engaged{};

            Observable() = default;

            explicit(false) constexpr Observable(std::nullopt_t const /*null*/) noexcept
            {
            }

            constexpr Observable& operator=(std::nullopt_t const /*null*/) noexcept
            {
                engaged = false;
                return *this;
            }

            [[nodiscard, maybe_unused]]
            friend constexpr bool operator==(Observable const& obj, std::nullopt_t const /*null*/) noexcept
            {
                return !obj.engaged;
            }
        };

        struct null_hook
        {
            static constexpr std::nullopt_t null{std::nullopt};
        };

        struct value_hook
        {
            template <typename Self>
            [[nodiscard]]
            static constexpr decltype(auto) value(Self&& self) noexcept
            {
                return (std::forward<Self>(self).value);
            }
        };

        struct error_hook
        {
            template <typename Self>
            [[nodiscard]]
            static constexpr decltype(auto) error(Self&& self) noexcept
            {
                return (std::forward<Self>(self).error);
            }
        };

        struct has_value_hook
        {
            template <typename Self>
            [[nodiscard]]
            static constexpr bool has_value(Self const& self) noexcept
            {
                return self.engaged;
            }
        };

        template <int id>
        struct from_value_hook
        {
            [[nodiscard]]
            static constexpr Observable<id> from_value(int const value) noexcept
            {
                Observable<id> obj{};
                obj.value = value;
                obj.engaged = true;

                return obj;
            }
        };

        template <int id>
        struct from_error_hook
        {
            [[nodiscard]]
            static Observable<id> from_error(std::string error) noexcept
            {
                Observable<id> obj{};
                obj.error = std::move(error);

                return obj;
            }
        };

        struct nullary_from_value_hook
        {
            template <typename Self = void>
            [[nodiscard]]
            static constexpr auto from_value() noexcept
            {
                return Observable<15>{};
            }
        };
    }
}

// The broken integrations; each one violates exactly one requirement.
template <>
struct gimo::traits<dummy::Observable<1>>
    : public dummy::null_hook,
      public dummy::value_hook
{
};

template <>
struct gimo::traits<dummy::Observable<2>>
    : public dummy::null_hook,
      public dummy::value_hook
{
    using category = ForeignTag;
};

template <>
struct gimo::traits<dummy::Observable<3>>
    : public dummy::null_hook
{
    using category = gimo::category::nullable<void>;
};

template <>
struct gimo::traits<dummy::Observable<4>>
    : public dummy::value_hook
{
    using category = gimo::category::nullable<int>;
};

template <>
struct gimo::traits<dummy::Observable<5>>
    : public dummy::value_hook
{
    using category = gimo::category::nullable<int>;
    static constexpr int null{0};
};

template <>
struct gimo::traits<dummy::Observable<6>>
    : public dummy::null_hook,
      public dummy::value_hook
{
    using category = gimo::category::nullable<long>;
};

template <>
struct gimo::traits<dummy::Observable<7>>
    : public dummy::null_hook,
      public dummy::value_hook
{
    using category = gimo::category::optional_like<int>;
};

template <>
struct gimo::traits<dummy::Observable<8>>
    : public dummy::value_hook,
      public dummy::error_hook
{
    using category = gimo::category::fallible<int, std::string>;
};

template <>
struct gimo::traits<dummy::Observable<9>>
    : public dummy::has_value_hook,
      public dummy::value_hook,
      public dummy::error_hook
{
    using category = gimo::category::fallible<int, long>;
};

template <>
struct gimo::traits<dummy::Observable<10>>
    : public dummy::has_value_hook,
      public dummy::value_hook,
      public dummy::error_hook
{
    using category = gimo::category::fallible<void, std::string>;
};

template <>
struct gimo::traits<dummy::Observable<11>>
    : public dummy::has_value_hook,
      public dummy::value_hook,
      public dummy::error_hook
{
    using category = gimo::category::fallible<long, std::string>;
};

template <>
struct gimo::traits<dummy::Observable<12>>
    : public dummy::has_value_hook,
      public dummy::error_hook
{
    using category = gimo::category::expected_like<void, std::string>;
};

template <>
struct gimo::traits<dummy::Observable<13>>
    : public dummy::has_value_hook,
      public dummy::value_hook,
      public dummy::error_hook,
      public dummy::from_value_hook<13>
{
    using category = gimo::category::expected_like<int, std::string>;
};

template <>
struct gimo::traits<dummy::Observable<14>>
    : public dummy::has_value_hook,
      public dummy::error_hook,
      public dummy::from_error_hook<14>
{
    using category = gimo::category::status_like<std::string>;
};

template <>
struct gimo::traits<dummy::Observable<15>>
    : public dummy::has_value_hook,
      public dummy::value_hook,
      public dummy::error_hook,
      public dummy::nullary_from_value_hook,
      public dummy::from_error_hook<15>
{
    using category = gimo::category::status_like<std::string>;
};

template <>
struct gimo::traits<dummy::Observable<16>>
    : public dummy::null_hook,
      public dummy::value_hook
{
    using category = gimo::category::nullable<int const>;
};

template <>
struct gimo::traits<dummy::Observable<17>>
    : public dummy::has_value_hook,
      public dummy::value_hook,
      public dummy::error_hook
{
    using category = gimo::category::fallible<int&, std::string>;
};

template <>
struct gimo::traits<dummy::Observable<18>>
    : public dummy::has_value_hook,
      public dummy::value_hook,
      public dummy::error_hook
{
    using category = gimo::category::fallible<int, std::string const>;
};

TEMPLATE_TEST_CASE(
    "Integrations, which break the promise of their category, are rejected.",
    "[concept]",
    dummy::Observable<1>,  // no category
    dummy::Observable<2>,  // no category tag
    dummy::Observable<3>,  // nullable with void value-type
    dummy::Observable<4>,  // nullable without null
    dummy::Observable<5>,  // null, which does not satisfy null_for
    dummy::Observable<6>,  // value is not of the declared value-type
    dummy::Observable<7>,  // optional_like without from_value
    dummy::Observable<8>,  // fallible without has_value
    dummy::Observable<9>,  // error is not of the declared error-type
    dummy::Observable<10>, // fallible with void value-type, but a readable value
    dummy::Observable<11>, // fallible, whose value is not of the declared value-type
    dummy::Observable<12>, // expected_like with void value-type
    dummy::Observable<13>, // expected_like without from_error
    dummy::Observable<14>, // status_like without nullary from_value
    dummy::Observable<15>, // status_like with a readable value
    dummy::Observable<16>, // nullable with a qualified value-type
    dummy::Observable<17>, // fallible with a qualified value-type
    dummy::Observable<18>) // fallible with a qualified error-type
{
    using gimo::category::fallible;
    using gimo::category::nullable;
    using gimo::detail::verified_as;

    STATIC_CHECK_FALSE(verified_as<TestType, nullable>);
    STATIC_CHECK_FALSE(verified_as<TestType, fallible>);
}

template <>
struct gimo::traits<dummy::Observable<20>>
    : public dummy::null_hook,
      public dummy::value_hook,
      public dummy::from_value_hook<20>
{
    using category = int_optional;
};

TEST_CASE(
    "Integrations may declare a tag, which is derived from one of the category tags.",
    "[concept]")
{
    using Optional = dummy::Observable<20>;

    STATIC_CHECK(gimo::optional_like<Optional>);
    STATIC_CHECK(gimo::nullable<Optional>);
    STATIC_CHECK(std::same_as<int_optional, gimo::detail::category_t<Optional>>);
}

namespace
{
    struct NonAssignable
    {
        NonAssignable(NonAssignable&&) = default;
        NonAssignable& operator=(NonAssignable&&) = delete;
    };

    struct NonMoveConstructible
    {
        NonMoveConstructible(NonMoveConstructible&&) = delete;
        NonMoveConstructible& operator=(NonMoveConstructible&&) = default;
    };

    struct CopyableWithoutMove
    {
        CopyableWithoutMove(CopyableWithoutMove const&) = default;
        CopyableWithoutMove& operator=(CopyableWithoutMove const&) = default;
    };
}

TEMPLATE_TEST_CASE_SIG(
    "Observables require the unqualified type to be movable.",
    "[concept]",
    ((bool expected, typename T), expected, T),
    (false, gimo::testing::NullableFake<NonAssignable>),
    (false, gimo::testing::NullableFake<NonMoveConstructible>),
    (true, gimo::testing::NullableFake<CopyableWithoutMove>))
{
    using gimo::category::nullable;
    using gimo::detail::verified_as;

    STATIC_CHECK(expected == verified_as<T, nullable>);
    STATIC_CHECK(expected == verified_as<T const, nullable>);
    STATIC_CHECK(expected == verified_as<T&, nullable>);
    STATIC_CHECK(expected == verified_as<T const&, nullable>);
    STATIC_CHECK(expected == verified_as<T&&, nullable>);
    STATIC_CHECK(expected == verified_as<T const&&, nullable>);
}

namespace dummy
{
    namespace
    {
        struct LvalueReadable
            : public Observable<22>
        {
            using Observable::Observable;

            constexpr LvalueReadable& operator=(std::nullopt_t const /*null*/) noexcept
            {
                engaged = false;
                return *this;
            }
        };
    }
}

template <>
struct gimo::traits<dummy::LvalueReadable>
    : public dummy::null_hook
{
    using category = gimo::category::nullable<int>;

    [[nodiscard]]
    static constexpr int& value(dummy::LvalueReadable& obj) noexcept
    {
        return obj.value;
    }

    [[nodiscard]]
    static constexpr int const& value(dummy::LvalueReadable const& obj) noexcept
    {
        return obj.value;
    }

    static void value(dummy::LvalueReadable&&) = delete;
    static void value(dummy::LvalueReadable const&&) = delete;
};

TEST_CASE(
    "The fundamental concepts depend on the value-category, as the type is used.",
    "[concept]")
{
    using gimo::category::nullable;
    using gimo::detail::verified_as;
    using T = dummy::LvalueReadable;

    STATIC_CHECK(gimo::nullable<T&>);
    STATIC_CHECK(gimo::nullable<T const&>);

    STATIC_CHECK_FALSE(verified_as<T, nullable>);
    STATIC_CHECK_FALSE(verified_as<T&&, nullable>);
    STATIC_CHECK_FALSE(verified_as<T const&&, nullable>);
}

TEMPLATE_TEST_CASE(
    "Observables may be their own error or value.",
    "[concept]",
    gimo::testing::as_lvalue_ref,
    gimo::testing::as_const_lvalue_ref,
    gimo::testing::as_rvalue_ref,
    gimo::testing::as_const_rvalue_ref)
{
    using SelfError = typename TestType::template type<gimo::testing::SelfErrorFake>;
    STATIC_CHECK(gimo::status_like<SelfError>);
    STATIC_CHECK(std::same_as<SelfError, gimo::detail::error_result_t<SelfError>>);

    using SelfValue = typename TestType::template type<gimo::testing::SelfValueFake>;
    STATIC_CHECK(gimo::optional_like<SelfValue>);
    STATIC_CHECK(std::same_as<SelfValue, gimo::detail::value_result_t<SelfValue>>);
}
