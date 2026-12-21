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

# MrDocs compiles all headers as a single source file, as it duplicates base-classes when merging several ones.
file(GLOB_RECURSE HEADERS
    RELATIVE "${PROJECT_SOURCE_DIR}/include"
    CONFIGURE_DEPENDS
    "${PROJECT_SOURCE_DIR}/include/*.hpp"
)
list(TRANSFORM HEADERS REPLACE "(.+)" "#include <\\1>\n")
list(JOIN HEADERS "" HEADERS)
file(CONFIGURE OUTPUT all-headers.cpp CONTENT "${HEADERS}")

# This target is never built; it just collects the include directories of all supported libraries.
include(Gimo-Dependencies)
add_library(gimo-website-dependencies OBJECT EXCLUDE_FROM_ALL
    "${CMAKE_CURRENT_BINARY_DIR}/all-headers.cpp"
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
    absl::status
    absl::statusor
)

configure_file(zensical.toml.in zensical.toml @ONLY)
configure_file(style.css.in style.css @ONLY)
file(GLOB_RECURSE PAGES
    RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}/pages"
    CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/pages/*.md"
)
list(JOIN PAGES ", " PAGES)
configure_file(mrdocs.yml.in mrdocs.yml @ONLY)
# By default, the types of the nonstd libraries are just aliases for their std equivalents.
file(GENERATE
    OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/compile_commands.json"
    CONTENT "[{
	\"directory\": \"${CMAKE_CURRENT_BINARY_DIR}\",
	\"file\": \"${CMAKE_CURRENT_BINARY_DIR}/all-headers.cpp\",
	\"arguments\": [
		\"clang++\",
		\"-std=c++23\",
		\"-Doptional_CONFIG_SELECT_OPTIONAL=optional_OPTIONAL_NONSTD\",
		\"-Dnsel_CONFIG_SELECT_EXPECTED=nsel_EXPECTED_NONSTD\",
		\"-I$<JOIN:$<REMOVE_DUPLICATES:$<TARGET_PROPERTY:gimo-website-dependencies,INCLUDE_DIRECTORIES>>,\", \"-I>\",
		\"-c\",
		\"${CMAKE_CURRENT_BINARY_DIR}/all-headers.cpp\"
	]
}]
")

add_custom_target(gimo-generate-website
    COMMAND "${CMAKE_COMMAND}" -E rm -rf pages
    COMMAND "${CMAKE_COMMAND}" -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/pages" pages
    COMMAND "${CMAKE_COMMAND}" -E copy style.css pages/style.css
    COMMAND "${MRDOCS_EXECUTABLE}" --config=mrdocs.yml
    COMMAND "${ZENSICAL_BIN_DIR}/zensical" build --clean --strict
    DEPENDS "${ZENSICAL_VENV}/installed.stamp"
    WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
    COMMENT "Generate Website"
    VERBATIM
    USES_TERMINAL
)
