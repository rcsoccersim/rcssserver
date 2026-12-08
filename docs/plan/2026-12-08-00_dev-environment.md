# Development environment: Plan

| Item | Content |
|---|---|
| Created | 2026-12-08 |
| Last updated | 2026-12-09 |
| Target | rcssserver develop (2fb5f92). The version in `CMakeLists.txt` and `configure.ac` is 19.0.0; NEWS has the section of 20.0.0 (not released yet) |
| Branch | `feature/dev-environment` (from develop; Hidehisa creates it on GitHub) |
| Plan ID | SRV-01 |
| Plan Issue | https://github.com/rcsoccersim/rcssserver/issues/162 |
| Related | rcssmonitor's plan of cmake-helper.sh: https://github.com/rcsoccersim/rcssmonitor/blob/develop/docs/plan/2026-11-21_cmake-helper.md , rcssmonitor's CI: https://github.com/rcsoccersim/rcssmonitor/blob/develop/.github/workflows/ci.yml , rcssmonitor's cmake-helper.sh: https://github.com/rcsoccersim/rcssmonitor/blob/develop/cmake-helper.sh , the .gitignore added before this plan: https://github.com/rcsoccersim/rcssserver/pull/161 |

## Phases and Issues

| Phase | Content | Implementation record | Issue |
|---|---|---|---|
| 1 | CI with GitHub Actions, removal of CircleCI (§4.1; D1, D3, D4, D5, D10–D12, S1–S6, S14) | 4.1.2 (2026-12-08) | https://github.com/rcsoccersim/rcssserver/issues/163 |
| 2 | CMake on a par with autotools, smoke tests with CTest (§4.2; D2, D4, D6, D7, D13–D16, S7–S10, S15–S18) | 4.2.2 (2026-12-08) | https://github.com/rcsoccersim/rcssserver/issues/164 |
| 3 | cmake-helper.sh, dist and distcheck (§4.3; D2, D8, S11, S12, S19–S22) | 4.3.2 (2026-12-08) | https://github.com/rcsoccersim/rcssserver/issues/165 |
| 4 | README, docs/dev/release.md, the guide of the build and the tests for developers, the check of the versions (§4.4; D2, D9, D17, D19–D22, S13, S23) | 4.4.2 (2026-12-09) | https://github.com/rcsoccersim/rcssserver/issues/166 |
| — | The autotools job of CI made faster: no build in the source tree, and `make -j distcheck` (§4.5; D18) | 4.5.2 (2026-12-08) | — |
| — | macOS removed from the CI, and not supported (§4.6; D23) | 4.6.2 (2026-12-09) | — |

## 1. Purpose and policy

