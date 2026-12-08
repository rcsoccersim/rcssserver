# check_version.cmake
# -------------------
#
# Check that the version of the CMake build (project() in CMakeLists.txt) is
# the same as the one of autotools (AC_INIT in configure.ac), and that the
# first 15 lines of NEWS have it, as check-news of "make dist" requires.
# Run by the test "version" (docs/plan/2026-12-08-00_dev-environment.md, D9
# and S23):
#
#   ctest --test-dir build -R version
#
# Input variables (-D<var>=<value>):
#   SOURCE_DIR  the top source directory
#   VERSION     the version of project() in CMakeLists.txt

cmake_minimum_required(VERSION 3.22)

foreach(var SOURCE_DIR VERSION)
  if(NOT ${var})
    message(FATAL_ERROR "check_version.cmake: ${var} is not set.")
  endif()
endforeach()

# AC_INIT([RCSSServer],[X.Y.Z],[...],[rcssserver])
file(STRINGS "${SOURCE_DIR}/configure.ac" ac_init REGEX "^AC_INIT\\(")
if(NOT ac_init MATCHES "^AC_INIT\\(\\[[A-Za-z]+\\], *\\[([0-9A-Za-z.+-]+)\\]")
  message(FATAL_ERROR "The version is not found in AC_INIT of configure.ac: ${ac_init}")
endif()
set(ac_version "${CMAKE_MATCH_1}")
if(NOT ac_version STREQUAL VERSION)
  message(FATAL_ERROR "The versions differ: ${VERSION} in CMakeLists.txt, "
    "and ${ac_version} in configure.ac. Make them the same.")
endif()

# While the next version is developed, the header of the first section of
# NEWS has the version of the last release, which the version files keep:
# "[<next version>] (not released yet; the changes since X.Y.Z)".
file(STRINGS "${SOURCE_DIR}/NEWS" news LIMIT_COUNT 15)
string(FIND "${news}" "${VERSION}" position)
if(position EQUAL -1)
  message(FATAL_ERROR "The first 15 lines of NEWS do not have the version ${VERSION}. "
    "\"make dist\" (check-news) would fail.")
endif()

message(STATUS "The version ${VERSION} is the same in CMakeLists.txt and configure.ac, and NEWS has it.")
