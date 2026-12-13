# -std=c++20 in the CMake build: Plan

| Item | Content |
|---|---|
| Created | 2026-12-12 |
| Last updated | 2026-12-13 |
| Target | rcssserver develop (6539025) |
| Branch | `fix/cmake-cxx-extensions` (from develop; Hidehisa creates it on GitHub) |
| Plan ID | SRV-06 |
| Plan Issue | https://github.com/rcsoccersim/rcssserver/issues/187 (also the Issue of Phase 1, as the plan has one Phase only) |
| Related | The plan that moved to C++20 and kept the two modes: `docs/plan/2026-12-11-00_cxx20-byte-order.md` (D1, S4, S5, 4.2.2), https://github.com/rcsoccersim/rcssserver/issues/175 . The plan of rcssmonitor that found the same difference there: https://github.com/rcsoccersim/rcssmonitor/issues/92 |

## Phases and Issues

| Phase | Content | Implementation record | Issue |
|---|---|---|---|
| 1 | -std=c++20 in the CMake build (§4.1; D1, D2, S1–S3, S5) | 4.1.2 (2026-12-13) | https://github.com/rcsoccersim/rcssserver/issues/187 |

## 1. Purpose and policy

- The CMake build compiles with `-std=gnu++20` (the GNU dialect of C++20), and the autotools build with `-std=c++20` (ISO C++20) (§2). Make the CMake build use `-std=c++20` too.
- Then both builds compile the code in the same mode, and the CMake jobs of the CI check the mode of the autotools build too. Now code that needs the GNU dialect (e.g. the keyword `typeof`, which `-std=c++20` does not have) passes the CMake jobs, and fails only in the autotools job, which runs on Ubuntu 26.04 only. Most GNU extensions, e.g. the statement expressions, are accepted in both modes, and only `-pedantic` warns about them.
- Name the places of the mode in the document for developers, so that the two builds stay the same.
- The code needs no change (§2). The installed files do not change, so rcssmonitor needs no follow-up.

## 2. Current state

On develop 6539025:

- `CMakeLists.txt` sets `CMAKE_CXX_STANDARD 20` and `CMAKE_CXX_STANDARD_REQUIRED ON`, with a comment that points to D1 of `docs/plan/2026-12-11-00_cxx20-byte-order.md`. It does not set `CMAKE_CXX_EXTENSIONS`, so the targets take the default of the compiler, which is the GNU dialect for GCC: the CMake build compiles with `-std=gnu++20`.
- `configure.ac` has `AX_CXX_COMPILE_STDCXX([20], [noext], [mandatory])`, with the comment "C++20, as CMAKE_CXX_STANDARD of CMakeLists.txt". With `noext`, the macro (`m4/ax_cxx_compile_stdcxx.m4`, serial 18) neither checks the default of the compiler nor tries `-std=gnu++20`: it tries `-std=c++20` first, and adds it to `CXX`.
- The difference is older than C++20. 19.0.0 had `CMAKE_CXX_STANDARD 17` without `CMAKE_CXX_EXTENSIONS` (`-std=gnu++17`) and `AX_CXX_COMPILE_STDCXX_17(noext)` (`-std=c++17`). `docs/plan/2026-12-11-00_cxx20-byte-order.md` kept the options of both builds (S4, S5), and recorded `-std=gnu++20` of the CMake build (4.2.2).
- The CI: the jobs `cmake` (`ubuntu-24.04` and `ubuntu-26.04`) and `cmake-oldest` (the container `ubuntu:22.04`) build with `-std=gnu++20`. The job `autotools` (`ubuntu-26.04`) builds with `-std=c++20` in `make distcheck`, so the code already compiles with `-std=c++20` with the GCC of Ubuntu 26.04.
- Checked on 2026-12-12 on Ubuntu 24.04 (GCC 13.3, CMake 3.28): the working tree built with CMake (Release, as in the CI) in the scratchpad, with `-DCMAKE_CXX_EXTENSIONS=OFF` and no file changed. All the 107 compile commands have `-std=c++20`, the compiler gives no warning, and `ctest` passes the 8 tests.
- Not checked: GCC 11 and Boost 1.74 of Ubuntu 22.04 with `-std=c++20` (the job `cmake-oldest` checks them in the CI), and Clang.
- Checked on 2026-12-12 with GCC 13.3, by `-fsyntax-only` on small sources: the keyword `typeof` is an error with `-std=c++20`, and accepted with `-std=gnu++20`. A statement expression is accepted with both, and `-pedantic` warns about it with `-std=c++20`.
- The CMake build exports no target (no `install(EXPORT)`), and sets no compile feature. The installed files are the libraries, their headers and the programs. The headers do not change, and no installed file records the mode.
- `docs/dev/development.md` (Versions) names the settings that the two builds keep the same: the version, and the minimum versions of CMake and Boost. It does not name the C++ standard or its mode.
- rcssmonitor has the same difference, which was found in https://github.com/rcsoccersim/rcssmonitor/issues/92 .

