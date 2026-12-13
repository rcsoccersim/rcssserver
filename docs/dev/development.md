# Developing rcssserver

| Item | Content |
|---|---|
| For | Developers who build, test and change rcssserver in the repository |
| See also | [docs/build.md](../build.md) (the build itself), [release.md](release.md) (the steps of a release), [todo.md](todo.md) (the work left for later) |
| Distribution | This document is not in the tarballs |

This document adds what a developer needs to [docs/build.md](../build.md): running the server that you built, the tests, the CI and how to reproduce it, and the files and the version that both build systems share.

## Getting the source

```bash
git clone https://github.com/rcsoccersim/rcssserver.git
cd rcssserver
```

- `master` has the releases, and `develop` the development. Pull requests go to `develop`.
- Work on a branch from `develop`, named `feature/...`, `fix/...`, `hotfix/...` or `chore/...`. The CI runs on a push to these branches, and on a pull request.

## Building

```bash
./cmake-helper.sh build
```

- For a debug build, `CMAKE_ARGS="-DCMAKE_BUILD_TYPE=Debug" ./cmake-helper.sh build`. The build type stays in the cache of `build` until it is given again.
- Do not add compiler warnings. The CI does not make them errors yet: [todo.md](todo.md) has the warnings that remain.
- To build with autotools from the repository, run `./bootstrap` first. The build of autotools in the source tree and the CMake build in `build` can share the same tree:

  ```bash
  ./bootstrap
  ./configure
  make -j"$(nproc)"
  ```

## Running the server that you built

```bash
./cmake-helper.sh run -- server::synch_mode=true
```

builds and runs `build/rcssserver` with the arguments after `--`, in the top directory.

- The game logs (`.rcg`) and the text logs (`.rcl`) are written in the top directory by default. The `.gitignore` ignores them there.
- The server reads and writes its configuration files in `~/.rcssserver`. A configuration file written by another version of the server may stop it ("Version mismatched in the configuration file"). To keep your configuration as it is, give another directory:

  ```bash
  RCSS_CONF_DIR="$PWD/build/conf" ./cmake-helper.sh run
  ```

- `build/rcssclient` connects to the server on `localhost`, port 6000. Type `(init sample)` to connect a player.

## Tests

```bash
./cmake-helper.sh test                                       # build and run all the tests
ctest --test-dir build -R smoke_tcp --output-on-failure      # one test
ctest --test-dir build -j4 --output-on-failure               # at the same time
```