- Check every change by CI. rcssserver has no working CI now: `.circleci/config.yml` exists, but no result reaches GitHub (no check is reported on https://github.com/rcsoccersim/rcssserver/pull/156 ).
- Make CMake the main build system. Bring the CMake build on a par with autotools, and add `cmake-helper.sh` with the same usage as rcssmonitor's.
- Keep autotools as the second build system, and keep making the release tarball with `make dist`.
- Write down the steps of a release.
- The work is in this repository only. It changes no public interface, so rcssmonitor needs no follow-up.

## 2. Current state

- Base: develop at 2fb5f92, which has the .gitignore (https://github.com/rcsoccersim/rcssserver/pull/161 ).
- CI: CircleCI (`.circleci/config.yml`: Ubuntu 20.04, autotools, `make install`, and a start of rcssserver for 3 seconds). No result is reported on GitHub.
- CMake (`CMakeLists.txt`, `rcss/*/CMakeLists.txt`, `src/CMakeLists.txt`):
  - `cmake_minimum_required(VERSION 3.5.1)`. New versions of CMake warn that the compatibility with versions older than 3.10 is deprecated.
  - It builds rcssclient but does not install it. autotools installs it by default (`--enable-rcssclient`).
  - The libraries in `rcss/` are shared libraries. The installed executables have no RPATH, so rcssserver installed under a prefix that is not in the search path of the dynamic linker does not find them, unless it is started by `rcsoccersim`, which sets `LD_LIBRARY_PATH`. libtool sets the RPATH for autotools.
  - No `uninstall`, `dist` or `distcheck` target, and no test (`enable_testing()` is not called).
  - The default install prefix is CMake's default, `/usr/local`.
- autotools: `make dist` makes the release tarball, and `check-news` checks that NEWS has the version.
- Boost: both builds request the library of Boost.System (`find_package(Boost 1.70.0 COMPONENTS system REQUIRED)`, and `AX_BOOST_SYSTEM` with `$(BOOST_SYSTEM_LIB)` in `src/Makefile.am`). Boost.System has been header-only since Boost 1.69, and Boost 1.89 removed its empty stub library, so that the request fails with Boost 1.89 or later.
- Boost.Filesystem is no longer used (the code uses `std::filesystem`), but its remains are in the build settings: `$(BOOST_FILESYSTEM_LIB)` in `src/Makefile.am` (empty, as configure does not check for it), and lines commented out in `configure.ac`, `rcss/CMakeLists.txt`, `rcss/conf/CMakeLists.txt` and `rcss/conf/Makefile.am`.
- Tests: none. `src/playerparamtest.cpp` and `src/serverparamtest.cpp` are in neither build.
- The version is in two files, `CMakeLists.txt` (`project(RCSSServer VERSION 19.0.0)`) and `configure.ac` (`AC_INIT(..., [19.0.0], ...)`), and NEWS has its own header.
- README: the badge of CircleCI; autotools comes first, and CMake is described briefly.
- Local environment for the checks: Ubuntu 24.04 (CMake 3.28, Boost 1.83, bison 3.8.2, flex 2.6.4, g++ 13.3).

## 3. Decisions

### 3.1 Decisions of the maintainer

| # | Content | Date | When |
|---|---|---|---|
| D1 | Run CI with GitHub Actions. Remove the configuration of CircleCI | 2026-12-07 | Before the plan |
| D2 | Make CMake the main build system. Add `cmake-helper.sh` like rcssmonitor's. Update README to match | 2026-12-07 | Before the plan |
| D3 | Keep autotools. The release tarball is still made by `make dist` (with `check-news`). CI checks the autotools build and `make distcheck` | 2026-12-08 | Before the plan |
| D4 | The oldest supported environment is Ubuntu 22.04 (CMake 3.22, Boost 1.74), and `cmake_minimum_required` follows its CMake. CI runs on Ubuntu 24.04 and 26.04, not on 22.04 | 2026-12-08 | Before the plan |
| D5 | CI builds on macOS too (Boost, bison and flex of Homebrew). In Phase 1, flex is the one of macOS instead (S14). On 2026-12-09, after Phase 4, D23 removed macOS from the CI | 2026-12-08 | Before the plan |
| D6 | Tests: smoke tests only (rcssserver starts and stops; rcssclient connects), run by CTest. Unit tests are for a later plan, and so is what to do with `src/playerparamtest.cpp` and `src/serverparamtest.cpp`. At the start of Phase 2, TCP and WebSocket are added (D15) | 2026-12-08 | Before the plan |
| D7 | The default install prefix of CMake is `~/.local`, as in rcssmonitor. The installed executables find the shared libraries by their RPATH | 2026-12-08 | Before the plan |
| D8 | `cmake-helper.sh` has `dist` and `distcheck`, as rcssmonitor's has, and CI runs `distcheck`. The release tarball is still made by `make dist` (D3) | 2026-12-08 | Before the plan |
| D9 | Write `docs/dev/release.md` (the steps of a release) in this plan, and check in CI that `CMakeLists.txt` and `configure.ac` have the same version | 2026-12-08 | Before the plan |
| D10 | The macOS runner of CI is `macos-26` (arm64). On 2026-12-09, D23 removed it | 2026-12-08 | At the start of Phase 1 |
| D11 | CI does not make the warnings errors (no `-Werror`) in Phase 1. Removing the warnings and making them errors is for later (`docs/dev/todo.md`) | 2026-12-08 | At the start of Phase 1 |
| D12 | Remove the remains of Boost.Filesystem from the build settings. The code uses `std::filesystem` | 2026-12-08 | During Phase 1 |
| D13 | The tests of CI are in `test/`. The scripts that were in `test/` of a local working tree (the network tests of the migration to boost::asio, not in the repository) are moved to `test-connection/` by Hidehisa | 2026-12-08 | At the start of Phase 2 |
| D14 | The smoke tests are written in Python 3 with its standard library only. If Python 3 is not found, CMake does not add them, and the build goes on | 2026-12-08 | At the start of Phase 2 |
| D15 | The smoke tests check that the server starts, replies to a player over UDP and stops, that rcssclient connects, and that players connect over TCP and WebSocket | 2026-12-08 | At the start of Phase 2 |
| D16 | Updating the scripts of `test-connection/`, putting them in the repository, and running some of them in CI are for later (`docs/dev/todo.md`) | 2026-12-08 | At the start of Phase 2 |
| D17 | Write the steps of the build and the tests for developers in a file under `docs/dev/`, in Phase 4. Its name and content are decided at the start of Phase 4 | 2026-12-08 | At the end of Phase 2 |
| D18 | The autotools job of CI does not build in the source tree before `make distcheck`, and runs `make distcheck` with `-j`. The build in the source tree is no longer checked in CI: `make distcheck` checks the build out of the source tree, which is stricter. This is done as a fix of CI outside the Phases, before Phase 4, without an Issue of its own (§4.5) | 2026-12-08 | After Phase 3 |
| D19 | README has the essentials, as rcssmonitor's: the quick start, installing, uninstalling and using the server. `docs/build.md` has the details for the users (the requirements on Ubuntu and macOS, the CMake options, autotools, installing and uninstalling, the tests), and is in the tarball of `make dist` too. The guide for developers is a separate file under `docs/dev/` (D17) | 2026-12-09 | At the start of Phase 4 |
| D20 | The guide for developers is `docs/dev/development.md`, in English only | 2026-12-09 | At the start of Phase 4 |
| D21 | The documents do not copy values whose source is in a file, so that they need no change at each release. A version of a release is written as a placeholder (`X.Y.Z`). §0 of `docs/dev/release.md` (what is easy to forget) stays, written for any release. The minimum versions of the requirements are only in the table of `docs/build.md`. The runners of the CI and the ports of the tests are not written: the documents point to `ci.yml` and `test/CMakeLists.txt` | 2026-12-09 | During Phase 4 |
| D22 | The CMake build that includes the `config.h` of a build of autotools in the same source tree (4.4.2) is fixed later (`docs/dev/todo.md`). Phase 4 only documents it | 2026-12-09 | During Phase 4 |
| D23 | Remove macOS from the CI, and do not support it: rcssserver is developed and tested on Ubuntu only. Hidehisa, the maintainer, has no Mac to check a failure on, and the macOS runners of GitHub often failed to start (their capacity). `docs/build.md` keeps the steps of the build on macOS for reference, with the note that they are not checked enough on a real Mac and that macOS is not supported (at first, the documents were to drop macOS too; Hidehisa revised it during the change). The RPATH for macOS in `CMakeLists.txt` stays. Not recorded in `docs/dev/todo.md`: it is a decision not to support macOS, not work left for later. Done as a fix outside the Phases, on https://github.com/rcsoccersim/rcssserver/pull/167 before its merge, without an Issue of its own (§4.6) | 2026-12-09 | After Phase 4 |

### 3.2 Design decisions (Claude)

| # | Content | Reason |
|---|---|---|
| S1 | Add CI first (Phase 1), with the builds as they are | So that CI checks the changes of the later Phases |
| S2 | CI runs on a push to `master`, `develop`, `feature/**`, `fix/**`, `hotfix/**` and `chore/**`, and on a pull request | The same as rcssmonitor, plus `chore/**`, which this repository uses (https://github.com/rcsoccersim/rcssserver/pull/161 ) |
| S3 | The runners are named by their versions (`ubuntu-24.04`, `ubuntu-26.04` and a named macOS runner), not `*-latest` | `*-latest` moves to a new image now and then, and the CI would change without a change of the repository |
| S4 | The autotools job runs on Ubuntu 26.04: `./bootstrap`, `./configure`, `make`, `make distcheck`. It also builds the tarball of `make dist` with CMake. On 2026-12-08, after Phase 3, D18 removed `make` before `make distcheck` | `make distcheck` catches a file missing from the `Makefile.am` files. The release tarball must also be built with CMake, the main build system (D2, D3) |
| S5 | Stop requesting the library of Boost.System in both builds (remove `COMPONENTS system`, `AX_BOOST_SYSTEM`, `$(BOOST_SYSTEM_LIB)` and `m4/ax_boost_system.m4`), in Phase 1 | rcssserver requires Boost 1.70 or later, where Boost.System is header-only. The request fails with Boost 1.89 or later, which Homebrew and new Ubuntu may have |
| S6 | Until Phase 2 adds the smoke tests, the CI jobs check only that rcssserver starts, as the CircleCI did (it runs for a few seconds with a temporary HOME). In Phase 1, a temporary configuration directory (`RCSS_CONF_DIR`) instead of HOME: rcssserver finds the home directory from the password database, not from HOME | Phase 1 changes the CI only, not the build |
| S7 | `cmake_minimum_required(VERSION 3.22)` | The CMake of Ubuntu 22.04 (D4) |
| S8 | The RPATH is `$ORIGIN/../<libdir>` (as rcssmonitor sets it), and `@loader_path/../<libdir>` on macOS, where `$ORIGIN` does not work. An absolute libdir is used as it is. The setting for macOS stays after D23, which removed macOS from the CI | The installed tree can be moved. rcssmonitor has no setting for macOS, but rcssserver is built on macOS in CI (D5) |
| S9 | The CMake option `ENABLE_RCSSCLIENT` (default `ON`) builds and installs rcssclient | The same as `--enable-rcssclient` of autotools, whose default is yes |
| S10 | The files that CMake installs are the same as the ones that autotools installs (except the `.la` files of libtool). The `uninstall` target is taken from rcssmonitor's `cmake/Uninstall.cmake` | The main build system must install the same things |
| S11 | `cmake-helper.sh` has the commands of rcssmonitor's except the selection of Qt: `configure`, `build`, `test`, `run`, `install`, `uninstall`, `dist`, `distcheck`, `clean`, `help`. Its build directory is `build` | The same usage as rcssmonitor's (D2). rcssserver has no Qt |
| S12 | `dist` and `distcheck` are taken from rcssmonitor's `cmake/Dist.cmake` and `cmake/DistCheck.cmake` (the tarball is made by `git archive` of HEAD). The new files of CMake (`cmake-helper.sh`, `cmake/*.cmake`, the tests) are added to `EXTRA_DIST`, so that the tarball of `make dist` can be built with CMake too | D8, and S4 |
| S13 | The user-visible changes (the install prefix, rcssclient, Boost.System) are written in NEWS, in the section of 20.0.0, in the Phase that makes them | NEWS is the record of the changes for the users |
| S14 | On macOS, Boost and bison come from Homebrew, and flex is the one of macOS. Homebrew's bison, which is keg-only, goes first in `PATH`, and `CMAKE_PREFIX_PATH` is the prefix of Homebrew, so that CMake finds Boost. On 2026-12-09, D23 removed macOS from the CI; `docs/build.md` keeps these steps for reference | The bison of macOS (2.3) is too old. The lexers are C++ lexers that include `<FlexLexer.h>`: the flex of Homebrew is keg-only, so its `FlexLexer.h` is not on the include path, and the lexers that it makes would be compiled with the `FlexLexer.h` of macOS |
| S15 | Each smoke test uses its own fixed ports, from its base port to the base port + 3: 16000 (start and stop), 16010 (TCP), 16020 (WebSocket) and 16030 (rcssclient) | The tests can run at the same time (`ctest -j`), and they avoid the default ports (6000 to 6002) of a server that may be running |
| S16 | A smoke test knows that the server is ready when the server replies to the init of a player over UDP, which the test sends again and again. The tests of rcssclient, TCP and WebSocket send it as another team, so that their player is the first of its team | The line "Hit CTRL-C to exit" is not flushed when the output goes to a file, so it may come only at the end |
| S17 | Set the policy CMP0167 to NEW, so that `find_package(Boost)` uses `BoostConfig.cmake` of Boost | CMake 3.30 or later (on the runners of CI) warns that the FindBoost module is removed. Every Boost from 1.70 has `BoostConfig.cmake`, with the target `Boost::boost` |
| S18 | Add `cmake/Uninstall.cmake` and the files of `test/` to `EXTRA_DIST` in Phase 2, which adds them, instead of Phase 3 (S12) | CI builds the tarball of `make dist` with CMake (S4), and `add_subdirectory(test)` needs `test/CMakeLists.txt` |
| S19 | `./cmake-helper.sh run` runs `build/rcssserver` in the project root, as rcssmonitor's runs rcssmonitor there. The `.gitignore` ignores the logs that rcssserver writes in the current directory by default: `/*.rcg`, `/*.rcl`, `/*.kwy`, and the compressed game logs and text logs (`.gz`) | The paths in the arguments are relative to the project root, as for the other commands. The game log and the text log are on by default, and would show up in `git status` |
| S20 | `.gitattributes` excludes the development files from the tarball of `git archive` (`export-ignore`): `.gitattributes`, `.gitignore`, `.github`, `docs/plan` and `docs/dev`, as in rcssmonitor | The tarball of `make dist` does not have them either |
| S21 | CI runs `./cmake-helper.sh distcheck` in every job of `cmake` (Ubuntu 24.04, 26.04 and macOS), after the tests, instead of only on Ubuntu 26.04 (4.3.1). Since D23, the jobs of `cmake` are on Ubuntu only | Nothing else checks the install, the RPATH (`@loader_path`) and `uninstall` on macOS. The build directory of the job is used, so `cmake-helper.sh` does not configure again |
| S22 | `distcheck` checks that the installed rcssserver starts without `LD_LIBRARY_PATH` by `rcssserver --help`, with `RCSS_CONF_DIR` in its work directory. The output must begin with `rcssserver-VERSION` and have the usage. `--help` exits with 1 | rcssserver has no `--version`, which rcssmonitor's `distcheck` uses here. The libraries are loaded before `main` runs, so the output shows that they are found |
| S23 | The check of the versions (D9) is the CTest test `version` (`test/check_version.cmake`, run by `cmake -P`), instead of a step of CI (4.4.1). It also checks that the first 15 lines of NEWS have the version, as `check-news` of `make dist` does | The test runs in every CMake job of CI, in `distcheck`, on the tarball of `make dist`, and locally by `./cmake-helper.sh test`. It needs no Python. The check of NEWS tells a developer who builds with CMake only what `make dist` would refuse |

### 3.3 To be decided at the start of a Phase

- Phase 1: the name of the macOS runner and the packages of Homebrew. Whether a warning is an error in CI (`-Werror`). Decided at the start of Phase 1: D10, D11, S14.
- Phase 2: how the smoke tests start and stop rcssserver (ports, a temporary configuration directory, logs), and whether they use rcssclient or another client. Decided at the start of Phase 2: D13–D15, S15, S16.
- Phase 4: the structure of README, and whether the details go to a separate file (rcssmonitor has `docs/build.md`). The name and the content of the guide for developers under `docs/dev/` (D17). Decided at the start of Phase 4: D19, D20.

## 4. Design

### 4.1 Phase 1: CI with GitHub Actions

#### 4.1.1 Design

- Add `.github/workflows/ci.yml` with the jobs:

  | Job | Runner | Content |
  |---|---|---|
  | CMake, Ubuntu 24.04 / 26.04 | `ubuntu-24.04`, `ubuntu-26.04` | Install the packages from apt, configure, build, and start rcssserver (S6) |
  | CMake, macOS | `macos-26` (D10) | Install Boost and bison from Homebrew (S14), configure, build, and start rcssserver |
  | autotools | `ubuntu-26.04` | `./bootstrap`, `./configure`, `make`, `make distcheck`, and build the tarball of `make dist` with CMake (S4) |

- Remove `.circleci/config.yml` (D1).
- Remove the request for the library of Boost.System (S5). The other Boost requirements stay (1.70 or later, header-only).
- If `make distcheck` or the CMake build of the tarball fails because of a missing file, add the file to `EXTRA_DIST`.

#### 4.1.2 Implementation (2026-12-08)

- `.github/workflows/ci.yml`:
  - The `cmake` job is a matrix of `ubuntu-24.04`, `ubuntu-26.04` and `macos-26` (D4, D10). On Ubuntu, it installs `build-essential`, `cmake`, `bison`, `flex`, `libfl-dev`, `libboost-dev` and `zlib1g-dev` from apt. `libfl-dev` has `FlexLexer.h`, which the C++ lexers include; `flex` only recommends it, and the packages are installed with `--no-install-recommends`. On macOS, it installs `boost` and `bison` from Homebrew, puts Homebrew's bison first in `PATH`, and sets `CMAKE_PREFIX_PATH` to the prefix of Homebrew (S14). It configures (Release), builds, and starts rcssserver (S6).
  - The start of rcssserver: rcssserver runs with a temporary configuration directory (`RCSS_CONF_DIR`) in a temporary working directory. It must still run after 3 seconds, and stop within 10 seconds on SIGINT.
  - The `autotools` job on `ubuntu-26.04` runs `./bootstrap`, `./configure`, `make` and `make distcheck`, and builds the tarball of `make dist` with CMake (S4).
  - No `-Werror` (D11).
- Removed `.circleci/config.yml` (D1).
- Boost.System (S5): `find_package(Boost 1.70.0 REQUIRED)` in `CMakeLists.txt`. Removed `AX_BOOST_SYSTEM` from `configure.ac`, `$(BOOST_SYSTEM_LIB)` from `src/Makefile.am`, and `m4/ax_boost_system.m4`.
- Boost.Filesystem (D12): removed `$(BOOST_FILESYSTEM_LIB)` from `src/Makefile.am`, and the lines commented out from `configure.ac`, `rcss/conf/Makefile.am` and `rcss/conf/CMakeLists.txt`. Removed from `rcss/CMakeLists.txt` the `target_link_libraries` of `RCSSBase`, which had nothing but the line commented out. No change for the users, so NEWS has nothing on it.
- NEWS: the library of Boost.System is no longer required (S13).
- Found that rcssserver finds the home directory from the password database, not from HOME, so a temporary HOME does not move its configuration files. `RCSS_CONF_DIR` does (S6).
- `EXTRA_DIST` needed no change.
- Checked before the commit (locally, Ubuntu 24.04):
  - The CMake build of the working tree passes. CMake finds Boost 1.83 by its `BoostConfig.cmake`. There is one warning (`-Wshift-negative-value` in `rcss/clang/clangutil.cpp:88`), as before the change.
  - In a copy of the working tree, `./bootstrap`, `./configure` (which no longer checks for the library of Boost.System), `make` and `make distcheck` pass, and the tarball `rcssserver-19.0.0.tar.gz` is built with CMake.
  - The start of rcssserver (the same steps as in CI) passes for the CMake build, the autotools build and the CMake build of the tarball: rcssserver runs for 3 seconds, stops on SIGINT with the status 0, and writes its configuration files and game logs only in the temporary directory.
  - Neither the rcssserver of CMake nor the one of autotools links a library of Boost (`readelf -d`).
  - `.github/workflows/ci.yml` is parsed as YAML.
  - macOS is checked in CI only.

### 4.2 Phase 2: CMake on a par with autotools, smoke tests

#### 4.2.1 Design

- `cmake_minimum_required(VERSION 3.22)` (S7).
- The default install prefix is `~/.local` when it is not given (D7), and the RPATH is set (S8).
- `ENABLE_RCSSCLIENT` (S9).
- `uninstall` target (S10).
- Compare the files that CMake installs with the ones that autotools installs, with `DESTDIR`, and make them the same (S10).
- `enable_testing()` and the smoke tests (D6). The CI jobs of CMake (Ubuntu and macOS) run `ctest`, in place of the start of rcssserver of Phase 1.
- NEWS (S13).

#### 4.2.2 Implementation (2026-12-08)

- `CMakeLists.txt`:
  - `cmake_minimum_required(VERSION 3.22)` (S7), and the policy CMP0167 set to NEW (S17).
  - The option `ENABLE_RCSSCLIENT` (default `ON`) (S9).
  - The default install prefix is `$HOME/.local` when `CMAKE_INSTALL_PREFIX` is not given (D7). It is set before `include(GNUInstallDirs)`.
  - `CMAKE_INSTALL_RPATH` is `$ORIGIN/../<libdir>`, `@loader_path/../<libdir>` on macOS, or the libdir if it is absolute (S8).
  - The `uninstall` target runs `cmake/Uninstall.cmake` with the package's own directories `rcss/clang`, `rcss/conf`, `rcss/gzip` and `rcss` (S10).
  - `enable_testing()` and `add_subdirectory(test)` (D6).
- `src/CMakeLists.txt`: rcssclient is built and installed if `ENABLE_RCSSCLIENT` is on (S9).
- `cmake/Uninstall.cmake`: taken from rcssmonitor's, with the minimum version 3.22. It keeps `include/rcss` while it has files, e.g. the headers of rcssmonitor (`include/rcss/rcg`).
- `test/smoke_test.py` (D14, D15): the tests `start_stop` (the init of a player over UDP, SIGINT, the exit status 0, and the game log and the text log), `rcssclient`, `tcp` and `websocket`. The server runs in a temporary directory, which is also `RCSS_CONF_DIR`. The directory is removed if the test passes, and kept with the output of the server shown otherwise. The readiness is checked by UDP (S16).
- `test/CMakeLists.txt`: the four tests, with their base ports (S15) and a timeout of 60 seconds. The test of rcssclient only with `ENABLE_RCSSCLIENT`. None if Python 3 is not found (D14).
- `Makefile.am`: `cmake/Uninstall.cmake`, `test/CMakeLists.txt` and `test/smoke_test.py` in `EXTRA_DIST` (S18).
- `.github/workflows/ci.yml`: the `cmake` job runs `ctest` in place of the start of rcssserver of Phase 1 (S6). The `autotools` job also runs `ctest` on the CMake build of the tarball.
- NEWS: the changes of the CMake build (S13).
- The files that CMake installs were already the same as autotools', except rcssclient and the `.la` files. `libX.so` points to `libX.so.N` with CMake and to `libX.so.N.0.0` with libtool, and both reach the same file.
- `docs/dev/todo.md`: the scripts of `test-connection/` (D16).
- Checked before the commit (locally, Ubuntu 24.04):
  - The CMake build passes, with one warning as before. The default install prefix in the cache is `~/.local`.
  - `ctest`: the four smoke tests pass (about 0.2 seconds each, with `-j4`). A test fails, with the output of the server, if the server exits at once.
  - Installed to a temporary prefix: `bin/rcssserver`, `bin/rcssclient` and the libraries have the RUNPATH `$ORIGIN/../lib`. The installed rcssserver finds the libraries without `LD_LIBRARY_PATH` (`ldd`), runs for 3 seconds and stops on SIGINT with the status 0.
  - The `uninstall` target removes all the installed files and the empty `include/rcss`, and leaves the empty `bin`, `include` and `lib`.
  - With `-DENABLE_RCSSCLIENT=OFF`, rcssclient is not built, and there are three tests.
  - Installed with `DESTDIR`, CMake installs the same 45 files as autotools, except the three `.la` files.
  - In a copy of the working tree, `./bootstrap`, `./configure`, `make` and `make distcheck` pass. The tarball has `cmake/Uninstall.cmake`, `test/CMakeLists.txt` and `test/smoke_test.py`, is built with CMake, and `ctest` passes on it.
  - `.github/workflows/ci.yml` is parsed as YAML.
  - macOS, and CMake 3.30 or later (S17), are checked in CI only.

### 4.3 Phase 3: cmake-helper.sh, dist and distcheck

#### 4.3.1 Design

- `cmake-helper.sh` (S11). It prints each command before it runs it, as rcssmonitor's does.
- `cmake/Dist.cmake` and `cmake/DistCheck.cmake`, and the targets `dist` and `distcheck` (S12). The tarball is `rcssserver-VERSION.tar.gz`, as `make dist` names it, so the `.gitignore` already ignores it.
- Add the new files to `EXTRA_DIST` (S12).
- A CI job runs `./cmake-helper.sh distcheck` on Ubuntu 26.04.

#### 4.3.2 Implementation (2026-12-08)

- `cmake-helper.sh` (S11): taken from rcssmonitor's, without the selection of Qt. The build directory is `build`.
  - `test` runs `ctest --test-dir build --output-on-failure` (CMake 3.20 or later), as CI does.
  - `run` runs `build/rcssserver` in the project root (S19).
  - The commands other than `run` and `install` take no argument, and stop with an error if one is given. `clean` has no `all`, which removes the build directories of the versions of Qt in rcssmonitor's.
  - The help says that the tarball of a release is made by `make dist`.
- `cmake/Dist.cmake` and `cmake/DistCheck.cmake` (S12): taken from rcssmonitor's, with the minimum version 3.22.
  - `DistCheck.cmake` checks that the executables (`rcssserver`, `rcssclient`, `rcsoccersim`) and a header of each library are installed.
  - It starts the installed rcssserver by `--help` (S22), and checks that `uninstall` leaves no file and no `include/rcss`.
  - It has no check of the desktop entry or of Qt, which rcssmonitor's has.
- `CMakeLists.txt`: the targets `dist` and `distcheck`. The package name is `rcssserver`, and the version is the one of `project()`. The cache variable `RCSSSERVER_DIST_DIR` is the directory of the tarball (default: the top source directory).
- `.gitattributes` (S20).
- `.gitignore`: the logs of rcssserver in the project root (S19). The comment on the tarball says that the `dist` target makes one of the same name.
- `Makefile.am`: `cmake-helper.sh`, `cmake/Dist.cmake` and `cmake/DistCheck.cmake` in `EXTRA_DIST` (S12).
- `.github/workflows/ci.yml`: the step "distcheck of CMake" runs `./cmake-helper.sh distcheck` after the tests in every job of `cmake` (S21).
- NEWS: `cmake-helper.sh`, `dist` and `distcheck` (S13).
- Checked before the commit (locally, Ubuntu 24.04). The checks ran in a git repository made from a copy of the working tree:
  - `help` works. An unknown command fails with a message, and so do an argument to `build`, `uninstall` before `install`, an unknown option of `install`, and `--prefix` without a directory.
  - `configure`, `build` and `test` work, and the four smoke tests pass.
  - `run -- --help` prints the version. `run` starts the server, which writes the game log and the text log in the project root. Git ignores them.
  - `install --prefix DIR` and `install --prefix=DIR` work. The installed rcssserver has the RUNPATH `$ORIGIN/../lib`, and starts without `LD_LIBRARY_PATH`. `uninstall` leaves no file.
  - `dist` makes a tarball of 277 files. `cmake-helper.sh` in it is executable, and it has none of the files of S20. With an uncommitted change, `dist` warns.
  - `distcheck` passes: the build, the four tests, the install, the start of the installed rcssserver and `uninstall`. It removes `build/distcheck` at the end.
  - `CMAKE_ARGS` configures again: with `-DENABLE_RCSSCLIENT=OFF`, there are three tests. `JOBS` sets the number of build jobs. Run from another directory, the script uses the `build` directory of the project.
  - `clean` removes `build`, says so when there is no `build`, and refuses to remove a `build` without `CMakeCache.txt`.
  - In a copy of the working tree, `./bootstrap`, `./configure`, `make` and `make distcheck` pass. The tarball of `make dist` has `cmake-helper.sh` (executable), `cmake/Dist.cmake` and `cmake/DistCheck.cmake`.
  - In the extracted tarball of `make dist`, `./cmake-helper.sh test` passes with the four tests. `./cmake-helper.sh dist` fails, because the directory is not a git working tree.
  - CMake and the compiler give no new warning (one warning in `rcss/clang/clangutil.cpp:88`, as before).
  - `.github/workflows/ci.yml` is parsed as YAML.
  - macOS is checked in CI only.

### 4.4 Phase 4: README, docs/dev/release.md, the check of the versions

#### 4.4.1 Design

- README: CMake and `cmake-helper.sh` first, autotools next. Replace the badge of CircleCI with the one of GitHub Actions. The packages to install on Ubuntu include `libfl-dev` (4.1.2).
- `docs/dev/release.md` (in English): the files that have the version (`CMakeLists.txt`, `configure.ac`, NEWS), the years of the copyright, `make dist` (with `check-news`), the tag, and the release on GitHub.
- A CI step that checks that `CMakeLists.txt` and `configure.ac` have the same version (D9).
- The steps of the build and the tests for developers, in a file under `docs/dev/` (D17).

#### 4.4.2 Implementation (2026-12-09)

- `README.md` (D19): rewritten in the form of rcssmonitor's README.
  - The badge of the CI of GitHub Actions, in place of the one of CircleCI.
  - The quick start: the requirements, the packages of Ubuntu (with `libfl-dev`), the build with CMake, and `cmake-helper.sh`.
  - Installing (`~/.local`, without `LD_LIBRARY_PATH`) and uninstalling (the `uninstall` target).
  - Using the server: the configuration files and `RCSS_CONF_DIR`, the logs, rcssclient, `rcsoccersim`, and a section on TCP and WebSocket.
  - Removed what no longer holds: C++14 and Boost 1.44, the options of `configure` that are gone (`--enable-fast_scanner` and `--enable-debug`), `LD_LIBRARY_PATH`, and removing the files of `install_manifest.txt` by hand.
- `docs/build.md` (D19): the requirements, the dependencies on Ubuntu and on macOS (S14), `cmake-helper.sh`, the CMake options, installing and uninstalling, the tests, the source tarball, the build with autotools (its options, `ldconfig` for `/usr/local`, the RPATH of libtool), and notes. In `EXTRA_DIST`.
- `docs/dev/development.md` (D17, D20): getting the source and the branches, building, running the server that was built (with `RCSS_CONF_DIR`), the tests and how to add a smoke test, the CI and how to reproduce it, adding files to both build systems (`EXTRA_DIST`), the versions, and the plans and the to-do list. It is not in the tarballs (S20).
- `docs/dev/release.md` (D9): what is easy to forget (written for any release, D21), the version and the sonames of the libraries, the copyright of `src/version.h`, NEWS and ChangeLog, the checks, the merge and the tag, the tarball of `make dist` and the release on GitHub, and what to do after the release.
- `test/check_version.cmake` and the test `version` in `test/CMakeLists.txt`, before the check of Python 3 (S23). `test/check_version.cmake` in `EXTRA_DIST`.
- `.github/workflows/ci.yml`: the comment of the step of the tests mentions the test `version`. The CI runs it with the other tests.
- NEWS: the test `version`, and README and `docs/build.md`.
- The documents follow D21. No version of a release is written in them, nor in the comments of `test/check_version.cmake`: `X.Y.Z` and `<last version>` stand for them. `docs/dev/release.md` points to the files that have the sonames and the copyright, instead of their values. README and `docs/dev/development.md` point to the table of the requirements of `docs/build.md`. The runners of the CI and the ports of the tests are not written.
- Found that a build of autotools in the source tree puts `config.h` in the top source directory, and that the CMake build of the same tree includes it in place of its own: `rcss/clang` and `rcss/conf` put the top source directory before the build directory in their include directories. Documented in `docs/build.md` (Notes) and `docs/dev/development.md`, and recorded in `docs/dev/todo.md` to be fixed later (D22).
- Checked before the commit (locally, Ubuntu 24.04). The checks ran in a git repository made from a copy of the working tree:
  - `./cmake-helper.sh test`: the five tests pass (`version` and the four smoke tests).
  - The test `version` fails, with a message, when `configure.ac` has another version (19.0.1), and when the first lines of NEWS do not have the version. It passes again when they are restored.
  - Without Python 3 (`-DCMAKE_DISABLE_FIND_PACKAGE_Python3=TRUE`), only the test `version` is added. With `-DENABLE_RCSSCLIENT=OFF`, there are four tests.
  - `./cmake-helper.sh distcheck` passes, with the five tests. The tarball of `git archive` has `docs/build.md`, and not `docs/dev`.
  - In a copy of the working tree, `./bootstrap`, `./configure` and `make -j4 distcheck` pass. The tarball of `make dist` has `docs/build.md` and `test/check_version.cmake`, and `./cmake-helper.sh test` in it passes with the five tests.
  - The relative links of `README.md`, `docs/build.md`, `docs/dev/development.md` and `docs/dev/release.md`, and their anchors, point to files and headings that exist. They were checked again after the changes for D21, and so was `test/check_version.cmake`.
  - After the changes for D21, the only versions left in the documents are the minimum versions in the table of the requirements of `docs/build.md`.
  - CMake and the compiler give no new warning.
  - macOS is checked in CI only.

### 4.5 CI: the autotools job made faster (not a Phase)

#### 4.5.1 Design

- In the run of CI for Phase 3, the autotools job took 5m29s, the longest of the jobs. `make distcheck` took 2m39s, because it was run without `-j` and built the tarball with one job. The build in the source tree before it took 1m16s.
- Remove the build in the source tree, and run `make -j"$(nproc)" distcheck` (D18). `-j` is passed to the inner builds of `make distcheck`.

#### 4.5.2 Implementation (2026-12-08)

- `.github/workflows/ci.yml`: removed the step "Build" of the `autotools` job. The step "distcheck" runs `make -j"$(nproc)" distcheck` (D18).
- Checked before the commit (locally, Ubuntu 24.04), in a copy of the working tree:
  - `./bootstrap`, `./configure` and `make -j4 distcheck` (4 jobs, as the runners of CI have 4 CPUs) pass without a build before them. `make -j4 distcheck` took 39 seconds.
  - The tarball has the same 293 files as the one made after the build in the source tree.
  - `.github/workflows/ci.yml` is parsed as YAML.

### 4.6 CI and documents: macOS removed from the CI (not a Phase)

#### 4.6.1 Design

- Hidehisa has no Mac, so a failure only on macOS can be fixed only by trying in the CI. In the runs of the CI for Phase 4 and for https://github.com/rcsoccersim/rcssserver/pull/167 , the macOS job did not start ("The job was not acquired by Runner of type hosted even after multiple attempts"), and passed only when it was run again.
- Remove macOS from the CI, and write in the documents that macOS is not supported. Keep the steps for macOS in `docs/build.md` for reference (D23).

#### 4.6.2 Implementation (2026-12-09)

- `.github/workflows/ci.yml`: removed `macos-26` from the matrix of the `cmake` job, and the step that installed the packages of Homebrew. The step that installs the packages of apt has no condition now.
- `docs/build.md`: the requirements say that rcssserver is developed and tested on Ubuntu, and that macOS is not supported. The section of macOS is "macOS (not supported)": the steps are for reference, were checked in the CI in the past but not enough on a real Mac, and are not checked any more. The note on the bison of macOS moved from the table of the requirements to the section.
- `docs/dev/development.md`: the table of the CI has Ubuntu only. It points to the section of macOS of `docs/build.md`.
- `README.md`: the pointer to `docs/build.md` no longer names macOS.
- `docs/dev/todo.md`: the item of the warnings no longer points to the warnings of macOS in the log of the CI.
- `CMakeLists.txt` is unchanged: the RPATH for macOS (`@loader_path`) stays.
- Checked before the commit (locally):
  - `.github/workflows/ci.yml` is parsed as YAML, and has no step for macOS.
  - The relative links of the documents and their anchors, including the ones to the section of macOS, point to files and headings that exist.

## 5. Phases

| # | Work | Completion criteria |
|---|---|---|
| 1 | §4.1: `.github/workflows/ci.yml`, removal of `.circleci/config.yml`, removal of the request for Boost.System | All the jobs pass on `feature/dev-environment`. The local CMake and autotools builds pass |
| 2 | §4.2: CMake on a par with autotools, smoke tests, NEWS | CMake installs the same files as autotools (compared with `DESTDIR`). The installed rcssserver starts without `LD_LIBRARY_PATH`. `ctest` passes locally and in CI |
| 3 | §4.3: `cmake-helper.sh`, `dist`, `distcheck`, `EXTRA_DIST` | All the commands of `cmake-helper.sh` work locally. `distcheck` passes locally and in CI. The tarball of `make dist` has the new files |
| 4 | §4.4: README, `docs/dev/release.md`, the guide for developers (D17), the check of the versions | The check of the versions passes in CI, and fails when the versions differ (checked locally). Hidehisa has read README, `docs/dev/release.md` and the guide for developers |

## 6. Tests

- CI (Phase 1 and later): the CMake builds on Ubuntu 24.04, Ubuntu 26.04 and macOS (until D23), the autotools build and `make distcheck`, and the CMake build of the tarball of `make dist`.
- Smoke tests (Phase 2 and later), run by `ctest` locally and in CI.
- Local checks in the sandbox (Ubuntu 24.04): the CMake build, the autotools build in a copy of the working tree in the scratchpad, `ctest`, the install with `DESTDIR`, and the commands of `cmake-helper.sh`.
- macOS was checked in CI only, until D23 removed it from the CI.

## 7. Files to change (expected)

| File | Phase | Change |
|---|---|---|
| `.github/workflows/ci.yml` | 1–4 | New |
| `.circleci/config.yml` | 1 | Removed |
| `CMakeLists.txt` | 1–3 | Boost.System, `cmake_minimum_required`, the install prefix, the RPATH, `uninstall`, `dist`, `distcheck`, `enable_testing()` |
| `configure.ac`, `src/Makefile.am`, `m4/ax_boost_system.m4`, `rcss/CMakeLists.txt`, `rcss/conf/CMakeLists.txt`, `rcss/conf/Makefile.am` | 1 | Boost.System, Boost.Filesystem |
| `Makefile.am` (and others) | 1–4 | `EXTRA_DIST` |
| `src/CMakeLists.txt` | 2 | rcssclient |
| `cmake/Uninstall.cmake`, `cmake/Dist.cmake`, `cmake/DistCheck.cmake` | 2, 3 | New |
| `test/CMakeLists.txt`, `test/smoke_test.py` | 2 | New: the smoke tests (D13) |
| `cmake-helper.sh` | 3 | New |
| `.gitattributes` | 3 | New: the files excluded from the tarball of `git archive` (S20) |
| `.gitignore` | 3 | The logs of rcssserver in the project root (S19) |
| `test/check_version.cmake` | 4 | New: the test `version` (S23) |
| `NEWS` | 1–4 | The changes for the users |
| `README.md` | 4 | Rewritten (D19) |
| `docs/build.md` | 4 | New: the details of the build for the users (D19) |
| `docs/dev/release.md` | 4 | New |
| `docs/dev/development.md` | 4 | New: the guide of the build and the tests for developers (D17, D20) |
| `docs/dev/todo.md` | (with this plan) | New: the work left for later (§8) |

## 8. Out of scope

- Unit tests, and what to do with `src/playerparamtest.cpp` and `src/serverparamtest.cpp` (D6). Recorded in `docs/dev/todo.md`.
- CI on Ubuntu 22.04, the oldest supported environment (D4). Recorded in `docs/dev/todo.md`.
- Removing the warnings and making them errors in CI (`-Werror`) (D11). Recorded in `docs/dev/todo.md`.
- Updating the scripts of `test-connection/`, putting them in the repository, and running some of them in CI (D16). Recorded in `docs/dev/todo.md`.
- Fixing the CMake build that includes the `config.h` of a build of autotools in the same source tree (D22). Recorded in `docs/dev/todo.md`.
- Making the release tarball with CMake, and removing autotools (D3).
- The protection of the branches on GitHub (CI required on `develop` and `master`). It is a setting of GitHub, which Hidehisa changes after Phase 1 if needed.

## 9. Risks

- Ubuntu 22.04 is not checked by CI (D4). A use of a feature of CMake newer than 3.22, or of Boost newer than 1.74, is not caught. `cmake_minimum_required(VERSION 3.22)` does not stop the use of newer commands.
- macOS is not tested since D23. A change that breaks the build on macOS is not caught, and the steps for macOS in `docs/build.md` may become wrong.
- The tarball of `make dist` may lack files that the CMake build needs. The CMake build of the tarball in CI (S4) finds them.

## 10. Record

### 2026-12-08: The plan is drafted

- The .gitignore was added before this plan (https://github.com/rcsoccersim/rcssserver/pull/161 ).
- Decided D1–D9 with Hidehisa (D1 and D2 on 2026-12-07).
- Found that both builds request the library of Boost.System, which Boost 1.89 removed (S5).
- Created `docs/dev/todo.md` with the work left for later (§8).

### 2026-12-08: The plan is confirmed

- Hidehisa reviewed the plan.
- Assigned the plan ID SRV-01, and created the plan Issue (https://github.com/rcsoccersim/rcssserver/issues/162 ) and the Issues of Phase 1 to 4 (https://github.com/rcsoccersim/rcssserver/issues/163 to https://github.com/rcsoccersim/rcssserver/issues/166 ), all in the Project. No follow-up in another repository is needed (§1).

Next: Phase 1 (§4.1), after Hidehisa confirms its start.

### 2026-12-08: Phase 1

- Decided D10 (`macos-26`) and D11 (no `-Werror`) with Hidehisa at the start of Phase 1, and S14 (bison and Boost of Homebrew, flex of macOS).
- Implemented §4.1 (4.1.2): the CI with GitHub Actions, the removal of CircleCI, and the removal of the request for the library of Boost.System, with NEWS.
- Decided D12 with Hidehisa during Phase 1, and removed the remains of Boost.Filesystem from the build settings.
- The start of rcssserver in CI uses `RCSS_CONF_DIR`, not HOME (S6).
- The Ubuntu jobs install `libfl-dev`, which has `FlexLexer.h` (4.1.2).
- Added the removal of the warnings and `-Werror` to `docs/dev/todo.md` (D11).
- Checked locally: the CMake build, the autotools build, `make distcheck`, the CMake build of the tarball, and the start of rcssserver (4.1.2).

Next: push, and watch the CI. Then Hidehisa confirms Phase 1.

### 2026-12-08: Phase 2

- Decided D13 (the tests in `test/`), D14 (Python 3), D15 (start and stop, rcssclient, TCP and WebSocket) and D16 (`test-connection/` for later) with Hidehisa at the start of Phase 2, and S15 (the ports) and S16 (the readiness by UDP).
- Implemented §4.2 (4.2.2): CMake 3.22, the install prefix `~/.local`, the RPATH, rcssclient, `uninstall`, and the smoke tests run by `ctest` locally and in CI, with NEWS.
- Set CMP0167 to NEW (S17), and added the new files to `EXTRA_DIST` in this Phase (S18).
- Added the scripts of `test-connection/` to `docs/dev/todo.md` (D16).
- Checked locally: the build, `ctest`, the install and the start without `LD_LIBRARY_PATH`, `uninstall`, `ENABLE_RCSSCLIENT=OFF`, the installed files compared with autotools, `make distcheck`, and the CMake build and `ctest` of the tarball (4.2.2).

Next: push, and watch the CI. Then Hidehisa confirms Phase 2.

### 2026-12-08: Phase 3

- Decided D17 with Hidehisa at the end of Phase 2: the guide of the build and the tests for developers under `docs/dev/`, in Phase 4. Added it to §3.3, §4.4.1, §5 and §7.
- Implemented §4.3 (4.3.2): `cmake-helper.sh`, the targets `dist` and `distcheck`, `EXTRA_DIST` and the step of CI, with NEWS.
- Decided S19 (`run` in the project root, and the logs ignored), S20 (`.gitattributes`), S21 (`distcheck` in every job of `cmake`) and S22 (the start of the installed rcssserver by `--help`).
- Checked locally: every command of `cmake-helper.sh`, `distcheck`, `make distcheck`, and `cmake-helper.sh` in the tarball of `make dist` (4.3.2).

Next: push, and watch the CI. Then Hidehisa confirms Phase 3.

### 2026-12-08: The autotools job of CI made faster

- Decided D18 with Hidehisa after Phase 3: no build in the source tree before `make distcheck`, and `make distcheck` with `-j`, as a fix of CI outside the Phases, without an Issue of its own.
- Implemented §4.5 (4.5.2), and added a row without a Phase to "Phases and Issues".
- Checked locally: `make -j4 distcheck` without a build before it, and the files in its tarball (4.5.2).

Next: push, and watch the CI. Then Phase 4 (§4.4), after Hidehisa confirms its start.

### 2026-12-09: Phase 4

- Decided D19 (README with the essentials, and `docs/build.md` with the details for the users) and D20 (`docs/dev/development.md`, in English only) with Hidehisa at the start of Phase 4.
- Implemented §4.4 (4.4.2): README, `docs/build.md`, `docs/dev/development.md`, `docs/dev/release.md` and the test `version`, with NEWS.
- Decided S23 (the check of the versions as a test of CTest, with the check of NEWS).
- Decided D21 with Hidehisa during Phase 4: the documents do not copy the values whose source is in a file, such as the versions of the releases, so that they need no change at each release.
- Found that the CMake build includes the `config.h` of a build of autotools in the same source tree, and documented it (4.4.2). Decided D22 with Hidehisa: it is fixed later, and is recorded in `docs/dev/todo.md`.
- Checked locally: the five tests, the test `version` when the versions differ, `distcheck`, `make distcheck` and the CMake build of its tarball, and the links of the documents (4.4.2).

Next: push, and watch the CI. Then Hidehisa reads README, `docs/build.md`, `docs/dev/development.md` and `docs/dev/release.md`, and confirms Phase 4. Then the pull request into develop.

### 2026-12-09: macOS removed from the CI

- Decided D23 with Hidehisa after Phase 4, while https://github.com/rcsoccersim/rcssserver/pull/167 was open: macOS is removed from the CI and is not supported, and `docs/build.md` keeps the steps for macOS for reference. A fix outside the Phases, without an Issue of its own.
- Implemented §4.6 (4.6.2), and added a row without a Phase to "Phases and Issues". Added the history to D5, D10, S8, S14 and S21, and changed §6 and §9.
- Checked locally: the YAML of the CI, and the links of the documents (4.6.2).

Next: push to the branch of https://github.com/rcsoccersim/rcssserver/pull/167 , and watch the CI of the pull request. Then the merge into develop.