## 3. Decisions

### 3.1 Decisions of the maintainer

| # | Content | Date | When |
|---|---|---|---|
| D1 | The CMake build compiles with `-std=c++20` (ISO C++20), not with `-std=gnu++20` (the GNU dialect), as the autotools build does | 2026-12-12 | Before the plan |
| D2 | NEWS is not changed. S4 is withdrawn | 2026-12-12 | While the draft of the plan was reviewed |

### 3.2 Design decisions (Claude)

| # | Content | Reason |
|---|---|---|
| S1 | `CMakeLists.txt`: `set(CMAKE_CXX_EXTENSIONS OFF)` after `CMAKE_CXX_STANDARD_REQUIRED`. The comment above the three lines says the mode, and points to D1 of this plan too | It sets the default of the property `CXX_EXTENSIONS` of every target, as `CMAKE_CXX_STANDARD` does for `CXX_STANDARD`. The targets are created after it, in the subdirectories. The trial of §2 gave it on the command line, with the same effect |
| S2 | `configure.ac`: only the comment changes. It says that `CMakeLists.txt` sets the same mode (`CMAKE_CXX_STANDARD` and `CMAKE_CXX_EXTENSIONS`), and points to D1 of this plan too | The autotools build already has the mode of D1 |
| S3 | `docs/dev/development.md` (Versions): an item that the C++ standard and its mode are in `CMakeLists.txt` (`CMAKE_CXX_STANDARD` and `CMAKE_CXX_EXTENSIONS`) and in `configure.ac` (`AX_CXX_COMPILE_STDCXX` with `noext`), to be changed together | The section names the other settings that the two builds keep the same. Nothing named the mode, and the two builds differed already in 19.0.0 (§2) |
| S4 | Withdrawn by D2. NEWS: a line in "Changes of the CMake build" of the section of 20.0.0: the CMake build compiles with `-std=c++20` (ISO C++20), as configure does, instead of the GNU dialect (`-std=gnu++17` in 19.0.0) | A developer who builds with CMake sees why code that needs the GNU dialect no longer compiles. As `docs/plan/2026-12-09-00_cmake-include-order.md` (S4) |
| S5 | `docs/plan/2026-12-11-00_cxx20-byte-order.md` is not changed: its record of `-std=gnu++20` (4.2.2) stays | A plan records its own time (S3 of that plan) |

## 4. Design

### 4.1 Phase 1: -std=c++20 in the CMake build

#### 4.1.1 Design

- `CMakeLists.txt`: `set(CMAKE_CXX_EXTENSIONS OFF)`, and the comment (D1, S1).
- `configure.ac`: the comment (S2).
- `docs/dev/development.md`: the item in Versions (S3).
- NEWS is not changed (D2).

#### 4.1.2 Implementation (2026-12-13)

