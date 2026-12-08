# To-do

The work that a plan left for later. Each item names the plan and its decision.

## Tests

- Unit tests run by CTest, and what to do with `src/playerparamtest.cpp` and `src/serverparamtest.cpp`, which are in neither build. Left by `docs/plan/2026-12-08-00_dev-environment.md` (D6, §8).
- The network regression scripts used for the migration to boost::asio (`docs/plan/2026-10_asio-migration.md` §6). They are not in the repository: Hidehisa keeps them in `test-connection/` of a local working tree. Update them for the later changes (rcssclient on boost::asio, the removal of compressed messages, the paths in their README), put them in the repository, and run in CI the ones that pass or fail by themselves (`tcp_limits.py`, `ws_limits.py`, `exec_fds.py`). The others compare two builds (`udp_scenarios.py`, `tcp_scenarios.py`, `ws_scenarios.py`, `client_check.py` with `compare.py`), need a browser (`ws_browser.py`), or measure the timing (`timing.py`). Left by `docs/plan/2026-12-08-00_dev-environment.md` (D16, §8).

## Build

- The CMake build includes the `config.h` of a build of autotools in the same source tree, in place of its own: `rcss/clang/CMakeLists.txt` and `rcss/conf/CMakeLists.txt` put the top source directory before the build directory in the public include directories of their libraries, which `rcssserver` inherits. Put the build directory first, and remove the note about it from `docs/build.md` (Notes) and `docs/dev/development.md`. Left by `docs/plan/2026-12-08-00_dev-environment.md` (D22, §8).

## CI

- CI on Ubuntu 22.04 (CMake 3.22, Boost 1.74), the oldest supported environment. CI runs on Ubuntu 24.04 and 26.04 only. Left by `docs/plan/2026-12-08-00_dev-environment.md` (D4, §8).
- Remove the compiler warnings, and make them errors in CI (`-Werror`). GCC 13 of Ubuntu 24.04 gives one warning (`-Wshift-negative-value` in `rcss/clang/clangutil.cpp:88`); the warnings of the clang of macOS are in the log of CI. Left by `docs/plan/2026-12-08-00_dev-environment.md` (D11, §8).
