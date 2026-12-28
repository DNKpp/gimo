//          Copyright Dominic (DNKpp) Koepke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include <test_fakes.hpp>

#include <gimo.hpp>

#include <functional>
#include <string>
#include <string_view>

/*
<begin-expected-compile-error>
The and_map_as algorithm requires a target with the same error-type as the input\. Use or_map_error to change it\.
<end-expected-compile-error>
*/

void check()
{
    std::ignore = gimo::apply(
        gimo::testing::ExpectedFake<int, std::string>{42},
        gimo::and_map_as<gimo::testing::ExpectedFake<int, std::string_view>>(std::identity{}));
}