- `CMakeLists.txt`: `set(CMAKE_CXX_EXTENSIONS OFF)` after `CMAKE_CXX_STANDARD_REQUIRED`. The comment above the three lines says ISO C++20 (`-std=c++20`), not the GNU dialect (`-std=gnu++20`), as `configure.ac` asks by `noext`, and points to D1 of this plan besides D1 of `docs/plan/2026-12-11-00_cxx20-byte-order.md` (D1, S1).
- `configure.ac`: the comment says ISO C++20 (`-std=c++20`, `noext`), as `CMAKE_CXX_STANDARD` and `CMAKE_CXX_EXTENSIONS` of `CMakeLists.txt`, and points to D1 of this plan too. `AX_CXX_COMPILE_STDCXX` is not changed (S2).
- `docs/dev/development.md` (Versions): an item that the C++ standard and its mode are in `CMakeLists.txt` (`CMAKE_CXX_STANDARD`, and `CMAKE_CXX_EXTENSIONS` off) and in `configure.ac` (`AX_CXX_COMPILE_STDCXX` with `noext`), that both builds compile with `-std=c++20`, and that they are changed together (S3).
- NEWS is not changed (D2).
- Checked before the commit, on Ubuntu 24.04 (GCC 13.3, CMake 3.28):
  - The CMake build of Release, as in the CI, in the scratchpad: all the 107 commands of `compile_commands.json` have `-std=c++20`, the compiler gives no warning, and `ctest` passes the 8 tests.
  - The CMake build of Debug in `build`, rebuilt from the start: all the 107 commands have `-std=c++20`, and `ctest` passes the 8 tests. The only warnings are the two `-Wfree-nonheap-object` in the parsers that bison generates, which `docs/dev/todo.md` has.
  - In a copy of the working tree: `./bootstrap` warns only on lines of `configure.ac` that this Phase does not change (`AC_PROG_LEX`, the escaped quotes and `AC_PROG_LIBTOOL`). `./configure` adds `-std=c++20`, as before (`CXX = g++ -std=c++20`), and `make distcheck` passes with no warning of the compiler.

## 5. Phases

| # | Work | Completion criteria |
|---|---|---|
| 1 | §4.1: `CMakeLists.txt`, the comment of `configure.ac`, `docs/dev/development.md` | Locally, the CMake builds compile every source with `-std=c++20` with no new warning, and `ctest` passes. `make distcheck` passes in a copy of the working tree. All the jobs of the CI pass |

## 6. Tests

- Local, on Ubuntu 24.04 (GCC 13.3, CMake 3.28):
  - The CMake build of Release, as in the CI, in the scratchpad: `-std=c++20` in all the commands of `compile_commands.json`, no warning, and `ctest`.
  - The CMake build of Debug in `build`, rebuilt from the start: `-std=c++20` for all the sources, no warning other than the ones in `docs/dev/todo.md`, and `ctest`.
  - In a copy of the working tree: `./bootstrap`, `./configure` (`-std=c++20`, as before) and `make distcheck`.
- CI: all the jobs. The job `cmake-oldest` checks GCC 11 and Boost 1.74 with `-std=c++20`, which the local checks do not.

## 7. Files to change (expected)

| File | Phase | Change |
|---|---|---|
| `CMakeLists.txt` | 1 | `CMAKE_CXX_EXTENSIONS OFF`, and the comment |
| `configure.ac` | 1 | The comment only |
| `docs/dev/development.md` | 1 | The item in Versions |

## 8. Record

### 2026-12-12: The plan is drafted

- The work of https://github.com/rcsoccersim/rcssmonitor/issues/92 found that the CMake build of rcssmonitor uses `-std=gnu++20` and its autotools build `-std=c++20`. Checked rcssserver: it has the same difference (§2).
- Checked by a trial that the CMake build with `-DCMAKE_CXX_EXTENSIONS=OFF` compiles with `-std=c++20` and passes `ctest`, without any change of the code (§2). Checked which GNU extensions GCC accepts in each mode (§2).
- Decided D1 with Hidehisa, and that the change is a plan of its own with one Phase, SRV-06.
- While the draft was reviewed, Hidehisa decided D2: NEWS is not changed, and S4 is withdrawn.

Next: Hidehisa reviews the plan. Then the plan Issue, which is also the Issue of Phase 1, as the plan has one Phase only.

### 2026-12-12: The plan is confirmed

- Hidehisa reviewed the plan.
- Assigned the plan ID SRV-06, and created the plan Issue (https://github.com/rcsoccersim/rcssserver/issues/187 ) in the Project. The plan has one Phase only, so the plan Issue is also the Issue of Phase 1, and there is no sub-Issue. No follow-up in another repository is needed (§1).

Next: Phase 1 (§4.1), after Hidehisa confirms its start.

### 2026-12-13: Phase 1

- Implemented §4.1 (4.1.2): `CMAKE_CXX_EXTENSIONS OFF` in `CMakeLists.txt`, the comments of `CMakeLists.txt` and `configure.ac`, and the item in `docs/dev/development.md`. NEWS is not changed (D2).
- Checked locally: the CMake builds of Release and Debug compile all the 107 sources with `-std=c++20` with no new warning, and `ctest` passes the 8 tests. `make distcheck` passes in a copy of the working tree (4.1.2).

Next: push, and watch the CI. Then Hidehisa confirms Phase 1, and the pull request into develop.
