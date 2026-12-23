//          Copyright Dominic (DNKpp) Koepke 2025-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "gimo/Concepts.hpp"
#include "gimo/algorithm/Common.hpp"

#include "TestCommons.hpp"

#include <optional>
#include <string>
#include <string_view>

TEMPLATE_TEST_CASE_SIG(
    "nullable determines whether the specified type satisfies the requirements.",
    "[concept]",
    ((bool expected, typename T), expected, T),
    (false, int),
    (false, std::nullopt_t),
    (true, gimo::testing::NullableFake<int>),
    (false, gimo::testing::ExpectedFake<int>))
{
    STATIC_CHECK(expected == gimo::nullable<T>);
    STATIC_CHECK(expected == gimo::nullable<T const>);
    STATIC_CHECK(expected == gimo::nullable<T&>);
    STATIC_CHECK(expected == gimo::nullable<T const&>);
    STATIC_CHECK(expected == gimo::nullable<T&&>);
    STATIC_CHECK(expected == gimo::nullable<T const&&>);
}

TEMPLATE_TEST_CASE_SIG(
    "expected_like determines whether the specified type satisfies the requirements.",
    "[concept]",
    ((bool expected, typename T), expected, T),
    (false, int),
    (false, std::nullopt_t),
    (false, gimo::testing::NullableFake<int>),
    (true, gimo::testing::ExpectedFake<int>))
{
    STATIC_CHECK(expected == gimo::expected_like<T>);
    STATIC_CHECK(expected == gimo::expected_like<T const>);
    STATIC_CHECK(expected == gimo::expected_like<T&>);
    STATIC_CHECK(expected == gimo::expected_like<T const&>);
    STATIC_CHECK(expected == gimo::expected_like<T&&>);
    STATIC_CHECK(expected == gimo::expected_like<T const&&>);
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
    using gimo::next::category::nullable;
    using gimo::next::detail::verified_as;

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
        struct ADLTester
        {
        };

        [[nodiscard]]
        constexpr int value(ADLTester const& /*opt*/)
        {
            return 1337;
        }

        [[nodiscard]]
        constexpr std::string_view error(ADLTester const& /*opt*/)
        {
            return "Error";
        }
    }
}

TEST_CASE(
    "value customization point supports ADL.",
    "[customization-point]")
{
    constexpr dummy::ADLTester test{};

    STATIC_CHECK(1337 == gimo::next::detail::value(test));
}

TEST_CASE(
    "forward_error customization point supports ADL.",
    "[customization-point]")
{
    constexpr dummy::ADLTester test{};

    STATIC_CHECK("Error" == gimo::next::detail::error(test));
}

namespace dummy
{
    namespace
    {
        struct TraitCPTester
        {
            [[nodiscard]]
            constexpr int operator*() const
            {
                return 42;
            }

            [[nodiscard]]
            constexpr std::string_view error() const
            {
                return "Member error.";
            }
        };
    }
}

template <>
struct gimo::traits<dummy::TraitCPTester>
{
    static constexpr int value(dummy::TraitCPTester const& /*obj*/)
    {
        return 1337;
    }

    static constexpr std::string_view error(dummy::TraitCPTester const& /*obj*/)
    {
        return "Error";
    }
};

TEST_CASE(
    "value customization point supports trait definition.",
    "[customization-point]")
{
    constexpr dummy::TraitCPTester test{};

    STATIC_CHECK(1337 == gimo::next::detail::value(test));
}

TEST_CASE(
    "error customization point supports trait definition.",
    "[customization-point]")
{
    constexpr dummy::TraitCPTester test{};

    STATIC_CHECK("Error" == gimo::next::detail::error(test));
}

namespace
{
    struct DirectlyConstructibleNullable
    {
        struct null_t
        {
            [[nodiscard, maybe_unused]]
            friend constexpr bool operator==(DirectlyConstructibleNullable const& /*nullable*/, null_t const /*tag*/) noexcept
            {
                return true;
            }

            [[nodiscard, maybe_unused]]
            explicit(false) constexpr operator DirectlyConstructibleNullable() const noexcept
            {
                return DirectlyConstructibleNullable{-1};
            }
        };

        explicit constexpr DirectlyConstructibleNullable(int const value) noexcept
            : value{value}
        {
        }

        int value;

        [[nodiscard]]
        constexpr int const& operator*() const noexcept
        {
            return value;
        }
    };

}

template <>
struct gimo::traits<DirectlyConstructibleNullable>
{
    using category = next::category::nullable<int>;
    static constexpr DirectlyConstructibleNullable::null_t null{};
};

