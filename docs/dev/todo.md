# To-do

The work that a plan left for later. Each item names the plan and its decision.

## Tests

- Unit tests run by CTest, and what to do with `src/playerparamtest.cpp` and `src/serverparamtest.cpp`, which are in neither build. Left by `docs/plan/2026-12-08-00_dev-environment.md` (D6, §8).

## CI

- CI on Ubuntu 22.04 (CMake 3.22, Boost 1.74), the oldest supported environment. CI runs on Ubuntu 24.04 and 26.04 only. Left by `docs/plan/2026-12-08-00_dev-environment.md` (D4, §8).
- Remove the compiler warnings, and make them errors in CI (`-Werror`). GCC 13 of Ubuntu 24.04 gives one warning (`-Wshift-negative-value` in `rcss/clang/clangutil.cpp:88`); the warnings of the clang of macOS are in the log of CI. Left by `docs/plan/2026-12-08-00_dev-environment.md` (D11, §8).
