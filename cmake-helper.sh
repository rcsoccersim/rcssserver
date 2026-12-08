#!/bin/sh
#
# cmake-helper.sh -- shortcuts for the frequently used CMake commands of rcssserver
#
# Run "./cmake-helper.sh help" for the usage.
# The commands are printed before they are run, so that you can learn the
# actual cmake commands.
# (docs/plan/2026-12-08-00_dev-environment.md, S11: the commands of
# rcssmonitor's cmake-helper.sh, except the selection of Qt)

set -e

build_dir=build

usage()
{
    cat <<'EOF'
Usage: ./cmake-helper.sh COMMAND [OPTIONS]

Commands:
  configure                 (re)configure the build directory
  build                     configure (if needed) and build
  test                      build and run the tests
  run [-- ARGS...]          build and run rcssserver with ARGS in the project
                            root, where the game logs and the text logs are
                            written by default
  install [--prefix DIR]    build and install (default prefix: $HOME/.local)
  uninstall                 remove the files installed from the build directory
  dist                      create the source tarball rcssserver-VERSION.tar.gz
                            in the project root (from the committed files of HEAD)
  distcheck                 create the source tarball and check that it can be
                            built, tested, installed, and uninstalled
  clean                     remove the build directory
  help                      show this help

The build directory is "build".

Environment variables:
  CMAKE_ARGS  additional options for configure, e.g.
              CMAKE_ARGS="-DENABLE_RCSSCLIENT=OFF" ./cmake-helper.sh build
              (configure is run again when CMAKE_ARGS is set)
  JOBS        the number of parallel build jobs (default: the number of CPUs)

The main commands that are run:
  configure   cmake -S . -B build
  build       cmake --build build --parallel JOBS
  test        ctest --test-dir build --output-on-failure
  run         build/rcssserver ARGS...
  install     cmake --install build [--prefix DIR]
  uninstall   cmake --build build --target uninstall
  dist        cmake --build build --target dist
  distcheck   cmake --build build --target distcheck
  clean       rm -rf build

The source tarball of a release is made by "make dist" of autotools, not by
the dist command.
EOF
}

die()
{
    echo "cmake-helper.sh: $*" >&2
    exit 1
}

# print a command and run it
run_cmd()
{
    printf '+'
    for arg in "$@"; do
        case "$arg" in
            *[[:space:]]*|'') printf " '%s'" "$arg" ;;
            *) printf ' %s' "$arg" ;;
        esac
    done
    printf '\n'
    "$@"
}

# move to the project root (the directory of this script)
cd "$(dirname "$0")"

command="${1:-help}"
[ $# -gt 0 ] && shift

case "$command" in
    help|-h|--help)
        usage
        exit 0
        ;;
    configure|build|test|run|install|uninstall|dist|distcheck|clean)
        ;;
    *)
        usage >&2
        die "unknown command: $command"
        ;;
esac

if [ -z "${JOBS:-}" ]; then
    JOBS=$(nproc 2>/dev/null || getconf _NPROCESSORS_ONLN 2>/dev/null || echo 2)
fi

# configure if the build directory is not configured, or if forced or CMAKE_ARGS is set
configure()
{
    if [ "${1:-}" = force ] || [ -n "${CMAKE_ARGS:-}" ] || [ ! -f "$build_dir/CMakeCache.txt" ]; then
        # CMAKE_ARGS is split into words intentionally.
        # shellcheck disable=SC2086
        run_cmd cmake -S . -B "$build_dir" ${CMAKE_ARGS:-}
    fi
}

build()
{
    configure
    run_cmd cmake --build "$build_dir" --parallel "$JOBS"
}

# the commands other than run and install take no argument
case "$command" in
    run|install) ;;
    *) [ $# -eq 0 ] || die "unknown option for $command: $1" ;;
esac

case "$command" in
    configure)
        configure force
        ;;
    build)
        build
        ;;
    test)
        build
        run_cmd ctest --test-dir "$build_dir" --output-on-failure
        ;;
    run)
        [ "${1:-}" = "--" ] && shift
        build
        run_cmd "$build_dir/rcssserver" "$@"
        ;;
    install)
        prefix=
        while [ $# -gt 0 ]; do
            case "$1" in
                --prefix) [ $# -ge 2 ] || die "--prefix requires a directory"; prefix="$2"; shift 2 ;;
                --prefix=*) prefix="${1#--prefix=}"; shift ;;
                *) die "unknown option for install: $1" ;;
            esac
        done
        build
        if [ -n "$prefix" ]; then
            run_cmd cmake --install "$build_dir" --prefix "$prefix"
        else
            run_cmd cmake --install "$build_dir"
        fi
        ;;
    uninstall)
        # The files listed in install_manifest.txt of the build directory are removed.
        [ -f "$build_dir/install_manifest.txt" ] \
            || die "$build_dir/install_manifest.txt is not found. Nothing has been installed from $build_dir."
        run_cmd cmake --build "$build_dir" --target uninstall
        ;;
    dist|distcheck)
        configure
        run_cmd cmake --build "$build_dir" --target "$command"
        ;;
    clean)
        # remove the build directory only if it is a CMake build directory
        if [ ! -e "$build_dir" ]; then
            echo "$build_dir does not exist."
        elif [ ! -f "$build_dir/CMakeCache.txt" ]; then
            die "$build_dir is not a CMake build directory (no CMakeCache.txt). It is not removed."
        else
            run_cmd rm -rf -- "$build_dir"
        fi
        ;;
esac