static_assert(gimo::nullable<DirectlyConstructibleNullable>);

TEST_CASE(
    "constructible_from_value ignores constructors, when the traits do not provide from_value.",
    "[customization-point]")
{
    STATIC_REQUIRE(std::constructible_from<DirectlyConstructibleNullable, int>);
    STATIC_CHECK_FALSE(gimo::next::constructible_from_value<DirectlyConstructibleNullable, int>);
}

namespace
{
    struct IndirectlyConstructibleNullable
    {
        struct null_t
        {
            [[nodiscard, maybe_unused]]
            explicit(false) constexpr operator IndirectlyConstructibleNullable() const noexcept
            {
                return IndirectlyConstructibleNullable{};
            }
        };

        [[nodiscard, maybe_unused]]
        friend constexpr bool operator==(IndirectlyConstructibleNullable const& nullable, null_t const /*tag*/) noexcept
        {
            return !nullable.m_HasValue;
        }

        static constexpr IndirectlyConstructibleNullable Make(int const value)
        {
            IndirectlyConstructibleNullable obj{};
            obj.m_HasValue = true;
            obj.m_Value = value;

            return obj;
        }

        [[nodiscard]]
        constexpr int const& operator*() const noexcept
        {
            return m_Value;
        }

    private:
        bool m_HasValue{false};
        int m_Value{};

        IndirectlyConstructibleNullable() = default;
    };

}

template <>
struct gimo::traits<IndirectlyConstructibleNullable>
{
    using category = next::category::nullable<int>;
    static constexpr IndirectlyConstructibleNullable::null_t null{};

    [[nodiscard]]
    static constexpr IndirectlyConstructibleNullable from_value(int const value)
    {
        return IndirectlyConstructibleNullable::Make(value);
    }
};

static_assert(gimo::nullable<IndirectlyConstructibleNullable>);

TEST_CASE(
    "detail::construct_from_value uses the trait definition.",
    "[customization-point]")
{
    STATIC_CHECK(gimo::next::constructible_from_value<IndirectlyConstructibleNullable, int>);
    constexpr auto obj = gimo::next::detail::construct_from_value<IndirectlyConstructibleNullable>(42);

    STATIC_CHECK(42 == *obj);
}

TEMPLATE_TEST_CASE(
    "Rebinding always yields a type for the unqualified value or error.",
    "[customization-point]",
    int,
    int const,
    int&,
    int const&,
    int&&,
    int const&&)
{
    using gimo::testing::ExpectedFake;
    using gimo::testing::NullableFake;

    STATIC_CHECK(std::same_as<NullableFake<int>, gimo::rebind_value_t<NullableFake<float>, TestType>>);
    STATIC_CHECK(gimo::rebindable_value_to<NullableFake<float>, TestType>);

    STATIC_CHECK(std::same_as<ExpectedFake<float, int>, gimo::rebind_error_t<ExpectedFake<float>, TestType>>);
    STATIC_CHECK(gimo::rebindable_error_to<ExpectedFake<float>, TestType>);
}

TEST_CASE(
    "Observables are only constructible from exactly their value- or error-type.",
    "[customization-point]")
{
    using gimo::next::constructible_from_error;
    using gimo::next::constructible_from_value;
    using gimo::testing::ExpectedFake;
    using gimo::testing::NullableFake;

    using T = ExpectedFake<std::string, std::string>;
    STATIC_CHECK(constructible_from_value<T, std::string>);
    STATIC_CHECK(constructible_from_value<T, std::string&>);
    STATIC_CHECK(constructible_from_value<T, std::string const&>);
    STATIC_CHECK_FALSE(constructible_from_value<T, char const*>);
    STATIC_CHECK(constructible_from_error<T, std::string>);
    STATIC_CHECK(constructible_from_error<T, std::string&>);
    STATIC_CHECK(constructible_from_error<T, std::string const&>);
    STATIC_CHECK_FALSE(constructible_from_error<T, char const*>);

    using View = ExpectedFake<std::string_view, std::string_view>;
    STATIC_CHECK_FALSE(constructible_from_value<View, std::string>);
    STATIC_CHECK_FALSE(constructible_from_error<View, std::string>);

    STATIC_CHECK_FALSE(constructible_from_value<NullableFake<NullableFake<int>>, int>);
}

