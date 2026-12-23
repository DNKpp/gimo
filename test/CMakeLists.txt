#          Copyright Dominic (DNKpp) Koepke 2025-2026.
# Distributed under the Boost Software License, Version 1.0.
#    (See accompanying file LICENSE_1_0.txt or copy at
#          https://www.boost.org/LICENSE_1_0.txt)

include("${CMAKE_CURRENT_LIST_DIR}/cmake/Dependencies.cmake")

# Tests, which invoke a build on the build-tree, must not run concurrently.
set(GIMO_TEST_BUILD_LOCK gimo-test-build-lock)

add_subdirectory(compile-errors)
add_subdirectory(header-tests)
add_subdirectory(unit-tests)
