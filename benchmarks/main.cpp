//          Copyright Dominic (DNKpp) Koepke 2025-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          https://www.boost.org/LICENSE_1_0.txt)

#include <cstdlib>
#include <exception>
#include <iostream>

namespace benchmarks
{
    void and_map();
    void and_then();
    void or_else();
    void mixed_chain();
}

int main()
{
    try
    {
        benchmarks::and_map();
        benchmarks::and_then();
        benchmarks::or_else();
        benchmarks::mixed_chain();
    }
    catch (std::exception const& e)
    {
        std::cerr << e.what() << '\n';

        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
