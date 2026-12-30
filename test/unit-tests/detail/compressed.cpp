//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "../test_commons.hpp"

#include <gimo/detail/compressed.hpp>

#include <concepts>
#include <memory>
#include <type_traits>
#include <utility>

using namespace gimo;

namespace
{
    template <int id>
    struct Tag
    {
    };

    struct Empty
    {
        [[nodiscard]]
        constexpr int operator()() const noexcept
        {
            return 42;
        }
    };

    struct FinalEmpty final
    {
        [[nodiscard]]
        constexpr int operator()() const noexcept
        {
            return 1337;
        }
    };
}

TEMPLATE_LIST_TEST_CASE(
    "detail::compressed::get yields the stored object, with the qualification of the storage.",
    "[detail]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;

    SECTION("When a non-empty object is stored.")
    {
        detail::compressed<int, Tag<0>> storage{42};

        auto&& result = with_qualification::cast(storage).get();
        STATIC_CHECK(std::same_as<typename with_qualification::template type<int>, decltype(with_qualification::cast(storage).get())>);
        STATIC_CHECK(noexcept(with_qualification::cast(storage).get()));
        CHECK(std::addressof(storage.value) == std::addressof(result));
        CHECK(42 == result);
    }

    SECTION("When an empty object is stored.")
    {
        detail::compressed<Empty, Tag<0>> storage{Empty{}};

        auto&& result = with_qualification::cast(storage).get();
        STATIC_CHECK(std::same_as<typename with_qualification::template type<Empty>, decltype(with_qualification::cast(storage).get())>);
        STATIC_CHECK(noexcept(with_qualification::cast(storage).get()));
        CHECK(static_cast<Empty const*>(std::addressof(storage)) == std::addressof(result));
        CHECK(42 == result());
    }

    SECTION("When an empty object of a final type is stored.")
    {
        detail::compressed<FinalEmpty, Tag<0>> storage{FinalEmpty{}};

        auto&& result = with_qualification::cast(storage).get();
        STATIC_CHECK(std::same_as<typename with_qualification::template type<FinalEmpty>, decltype(with_qualification::cast(storage).get())>);
        STATIC_CHECK(noexcept(with_qualification::cast(storage).get()));
        CHECK(std::addressof(storage.value) == std::addressof(result));
        CHECK(1337 == result());
    }
}

TEST_CASE(
    "detail::compressed can be used in constant expressions.",
    "[detail]")
{
    STATIC_CHECK(1337 == detail::compressed<int, Tag<0>>{1337}.get());
    STATIC_CHECK(42 == detail::compressed<Empty, Tag<0>>{Empty{}}.get()());
    STATIC_CHECK(1337 == detail::compressed<FinalEmpty, Tag<0>>{FinalEmpty{}}.get()());
}

TEST_CASE(
    "detail::compressed supports move-only types.",
    "[detail]")
{
    detail::compressed<std::unique_ptr<int>, Tag<0>> storage{std::make_unique<int>(42)};

    std::unique_ptr<int> const result = std::move(storage).get();
    REQUIRE(result);
    CHECK(42 == *result);
    CHECK(!storage.get());
}

TEST_CASE(
    "detail::compressed can be used multiple times as base-class, if the tags differ.",
    "[detail]")
{
    using First = detail::compressed<int, Tag<0>>;
    using Second = detail::compressed<int, Tag<1>>;

    struct Derived
        : public First,
          public Second
    {
    };

    Derived const object{{42}, {1337}};
    CHECK(42 == object.First::get());
    CHECK(1337 == object.Second::get());
}

TEST_CASE(
    "detail::compressed doesn't require additional space.",
    "[detail]")
{
    STATIC_CHECK(sizeof(int) == sizeof(detail::compressed<int, Tag<0>>));
    STATIC_CHECK(std::is_empty_v<detail::compressed<Empty, Tag<0>>>);

    struct Derived
        : public detail::compressed<Empty, Tag<0>>
    {
        int value;
    };

    STATIC_CHECK(sizeof(int) == sizeof(Derived));
}