[docs/build.md](../build.md#running-the-tests) lists the tests.

### The smoke tests

`test/smoke_test.py` (Python 3, with its standard library only) runs one test:

```bash
python3 test/smoke_test.py tcp build/rcssserver 17000
python3 test/smoke_test.py rcssclient build/rcssserver 17000 build/rcssclient
```

- The arguments are the test, the server, the base port, and `rcssclient` for the test of `rcssclient`. Any base port works whose four ports from it are free.
- The server runs in a temporary directory, which is also its `RCSS_CONF_DIR`; in the test `home`, `RCSS_CONF_DIR` is not set, and `HOME` is a directory in it. It listens on the base port (`server::port`), the base port + 1 (`server::coach_port`) and + 2 (`server::olcoach_port`); the tests of TCP and WebSocket use + 3.
- The test knows that the server is ready when it replies to the init of a player over UDP, which the test sends again and again. The line "Hit CTRL-C to exit" is not used: it is not flushed when the output goes to a file.
- The server is stopped by SIGINT, and must exit with 0 within 10 seconds.
- If the test fails, it prints the last lines of the output of the server, and keeps the temporary directory. If it passes, the directory is removed.

To add a smoke test:

1. Add a function of the test to `test/smoke_test.py`, and the function with the name of the test to `TESTS` there.
2. Add it to `test/CMakeLists.txt` with `add_smoke_test(<name> <base port>)`. Give it a base port whose four ports no other test uses (see the base ports there), so that the tests can run at the same time.

### The test of the version

The test `version` (`test/check_version.cmake`) checks that `CMakeLists.txt` and `configure.ac` have the same version, and that the first 15 lines of `NEWS` have it (see [Versions](#versions)). It needs no Python.

## The CI

`.github/workflows/ci.yml` runs these jobs:

| Job | Runners | Steps |
|---|---|---|
| CMake | Ubuntu | Configure (Release), build, `ctest`, `./cmake-helper.sh distcheck` |
| CMake, oldest | Ubuntu 22.04, in the container `ubuntu:22.04` on an Ubuntu runner | Install the packages by apt, and the same steps as the CMake job |
| autotools | Ubuntu | `./bootstrap`, `./configure`, `make -j distcheck`, and the CMake build and `ctest` of the tarball of `make dist` |

- The runners are named by their versions in `ci.yml`, not `*-latest`, so that the CI does not change when GitHub moves `*-latest` to a new image.
- The job `cmake-oldest` builds on the oldest supported environment ([docs/build.md](../build.md#requirements)), Ubuntu 22.04, so that a command of CMake newer than the minimum version, or a feature of the compiler or of Boost newer than the ones of that environment, is caught. It runs in a container, which has the versions of apt only: a runner image of GitHub has its own CMake besides the one of apt. The container runs as root, so its distcheck does not catch a build that writes into the source tree; the CMake job catches it.

To reproduce the CI locally:

- The CMake job: `./cmake-helper.sh test` and `./cmake-helper.sh distcheck`. `distcheck` makes the tarball from HEAD: commit your changes first.
- The job on Ubuntu 22.04: in a container `ubuntu:22.04` (e.g. with Docker), install the packages of `cmake-oldest` in `ci.yml`, clone the repository, and run `./cmake-helper.sh test` and `./cmake-helper.sh distcheck` in it.
- The autotools job: in a clean copy of the repository (e.g. `git clone . ../rcssserver-check`), run `./bootstrap`, `./configure` and `make -j"$(nproc)" distcheck`. Then build the tarball `rcssserver-VERSION.tar.gz` with CMake: extract it, and run `./cmake-helper.sh test` in it.
- macOS is not in the CI, and is not supported. [docs/build.md](../build.md#macos-not-supported) keeps the steps for macOS for reference, which were checked while macOS was in the CI (`docs/plan/2026-12-08-00_dev-environment.md`, S14 and D23).

## Adding or removing files

Both build systems list the files. A file added to one must be added to the other, or to the list of the files that go into the tarball of `make dist` (`EXTRA_DIST`):

| File | CMake | autotools |
|---|---|---|
| A source file or a header of `rcssserver` | `src/CMakeLists.txt` | `rcssserver_SOURCES` or `noinst_HEADERS` in `src/Makefile.am` |
| A source file or a header of a library | `rcss/*/CMakeLists.txt` | `*_SOURCES` or `*_HEADERS` in `rcss/*/Makefile.am` |
| A file only for CMake (`CMakeLists.txt`, `cmake/`, `test/`, `cmake-helper.sh`) | | `EXTRA_DIST` in the `Makefile.am` of its directory, or in the top `Makefile.am` |
| A document for users (`README.md`, `docs/build.md`) | | `EXTRA_DIST` in the top `Makefile.am` |

- The CI catches a missing file: `make distcheck` fails if a file that autotools needs is missing from the `Makefile.am` files, and the CMake build of the tarball of `make dist` fails if a file that CMake needs is not in it.
- The tarball of `git archive` (`./cmake-helper.sh dist`) has all the committed files, except the ones marked `export-ignore` in `.gitattributes`: the files for development, such as `.github`, `docs/plan` and `docs/dev`.

## Versions

- The version is in `CMakeLists.txt` (`project(RCSSServer VERSION X.Y.Z)`) and in `configure.ac` (`AC_INIT`). Keep them the same: the test `version` fails otherwise.
- `make dist` checks that the first 15 lines of `NEWS` have the version (`check-news`), and so does the test `version`. While the next version is developed, the version files keep the version of the last release, and the header of the first section of `NEWS` has it: `[<next version>] (not released yet; the changes since <last version>)`.
- The minimum versions of CMake and Boost are in `CMakeLists.txt` (`cmake_minimum_required` and `find_package(Boost)`) and in the table of the requirements of [docs/build.md](../build.md#requirements). Change them together.
- The C++ standard and its mode are in `CMakeLists.txt` (`CMAKE_CXX_STANDARD`, and `CMAKE_CXX_EXTENSIONS` off) and in `configure.ac` (`AX_CXX_COMPILE_STDCXX` with `noext`). Both builds compile with `-std=c++20` (ISO C++20), not with `-std=gnu++20` (the GNU dialect). Change them together.
- Write a change that the users see in the first section of `NEWS`, in the same commit as the change.
- [release.md](release.md) has the steps of a release: the version, the sonames of the libraries, the copyright, the tag and the tarball.

## Plans and to-do

- `docs/plan/` has the plans of larger changes, in English. Each plan has an Issue on GitHub, whose sub-Issues track its Phases.
- [todo.md](todo.md) has the work that a plan left for later.
