//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include "../test_commons.hpp"

#include <gimo/detail/step_storage.hpp>

#include <concepts>
#include <memory>
#include <tuple>
#include <type_traits>
#include <utility>

using namespace gimo;

namespace
{
    template <int id>
    struct EmptyStep
    {
    };
}

TEMPLATE_LIST_TEST_CASE(
    "detail::apply passes on all steps in order, with the qualification of the storage.",
    "[detail]",
    testing::with_qualification_list)
{
    using with_qualification = TestType;
    using Storage = detail::step_storage<int, double, int>;

    Storage storage{{1}, {2.5}, {3}};

    bool const result = detail::apply(
        with_qualification::cast(storage),
        []<typename... Steps>(Steps&&... steps) {
            STATIC_CHECK(
                std::same_as<
                    std::tuple<
                        typename with_qualification::template type<int>,
                        typename with_qualification::template type<double>,
                        typename with_qualification::template type<int>>,
                    std::tuple<Steps&&...>>);

            return std::tuple{1, 2.5, 3} == std::tuple{steps...};
        });
    CHECK(result);
}

TEST_CASE(
    "detail::concat appends the suffix to the prefix.",
    "[detail]")
{
    SECTION("When the prefix is an lvalue, its steps are copied.")
    {
        using Prefix = detail::step_storage<std::shared_ptr<int>>;

        Prefix const prefix{{std::make_shared<int>(42)}};
        auto const result = detail::concat(prefix, detail::step_storage<std::unique_ptr<int>>{{std::make_unique<int>(1337)}});
        STATIC_CHECK(std::same_as<detail::step_storage<std::shared_ptr<int>, std::unique_ptr<int>> const, decltype(result)>);

        auto const [first, second] = detail::apply(
            result,
            [](auto const& lhs, auto const& rhs) { return std::pair{lhs.get(), *rhs}; });
        CHECK(first == detail::apply(prefix, [](auto const& step) { return step.get(); }));
        CHECK(1337 == second);
    }

    SECTION("When the prefix is an rvalue, its steps are moved.")
    {
        using Prefix = detail::step_storage<std::unique_ptr<int>, int>;

        auto const result = detail::concat(
            Prefix{{std::make_unique<int>(42)}, {3}},
            detail::step_storage<int, std::unique_ptr<int>>{{4}, {std::make_unique<int>(1337)}});

        CHECK(detail::apply(
            result,
            [](auto const& a, int const b, int const c, auto const& d) {
                return 42 == *a && 3 == b && 4 == c && 1337 == *d;
            }));
    }
}

TEST_CASE(
    "detail::step_storage doesn't require additional space for empty steps.",
    "[detail]")
{
    STATIC_CHECK(std::is_empty_v<detail::step_storage<EmptyStep<0>, EmptyStep<1>>>);
    STATIC_CHECK(1u == sizeof(detail::step_storage<EmptyStep<0>, EmptyStep<1>>));
    STATIC_CHECK(sizeof(int) == sizeof(detail::step_storage<EmptyStep<0>, int, EmptyStep<1>>));

    STATIC_CHECK(std::is_empty_v<detail::step_storage<EmptyStep<0>, EmptyStep<1>, EmptyStep<2>>>);
    STATIC_CHECK(1u == sizeof(detail::step_storage<EmptyStep<0>, EmptyStep<1>, EmptyStep<2>>));
    STATIC_CHECK(sizeof(int) == sizeof(detail::step_storage<int, EmptyStep<0>, EmptyStep<1>, EmptyStep<2>>));
    STATIC_CHECK(sizeof(int) == sizeof(detail::step_storage<EmptyStep<0>, EmptyStep<1>, EmptyStep<2>, int>));
}
