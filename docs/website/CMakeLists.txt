#          Copyright Dominic (DNKpp) Koepke 2026.
# Distributed under the Boost Software License, Version 1.0.
#    (See accompanying file LICENSE_1_0.txt or copy at
#          https://www.boost.org/LICENSE_1_0.txt)

# Adds a custom target, which generates the documentation website:
# MrDocs extracts the reference from the headers as markdown pages and Zensical turns all pages into a website.

find_program(MRDOCS_EXECUTABLE mrdocs REQUIRED)
message(VERBOSE "Using mrdocs at: ${MRDOCS_EXECUTABLE}")

# Zensical is installed into the build directory.
find_package(Python3 3.11 REQUIRED COMPONENTS Interpreter)
set(ZENSICAL_VENV "${CMAKE_CURRENT_BINARY_DIR}/venv")
if (WIN32)
	set(ZENSICAL_BIN_DIR "${ZENSICAL_VENV}/Scripts")
else ()
	set(ZENSICAL_BIN_DIR "${ZENSICAL_VENV}/bin")
endif ()
add_custom_command(
	OUTPUT "${ZENSICAL_VENV}/installed.stamp"
	COMMAND "${Python3_EXECUTABLE}" -m venv --clear "${ZENSICAL_VENV}"
	COMMAND "${ZENSICAL_BIN_DIR}/python" -m pip install --quiet --disable-pip-version-check -r "${CMAKE_CURRENT_SOURCE_DIR}/requirements.txt"
	COMMAND "${CMAKE_COMMAND}" -E touch "${ZENSICAL_VENV}/installed.stamp"
	DEPENDS requirements.txt
	COMMENT "Install Zensical"
	VERBATIM
)

# MrDocs compiles the headers and thus requires the include directories of all supported libraries.
# This target is never built; it just collects them.
include(Gimo-IntegrationDependencies)
file(GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/dependencies.cpp" CONTENT "")
add_library(gimo-website-dependencies OBJECT EXCLUDE_FROM_ALL
	"${CMAKE_CURRENT_BINARY_DIR}/dependencies.cpp"
)
target_link_libraries(gimo-website-dependencies PRIVATE
	gimo::gimo
	Boost::optional
	Boost::outcome
	Boost::smart_ptr
	Boost::system
	nonstd::expected-lite
	nonstd::optional-lite
	tl::expected
	tl::optional
)

configure_file(zensical.toml.in zensical.toml @ONLY)
configure_file(version.css.in version.css @ONLY)
configure_file(mrdocs.yml.in mrdocs.yml.gen @ONLY)
file(GENERATE
	OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/mrdocs.yml"
	INPUT "${CMAKE_CURRENT_BINARY_DIR}/mrdocs.yml.gen"
)

add_custom_target(gimo-generate-website
	COMMAND "${CMAKE_COMMAND}" -E rm -rf pages
	COMMAND "${CMAKE_COMMAND}" -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/pages" pages
	COMMAND "${CMAKE_COMMAND}" -E copy version.css pages/version.css
	COMMAND "${MRDOCS_EXECUTABLE}" --config=mrdocs.yml
	COMMAND "${ZENSICAL_BIN_DIR}/zensical" build --clean --strict
	DEPENDS "${ZENSICAL_VENV}/installed.stamp"
	WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
	COMMENT "Generate Website"
	VERBATIM
	USES_TERMINAL
)