TEST_CASE(
    "Fallibles with a void value-type are constructible from value, if their traits provide a nullary from_value.",
    "[customization-point]")
{
    using gimo::next::constructible_from_value;
    using gimo::testing::ExpectedFake;
    using gimo::testing::NullableFake;

    STATIC_CHECK(constructible_from_value<ExpectedFake<void>, void>);

    STATIC_CHECK_FALSE(constructible_from_value<ExpectedFake<void>, int>);
    STATIC_CHECK_FALSE(constructible_from_value<NullableFake<int>, void>);

    constexpr auto fallible = gimo::next::detail::construct_from_value<ExpectedFake<void>>();
    STATIC_CHECK(std::same_as<ExpectedFake<void> const, decltype(fallible)>);
    STATIC_CHECK(fallible);
}

TEMPLATE_TEST_CASE_SIG(
    "observable determines whether the specified type satisfies the requirements.",
    "[concept]",
    ((bool expected, typename T), expected, T),
    (false, int),
    (false, std::nullopt_t),
    (true, gimo::testing::NullableFake<int>),
    (true, gimo::testing::ExpectedFake<int>),
    (true, gimo::testing::ExpectedFake<void>))
{
    STATIC_CHECK(expected == gimo::observable<T>);
    STATIC_CHECK(expected == gimo::observable<T const>);
    STATIC_CHECK(expected == gimo::observable<T&>);
    STATIC_CHECK(expected == gimo::observable<T const&>);
    STATIC_CHECK(expected == gimo::observable<T&&>);
    STATIC_CHECK(expected == gimo::observable<T const&&>);
}

TEMPLATE_TEST_CASE_SIG(
    "fallible determines whether the specified type satisfies the requirements.",
    "[concept]",
    ((bool expected, typename T), expected, T),
    (false, int),
    (false, gimo::testing::NullableFake<int>),
    (true, gimo::testing::ExpectedFake<int>),
    (true, gimo::testing::ExpectedFake<void>))
{
    STATIC_CHECK(expected == gimo::fallible<T>);
    STATIC_CHECK(expected == gimo::fallible<T const>);
    STATIC_CHECK(expected == gimo::fallible<T&>);
    STATIC_CHECK(expected == gimo::fallible<T const&>);
    STATIC_CHECK(expected == gimo::fallible<T&&>);
    STATIC_CHECK(expected == gimo::fallible<T const&&>);
}

TEMPLATE_TEST_CASE_SIG(
    "optional_like determines whether the specified type satisfies the requirements.",
    "[concept]",
    ((bool expected, typename T), expected, T),
    (false, int),
    (true, gimo::testing::NullableFake<int>),
    (false, gimo::testing::ExpectedFake<int>),
    (false, gimo::testing::ExpectedFake<void>))
{
    STATIC_CHECK(expected == gimo::optional_like<T>);
    STATIC_CHECK(expected == gimo::optional_like<T const>);
    STATIC_CHECK(expected == gimo::optional_like<T&>);
    STATIC_CHECK(expected == gimo::optional_like<T const&>);
    STATIC_CHECK(expected == gimo::optional_like<T&&>);
    STATIC_CHECK(expected == gimo::optional_like<T const&&>);
}

TEMPLATE_TEST_CASE_SIG(
    "status_like determines whether the specified type satisfies the requirements.",
    "[concept]",
    ((bool expected, typename T), expected, T),
    (false, int),
    (false, gimo::testing::NullableFake<int>),
    (false, gimo::testing::ExpectedFake<int>),
    (true, gimo::testing::ExpectedFake<void>))
{
    STATIC_CHECK(expected == gimo::status_like<T>);
    STATIC_CHECK(expected == gimo::status_like<T const>);
    STATIC_CHECK(expected == gimo::status_like<T&>);
    STATIC_CHECK(expected == gimo::status_like<T const&>);
    STATIC_CHECK(expected == gimo::status_like<T&&>);
    STATIC_CHECK(expected == gimo::status_like<T const&&>);
}

namespace
{
    struct int_optional
        : public gimo::next::category::optional_like<int>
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
    using gimo::next::category::expected_like;
    using gimo::next::category::fallible;
    using gimo::next::category::is_a;
    using gimo::next::category::nullable;
    using gimo::next::category::optional_like;
    using gimo::next::category::status_like;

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
    using category = next::category::nullable<void>;
};

template <>
struct gimo::traits<dummy::Observable<4>>
    : public dummy::value_hook
{
    using category = next::category::nullable<int>;
};

template <>
struct gimo::traits<dummy::Observable<5>>
    : public dummy::value_hook
{
    using category = next::category::nullable<int>;
    static constexpr int null{0};
};

template <>
struct gimo::traits<dummy::Observable<6>>
    : public dummy::null_hook,
      public dummy::value_hook
{
    using category = next::category::nullable<long>;
};

template <>
struct gimo::traits<dummy::Observable<7>>
    : public dummy::null_hook,
      public dummy::value_hook
{
    using category = next::category::optional_like<int>;
};

