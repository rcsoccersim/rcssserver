# 3.22: the CMake of Ubuntu 22.04, the oldest supported environment
# (docs/plan/2026-12-08-00_dev-environment.md, D4 and S7)
cmake_minimum_required(VERSION 3.22)

# find_package(Boost) uses BoostConfig.cmake of Boost, which every Boost
# that rcssserver supports (1.70 or later) has, instead of the FindBoost
# module that CMake 3.30 removed.
if(POLICY CMP0167)
  cmake_policy(SET CMP0167 NEW)
endif()

project(RCSSServer VERSION 19.0.0)

# C++20 for std::endian and std::bit_cast of <bit>
# (docs/plan/2026-12-11-00_cxx20-byte-order.md, D1)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE "Release" CACHE STRING "" FORCE)
endif()

# The same as --enable-rcssclient of configure, whose default is yes
option(ENABLE_RCSSCLIENT "Build and install rcssclient, a sample client" ON)

set(CMAKE_INCLUDE_CURRENT_DIR ON)
set(CMAKE_INCLUDE_CURRENT_DIR_IN_INTERFACE ON)

find_package(ZLIB REQUIRED)
if(ZLIB_FOUND)
  set(HAVE_LIBZ TRUE)
endif()
find_package(BISON REQUIRED)
find_package(FLEX REQUIRED)
# 1.70 for boost::asio::io_context (1.66) and Boost.Beast's tcp_stream (1.70).
# Only the headers are used. Boost.System has been header-only since 1.69, and
# 1.89 removed its stub library, so it is not requested as a component
# (docs/plan/2026-12-08-00_dev-environment.md, S5).
find_package(Boost 1.70.0 REQUIRED)
# boost::asio uses pthread functions
find_package(Threads REQUIRED)

# The default install destination is ~/.local, as in rcssmonitor, so that
# no root privilege is needed (docs/plan/2026-12-08-00_dev-environment.md,
# D7). A build directory configured before keeps its value in the cache.
if(CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
  set(CMAKE_INSTALL_PREFIX "$ENV{HOME}/.local" CACHE PATH "Install destination path" FORCE)
endif()
include(GNUInstallDirs)

# The installed executables find the libraries of rcss/ installed beside them
# (PREFIX/lib, e.g. ~/.local/lib, is not in the library search path), without
# LD_LIBRARY_PATH (docs/plan/2026-12-08-00_dev-environment.md, S8).
if(IS_ABSOLUTE "${CMAKE_INSTALL_LIBDIR}")
  set(CMAKE_INSTALL_RPATH "${CMAKE_INSTALL_LIBDIR}")
elseif(APPLE)
  set(CMAKE_INSTALL_RPATH "@loader_path/../${CMAKE_INSTALL_LIBDIR}")
else()
  set(CMAKE_INSTALL_RPATH "$ORIGIN/../${CMAKE_INSTALL_LIBDIR}")
endif()

include(CheckIncludeFileCXX)

check_include_file_cxx("sys/socket.h" HAVE_SYS_SOCKET_H)
check_include_file_cxx("sys/param.h" HAVE_SYS_PARAM_H)
check_include_file_cxx("sys/time.h" HAVE_SYS_TIME_H)
check_include_file_cxx("netinet/in.h" HAVE_NETINET_IN_H)
check_include_file_cxx("arpa/inet.h" HAVE_ARPA_INET_H)
check_include_file_cxx("netdb.h" HAVE_NETDB_H)
check_include_file_cxx("unistd.h" HAVE_UNISTD_H)
check_include_file_cxx("poll.h" HAVE_POLL_H)
check_include_file_cxx("pwd.h" HAVE_PWD_H)

configure_file(${CMAKE_CURRENT_SOURCE_DIR}/config.h.cmake config.h)

add_subdirectory(rcss)
add_subdirectory(src)

# uninstall: cmake --build build --target uninstall
# (removes the files listed in install_manifest.txt of the build directory,
# and the directories of the headers of rcss/ if they become empty)
add_custom_target(uninstall
  COMMAND ${CMAKE_COMMAND}
          -DMANIFEST=${PROJECT_BINARY_DIR}/install_manifest.txt
          -DPACKAGE_DIRS=rcss/clang|rcss/conf|rcss/gzip|rcss
          -P ${PROJECT_SOURCE_DIR}/cmake/Uninstall.cmake
  COMMENT "Uninstalling ${PROJECT_NAME}"
  VERBATIM
  )

# source tarball: cmake --build build --target dist
# (rcssserver-VERSION.tar.gz, created from the committed files of HEAD by git
# archive, as in rcssmonitor. The source tarball of a release is made by
# "make dist" of autotools: docs/plan/2026-12-08-00_dev-environment.md, D3,
# D8 and S12)
set(RCSSSERVER_DIST_DIR "${PROJECT_SOURCE_DIR}" CACHE PATH
  "Directory where the dist target creates the source tarball (default: the top source directory)")
find_package(Git QUIET)
add_custom_target(dist
  COMMAND ${CMAKE_COMMAND}
          -DSOURCE_DIR=${PROJECT_SOURCE_DIR}
          -DOUTPUT_DIR=${RCSSSERVER_DIST_DIR}
          -DPACKAGE_NAME=rcssserver
          -DPACKAGE_VERSION=${PROJECT_VERSION}
          -DGIT_EXECUTABLE=${GIT_EXECUTABLE}
          -P ${PROJECT_SOURCE_DIR}/cmake/Dist.cmake
  COMMENT "Creating the source tarball"
  VERBATIM
  )

# check the source tarball: cmake --build build --target distcheck
# (extract, configure, build, test, install, and uninstall it in <build>/distcheck)
# The list is passed with '|' because ';' in a custom command is a separator.
string(REPLACE ";" "|" _rcssserver_prefix_path "${CMAKE_PREFIX_PATH}")
add_custom_target(distcheck
  COMMAND ${CMAKE_COMMAND}
          -DSOURCE_DIR=${PROJECT_SOURCE_DIR}
          -DOUTPUT_DIR=${RCSSSERVER_DIST_DIR}
          -DPACKAGE_NAME=rcssserver
          -DPACKAGE_VERSION=${PROJECT_VERSION}
          -DGIT_EXECUTABLE=${GIT_EXECUTABLE}
          -DWORK_DIR=${PROJECT_BINARY_DIR}/distcheck
          -DCTEST_COMMAND=${CMAKE_CTEST_COMMAND}
          -DGENERATOR=${CMAKE_GENERATOR}
          -DCXX_COMPILER=${CMAKE_CXX_COMPILER}
          -DPREFIX_PATH=${_rcssserver_prefix_path}
          -P ${PROJECT_SOURCE_DIR}/cmake/DistCheck.cmake
  COMMENT "Checking the source tarball"
  VERBATIM
  USES_TERMINAL
  )

# smoke tests: ctest --test-dir build
# (docs/plan/2026-12-08-00_dev-environment.md, D6)
enable_testing()
add_subdirectory(test)
