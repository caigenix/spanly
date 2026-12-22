# The API documentation: Doxygen makes HTML from the /// comments in src/ and the pages in docs/,
# with README.md as the front page, into <build folder>/docs/html. `cmake --workflow docs`
# configures only this (SPANLY_DOCS_ONLY: no compiler or libraries); every other build has the
# docs target too. Without Doxygen there is no docs target. Doxygen 1.17 is the first to draw the
# Mermaid diagrams in docs/; older ones show them as code. CI builds it with warnings as errors and
# publishes main's on GitHub Pages (.github/workflows/ci.yml, docs and docs-pages).
option(SPANLY_DOCS_WERROR "Fail the docs target on Doxygen's warnings" OFF)
set(SPANLY_DOCS_VERSION "" CACHE STRING
    "The version the documentation's pages show (empty: Spanly's own, from the git tag)")
find_package(Doxygen OPTIONAL_COMPONENTS dot)
if(NOT DOXYGEN_FOUND)
  if(SPANLY_DOCS_ONLY)
    message(FATAL_ERROR "The docs preset needs Doxygen (1.17 or later): https://www.doxygen.nl/download.html")
  endif()
  message(STATUS "Doxygen not found: no docs target")
  return()
endif()
if(DOXYGEN_VERSION VERSION_LESS 1.17)
  message(STATUS "Doxygen ${DOXYGEN_VERSION} draws no Mermaid diagrams (1.17 does): they show as code")
endif()

set(DOXYGEN_PROJECT_NAME Spanly)
if(SPANLY_DOCS_VERSION)
  set(DOXYGEN_PROJECT_NUMBER "${SPANLY_DOCS_VERSION}") # e.g. main: then pages change only with their content
else()
  set(DOXYGEN_PROJECT_NUMBER "${SPANLY_VERSION}")
endif()
set(DOXYGEN_PROJECT_BRIEF "A tablet, phone or another computer as a second display")
set(DOXYGEN_PROJECT_ICON "${PROJECT_SOURCE_DIR}/assets/linux-icon-256.png")
set(DOXYGEN_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}/docs")
set(DOXYGEN_GENERATE_LATEX NO)
set(DOXYGEN_USE_MDFILE_AS_MAINPAGE "${PROJECT_SOURCE_DIR}/README.md")
set(DOXYGEN_MARKDOWN_ID_STYLE GITHUB) # #arm-pcs-experimental, as GitHub names headings
set(DOXYGEN_MERMAID_RENDER_MODE CLIENT_SIDE) # drawn by mermaid.js in the browser, no mmdc
set(DOXYGEN_FULL_PATH_NAMES YES)
set(DOXYGEN_STRIP_FROM_PATH "${PROJECT_SOURCE_DIR}")
set(DOXYGEN_STRIP_FROM_INC_PATH "${PROJECT_SOURCE_DIR}/src") # #include "core/security/crypto.hpp"
set(DOXYGEN_FILE_PATTERNS *.hpp *.cpp *.md)
set(DOXYGEN_EXTRACT_ALL YES) # most declarations have a comment, but not all
set(DOXYGEN_EXTRACT_STATIC YES)
set(DOXYGEN_EXTRACT_ANON_NSPACES YES)
set(DOXYGEN_SOURCE_BROWSER YES)
set(DOXYGEN_GENERATE_TREEVIEW YES)
set(DOXYGEN_WARN_IF_UNDOCUMENTED NO)
set(DOXYGEN_QUIET YES)
if(SPANLY_DOCS_WERROR)
  set(DOXYGEN_WARN_AS_ERROR FAIL_ON_WARNINGS) # every warning shown, then the target fails
endif()
if(DOXYGEN_DOT_FOUND)
  set(DOXYGEN_HAVE_DOT YES)
  set(DOXYGEN_DOT_IMAGE_FORMAT svg)
  set(DOXYGEN_INTERACTIVE_SVG YES)
  set(DOXYGEN_DOT_GRAPH_MAX_NODES 80)
endif()

function(spanly_add_docs)
  # Doxygen 1.18.0 reads a byte or two before a buffer while scanning comments
  # (github.com/doxygen/doxygen/issues/12326, fixed after 1.18.0). On Linux that memory is malloc's
  # and nothing shows; on a Mac it is often unmapped, and a bus error ends Doxygen in a third to
  # nine tenths of its runs, at random. Such a crash comes within a second, so the docs target
  # runs it again, up to 20 times, when a signal ends it.
  if(CMAKE_HOST_UNIX AND DOXYGEN_VERSION VERSION_EQUAL 1.18.0)
    set(retry "${PROJECT_BINARY_DIR}/doxygen-retry.sh")
    file(CONFIGURE OUTPUT "${retry}" @ONLY CONTENT [[#!/bin/sh
# Made by cmake/Docs.cmake: Doxygen 1.18.0, run again when a signal ends it (doxygen#12326).
for try in $(seq 20); do
  "@DOXYGEN_EXECUTABLE@" "$@"
  status=$?
  [ "$status" -lt 128 ] && exit "$status"
  echo "Doxygen @DOXYGEN_VERSION@ crashed (exit status $status, doxygen#12326): running it again" >&2
done
exit "$status"
]])
    file(CHMOD "${retry}" PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE GROUP_READ GROUP_EXECUTE
                                       WORLD_READ WORLD_EXECUTE)
    set(DOXYGEN_EXECUTABLE "${retry}") # what doxygen_add_docs runs, in this function only
  endif()
  doxygen_add_docs(docs README.md docs src
                   WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
                   COMMENT "Making the documentation (Doxygen ${DOXYGEN_VERSION}): ${DOXYGEN_OUTPUT_DIRECTORY}/html/index.html")
endfunction()
spanly_add_docs()
# README.md's icon is an HTML <img>, whose path Doxygen keeps as it is: put the picture there.
add_custom_command(TARGET docs POST_BUILD
                   COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${PROJECT_SOURCE_DIR}/assets/mac-icon-1024.png"
                           "${DOXYGEN_OUTPUT_DIRECTORY}/html/assets/mac-icon-1024.png"
                   VERBATIM)