template <>
struct gimo::traits<dummy::Observable<8>>
    : public dummy::value_hook,
      public dummy::error_hook
{
    using category = next::category::fallible<int, std::string>;
};

template <>
struct gimo::traits<dummy::Observable<9>>
    : public dummy::has_value_hook,
      public dummy::value_hook,
      public dummy::error_hook
{
    using category = next::category::fallible<int, long>;
};

template <>
struct gimo::traits<dummy::Observable<10>>
    : public dummy::has_value_hook,
      public dummy::value_hook,
      public dummy::error_hook
{
    using category = next::category::fallible<void, std::string>;
};

template <>
struct gimo::traits<dummy::Observable<11>>
    : public dummy::has_value_hook,
      public dummy::value_hook,
      public dummy::error_hook
{
    using category = next::category::fallible<long, std::string>;
};

template <>
struct gimo::traits<dummy::Observable<12>>
    : public dummy::has_value_hook,
      public dummy::error_hook
{
    using category = next::category::expected_like<void, std::string>;
};

template <>
struct gimo::traits<dummy::Observable<13>>
    : public dummy::has_value_hook,
      public dummy::value_hook,
      public dummy::error_hook,
      public dummy::from_value_hook<13>
{
    using category = next::category::expected_like<int, std::string>;
};

template <>
struct gimo::traits<dummy::Observable<14>>
    : public dummy::has_value_hook,
      public dummy::error_hook,
      public dummy::from_error_hook<14>
{
    using category = next::category::status_like<std::string>;
};

template <>
struct gimo::traits<dummy::Observable<15>>
    : public dummy::has_value_hook,
      public dummy::value_hook,
      public dummy::error_hook,
      public dummy::nullary_from_value_hook,
      public dummy::from_error_hook<15>
{
    using category = next::category::status_like<std::string>;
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
    dummy::Observable<15>) // status_like with a readable value
{
    using gimo::next::category::fallible;
    using gimo::next::category::nullable;
    using gimo::next::detail::verified_as;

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
    STATIC_CHECK(std::same_as<int_optional, gimo::next::detail::category_t<Optional>>);
}

namespace dummy
{
    namespace
    {
        struct MemberTester
        {
            [[nodiscard]]
            constexpr int operator*() const
            {
                return 42;
            }

            [[nodiscard]]
            constexpr std::string_view error() const
            {
                return "Member error.";
            }
        };
    }
}

TEST_CASE(
    "value and error customization points support members.",
    "[customization-point]")
{
    constexpr dummy::MemberTester test{};

    STATIC_CHECK(42 == gimo::next::detail::value(test));
    STATIC_CHECK("Member error." == gimo::next::detail::error(test));
}

namespace dummy
{
    namespace
    {
        struct TraitHasValue
        {
            [[nodiscard]]
            constexpr bool has_value() const noexcept
            {
                return false;
            }
        };

        struct MemberHasValue
        {
            [[nodiscard]]
            constexpr bool has_value() const noexcept
            {
                return true;
            }
        };

        struct ADLHasValue
        {
            [[nodiscard]]
            friend constexpr bool has_value(ADLHasValue const& /*obj*/) noexcept
            {
                return true;
            }
        };
    }
}

// The traits take precedence over the member.
template <>
struct gimo::traits<dummy::TraitHasValue>
{
    using category = next::category::fallible<void, int>;

    [[nodiscard]]
    static constexpr bool has_value(dummy::TraitHasValue const& /*obj*/) noexcept
    {
        return true;
    }
};

template <>
struct gimo::traits<dummy::MemberHasValue>
{
    using category = next::category::fallible<void, int>;
};

template <>
struct gimo::traits<dummy::ADLHasValue>
{
    using category = next::category::fallible<void, int>;
};

TEMPLATE_TEST_CASE(
    "has_value customization point supports traits, members and ADL (in that priority).",
    "[customization-point]",
    dummy::TraitHasValue,
    dummy::MemberHasValue,
    dummy::ADLHasValue)
{
    constexpr TestType test{};

    STATIC_CHECK(gimo::next::detail::has_value_testable<TestType>);
    STATIC_CHECK(gimo::next::detail::has_value(test));
}

