#          Copyright Dominic (DNKpp) Koepke 2026.
# Distributed under the Boost Software License, Version 1.0.
#    (See accompanying file LICENSE_1_0.txt or copy at
#          https://www.boost.org/LICENSE_1_0.txt)

# Checks that the readme contains the current version of the given doxygen snippet.
# The code block in the readme must follow a tag like `<!-- snippet: and_map.cpp [map value] -->`.
# Any whitespace is ignored, so that both files can be formatted independently.
cmake_minimum_required(VERSION 3.15...3.31)

function(remove_whitespace TEXT OUT)
    string(REGEX REPLACE "[ \t\r\n]+" "" TEXT "${TEXT}")
    set(${OUT} "${TEXT}" PARENT_SCOPE)
endfunction()

file(READ "${README}" README_CONTENT)
file(READ "${SOURCE_FILE}" SNIPPET)

set(MARKER "//! [${SNIPPET_NAME}]")
string(LENGTH "${MARKER}" MARKER_LENGTH)
string(FIND "${SNIPPET}" "${MARKER}" BEGIN)
string(FIND "${SNIPPET}" "${MARKER}" END REVERSE)
if (BEGIN EQUAL END)
    message(FATAL_ERROR "Snippet `${SNIPPET_NAME}` not found in `${SOURCE_FILE}`.")
endif ()
math(EXPR BEGIN "${BEGIN} + ${MARKER_LENGTH}")
math(EXPR LENGTH "${END} - ${BEGIN}")
string(SUBSTRING "${SNIPPET}" ${BEGIN} ${LENGTH} SNIPPET)

get_filename_component(FILE_NAME "${SOURCE_FILE}" NAME)
set(TAG "<!-- snippet: ${FILE_NAME} [${SNIPPET_NAME}] -->")
string(FIND "${README_CONTENT}" "${TAG}" POS)
if (POS EQUAL -1)
    message(FATAL_ERROR "The readme does not contain the tag `${TAG}`.")
endif ()

remove_whitespace("${README_CONTENT}" README_CONTENT)
remove_whitespace("${TAG}```cpp${SNIPPET}```" EXPECTED)
string(FIND "${README_CONTENT}" "${EXPECTED}" POS)
if (POS EQUAL -1)
    message(FATAL_ERROR "The code block following the tag `${TAG}` is outdated. Expected:\n${SNIPPET}")
endif ()
