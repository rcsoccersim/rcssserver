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

set(CMAKE_CXX_STANDARD 17)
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

# smoke tests: ctest --test-dir build
# (docs/plan/2026-12-08-00_dev-environment.md, D6)
enable_testing()
add_subdirectory(test)
