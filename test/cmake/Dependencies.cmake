#          Copyright Dominic (DNKpp) Koepke 2025-2026.
# Distributed under the Boost Software License, Version 1.0.
#    (See accompanying file LICENSE_1_0.txt or copy at
#          https://www.boost.org/LICENSE_1_0.txt)

# Dependencies, which are only required by the tests and examples.
include_guard(GLOBAL)

include(Gimo-get_cpm)

# fixes reporting in clion
set(CATCH_CONFIG_CONSOLE_WIDTH 800 CACHE STRING "")
CPMAddPackage("gh:catchorg/Catch2@3.16.1")
if (Catch2_ADDED)
	# Catch2 only provides the features (e.g. printing std::string_view) of the standard it's compiled with.
	# Its default standard is c++14, so we need to override it here.
	target_compile_features(Catch2 PRIVATE cxx_std_${GIMO_CONFIG_CXX_STANDARD})
    include("${Catch2_SOURCE_DIR}/extras/Catch.cmake")
endif ()

set(MIMICPP_CONFIG_STACKTRACE "cpptrace" CACHE BOOL "")
set(MIMICPP_CONFIG_EXPERIMENTAL_PRETTY_TYPES ON CACHE BOOL "")
set(MIMICPP_CONFIG_USE_FMT ON CACHE BOOL "")
CPMAddPackage("gh:DNKpp/mimicpp@10.0.2")

include(Gimo-IntegrationDependencies)
