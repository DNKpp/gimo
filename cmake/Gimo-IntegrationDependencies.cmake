#          Copyright Dominic (DNKpp) Koepke 2026.
# Distributed under the Boost Software License, Version 1.0.
#    (See accompanying file LICENSE_1_0.txt or copy at
#          https://www.boost.org/LICENSE_1_0.txt)

# The third-party libraries, which are supported by the headers in `gimo_ext`.
include_guard(GLOBAL)

include(Gimo-get_cpm)

# The latest release (3.6.0) still requires an outdated CMake version, which causes a deprecation warning.
CPMAddPackage("gh:nonstd-lite/optional-lite#7d844752e9ed8b3659e3b442f3596be8e665a691")
CPMAddPackage("gh:nonstd-lite/expected-lite@0.10.0")
CPMAddPackage(
    NAME tl-expected
    GITHUB_REPOSITORY TartanLlama/expected
    VERSION 1.3.1
    SYSTEM YES
    EXCLUDE_FROM_ALL YES
    OPTIONS
		"EXPECTED_BUILD_TESTS OFF"
		"EXPECTED_BUILD_PACKAGE OFF"
)
CPMAddPackage(
    NAME tl-optional
    GITHUB_REPOSITORY TartanLlama/optional
    VERSION 1.1.0
	SYSTEM YES
	EXCLUDE_FROM_ALL YES
    OPTIONS
		"OPTIONAL_BUILD_TESTS OFF"
		"OPTIONAL_BUILD_PACKAGE OFF"
)

# The cmake-specific release archive is much faster to obtain than the git repository with its submodules.
set(BOOST_INCLUDE_LIBRARIES optional outcome smart_ptr system)
CPMAddPackage(
    NAME Boost
    VERSION 1.93.0
    URL https://github.com/boostorg/boost/releases/download/boost-1.93.0/boost-1.93.0-cmake.tar.gz
    URL_HASH SHA256=6c13d1746f4b84a860f584a525eaaf7a6f12293be674d84df2298f73a26fa47a
    EXCLUDE_FROM_ALL YES
    SYSTEM YES
)