TEST_CASE(
    "value_t and error_t yield the types declared by the category.",
    "[concept]")
{
    using gimo::next::detail::error_t;
    using gimo::next::detail::value_t;
    using gimo::testing::ExpectedFake;
    using gimo::testing::NullableFake;

    STATIC_CHECK(std::same_as<int, value_t<NullableFake<int>>>);
    STATIC_CHECK(std::same_as<int, value_t<NullableFake<int> const&>>);
    STATIC_CHECK(std::same_as<int, value_t<ExpectedFake<int, long>&&>>);
    STATIC_CHECK(std::same_as<long, error_t<ExpectedFake<int, long>>>);
    STATIC_CHECK(std::is_void_v<value_t<ExpectedFake<void>>>);
    STATIC_CHECK(std::same_as<std::string, error_t<ExpectedFake<void>>>);
    STATIC_CHECK(std::same_as<int, value_t<dummy::Observable<20>>>);
}

namespace dummy
{
    namespace
    {
        struct StrayHasValue
            : public Observable<21>
        {
            using Observable::Observable;

            constexpr StrayHasValue& operator=(std::nullopt_t const /*null*/) noexcept
            {
                engaged = false;
                return *this;
            }

            [[nodiscard]]
            constexpr bool has_value() const noexcept
            {
                return true;
            }
        };
    }
}

template <>
struct gimo::traits<dummy::StrayHasValue>
    : public dummy::null_hook,
      public dummy::value_hook
{
    using category = next::category::nullable<int>;
};

TEST_CASE(
    "The value-state is tested in accordance to the declared category.",
    "[concept]")
{
    SECTION("A nullable is compared with its null, even if it provides a has_value.")
    {
        dummy::StrayHasValue const nullable{std::nullopt};

        CHECK_FALSE(gimo::next::detail::has_value(nullable));
    }

    SECTION("A fallible is tested via its has_value.")
    {
        using gimo::testing::ExpectedFake;

        STATIC_CHECK(gimo::next::detail::has_value(ExpectedFake<int>{42}));
        CHECK_FALSE(gimo::next::detail::has_value(ExpectedFake<int>::from_error("An error.")));
    }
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
    using category = next::category::nullable<int>;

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
    using gimo::next::category::nullable;
    using gimo::next::detail::verified_as;
    using T = dummy::LvalueReadable;

    STATIC_CHECK(gimo::nullable<T&>);
    STATIC_CHECK(gimo::nullable<T const&>);

    STATIC_CHECK_FALSE(verified_as<T, nullable>);
    STATIC_CHECK_FALSE(verified_as<T&&, nullable>);
    STATIC_CHECK_FALSE(verified_as<T const&&, nullable>);
}

namespace
{
    struct NullDummy
    {
    };

    struct NullConstructible
    {
        explicit(false) constexpr NullConstructible(NullDummy const /*null*/) noexcept
        {
        }

        constexpr NullConstructible& operator=(NullDummy const /*null*/) noexcept
        {
            return *this;
        }

        [[nodiscard, maybe_unused]]
        friend constexpr bool operator==(NullConstructible const& /*obj*/, NullDummy const /*null*/) noexcept
        {
            return true;
        }
    };

    struct NullNotAssignable
    {
        explicit(false) constexpr NullNotAssignable(NullDummy const /*null*/) noexcept
        {
        }

        NullNotAssignable& operator=(NullDummy) = delete;

        [[nodiscard, maybe_unused]]
        friend constexpr bool operator==(NullNotAssignable const& /*obj*/, NullDummy const /*null*/) noexcept
        {
            return true;
        }
    };

    struct NullNotConstructible
    {
        NullNotConstructible() = default;

        constexpr NullNotConstructible& operator=(NullDummy const /*null*/) noexcept
        {
            return *this;
        }

        [[nodiscard, maybe_unused]]
        friend constexpr bool operator==(NullNotConstructible const& /*obj*/, NullDummy const /*null*/) noexcept
        {
            return true;
        }
    };

    struct NullNotComparable
    {
        explicit(false) constexpr NullNotComparable(NullDummy const /*null*/) noexcept
        {
        }

        constexpr NullNotComparable& operator=(NullDummy const /*null*/) noexcept
        {
            return *this;
        }
    };
}

TEST_CASE(
    "null_for requires the nullable to be comparable, constructible and assignable from its null.",
    "[concept]")
{
    STATIC_CHECK(gimo::null_for<NullDummy, NullConstructible>);
    STATIC_CHECK(gimo::null_for<gimo::testing::NullableFake<int>::null_t, gimo::testing::NullableFake<int>>);

    STATIC_CHECK_FALSE(gimo::null_for<NullDummy, NullNotAssignable>);
    STATIC_CHECK_FALSE(gimo::null_for<NullDummy, NullNotConstructible>);
    STATIC_CHECK_FALSE(gimo::null_for<NullDummy, NullNotComparable>);
    STATIC_CHECK_FALSE(gimo::null_for<int, NullConstructible>);
}
