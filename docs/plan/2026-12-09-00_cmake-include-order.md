# The include order of the CMake build: Plan

| Item | Content |
|---|---|
| Created | 2026-12-09 |
| Last updated | 2026-12-09 |
| Target | rcssserver develop (774dd1d) |
| Branch | `fix/cmake-include-order` (from develop; Hidehisa creates it on GitHub) |
| Plan ID | SRV-02 |
| Plan Issue | https://github.com/rcsoccersim/rcssserver/issues/168 (also the Issue of Phase 1, as the plan has one Phase only) |
| Related | The plan of the development environment, which found the problem: `docs/plan/2026-12-08-00_dev-environment.md` (4.4.2, D22), https://github.com/rcsoccersim/rcssserver/issues/162 . The item in `docs/dev/todo.md` |

## Phases and Issues

| Phase | Content | Implementation record | Issue |
|---|---|---|---|
| 1 | The include order, the check in CI, and the documents (§4.1; D1, D2, S1–S5) | 4.1.2 (2026-12-09) | https://github.com/rcsoccersim/rcssserver/issues/168 |

## 1. Purpose and policy

- The CMake build uses its own `config.h`, also when the same source tree has a build of autotools in it (`./configure` run in the source tree).
- Fix the cause, the order of the include directories, instead of telling the developers to avoid it. Then remove the notes about it from the documents, and the item from `docs/dev/todo.md`.
- The CI checks that the problem does not come back.
- The work is in this repository only. The installed files do not change, so rcssmonitor needs no follow-up.

## 2. Current state

On develop 774dd1d:

- `./configure` in the source tree writes `config.h` in the top source directory. The CMake build writes its own `config.h` in the top build directory (`configure_file`).
- Four targets put `${PROJECT_SOURCE_DIR}` before `${PROJECT_BINARY_DIR}` in their include directories:

  | Target | File | Kind |
  |---|---|---|
  | `RCSSBase` | `rcss/CMakeLists.txt` | `INTERFACE` |
  | `RCSSCLangParser` | `rcss/clang/CMakeLists.txt` | `PUBLIC` |
  | `RCSSConfParser` | `rcss/conf/CMakeLists.txt` | `PUBLIC` |
  | `RCSSGZ` | `rcss/gzip/CMakeLists.txt` | `PUBLIC` |

  `RCSSServer` (`src/CMakeLists.txt`) inherits them through the libraries that it links. `docs/dev/todo.md` names only `rcss/clang` and `rcss/conf`.
- The sources include `config.h` as `<config.h>` or `"config.h"`, under `HAVE_CONFIG_H`. No source directory other than the top one has a `config.h`, so the order of the include directories decides which one is found: the one of autotools, if it exists.
- Checked on 2026-12-09 in a copy of the working tree: after `./bootstrap` and `./configure` in the source tree, with an `#error` line added to the top `config.h`, the CMake build of `RCSSGZ`, `RCSSConfParser`, `RCSSCLangParser` and `RCSSServer` fails at that line. After swapping the two include directories in the four files, the whole CMake build passes with the marked `config.h` in place, and the five tests of `ctest` pass.
- The headers of the parsers that autotools makes in the source tree (`src/player_command_parser.hpp` and `rcss/clang/coach_lang_parser.hpp`; the latter is also in the tarball of `make dist`, as an installed header) do no harm. Only the lexers include them (`#include "..."`), and the CMake build makes its lexers in the build directory, next to its own headers, which the quoted include finds first.
- `RCSSClient` does not define `HAVE_CONFIG_H` in the CMake build, so it includes no `config.h`. It uses no macro of `config.h`.
- `docs/build.md` (Notes) and `docs/dev/development.md` (Building) warn about the problem, and tell to build with autotools out of the source tree.
- The autotools job of the CI runs `./bootstrap` and `./configure` in the source tree, `make -j distcheck`, and the CMake build of the tarball of `make dist` in `$RUNNER_TEMP`.

## 3. Decisions

### 3.1 Decisions of the maintainer

| # | Content | Date | When |
|---|---|---|---|
| D1 | Fix the problem by the order of the include directories: the build directory before the source directory, in the four targets. Not by stopping the configuration of CMake when the source tree has a `config.h` | 2026-12-09 | Before the plan |
| D2 | The CI checks that the CMake build does not include the `config.h` of autotools in the source tree, in the autotools job | 2026-12-09 | Before the plan |

### 3.2 Design decisions (Claude)

| # | Content | Reason |
|---|---|---|
| S1 | Swap only the two lines in each of the four targets, and keep both directories, with a comment that points to this plan | The source directory is needed for the headers of `rcss/` (e.g. `<rcss/conf/parser.hpp>`), and the build directory for `config.h` and the generated headers. It is the smallest change, and it was checked (§2) |
| S2 | The step of the CI: after the steps of autotools, add an `#error` line to the `config.h` that `./configure` left in the source tree, configure CMake in `build` of the same tree, and build all the targets | It uses the configuration in the source tree that the job already does. Building all the targets covers every source that includes `config.h`. `ctest` is not needed: the check is the compilation |
| S3 | The step is the last step of the autotools job | It changes the `config.h` of autotools, which no later step may use |
| S4 | NEWS: a line in "Changes of the CMake build" of the section of 20.0.0 | A developer who builds with both build systems in one tree sees the change |
| S5 | Remove the note from `docs/build.md` (Notes) and the advice to build out of the source tree from `docs/dev/development.md`, and remove the item from `docs/dev/todo.md` (and `docs/dev/todo_ja.md`), in the same commit as the fix | The restriction no longer exists. `make distcheck` still builds out of the source tree by itself |

## 4. Design

### 4.1 Phase 1: The include order, the check in CI, and the documents

#### 4.1.1 Design

- `rcss/CMakeLists.txt`, `rcss/clang/CMakeLists.txt`, `rcss/conf/CMakeLists.txt` and `rcss/gzip/CMakeLists.txt`: `${PROJECT_BINARY_DIR}` before `${PROJECT_SOURCE_DIR}` (D1, S1).
- `.github/workflows/ci.yml`: the last step of the autotools job builds with CMake in the source tree configured by autotools, with the `config.h` of autotools marked by `#error` (D2, S2, S3).
- `docs/build.md`, `docs/dev/development.md`, `docs/dev/todo.md`: remove the note, the advice and the item (S5).
- NEWS (S4).

#### 4.1.2 Implementation (2026-12-09)

- `rcss/CMakeLists.txt` (`RCSSBase`), `rcss/clang/CMakeLists.txt` (`RCSSCLangParser`), `rcss/conf/CMakeLists.txt` (`RCSSConfParser`) and `rcss/gzip/CMakeLists.txt` (`RCSSGZ`): `${PROJECT_BINARY_DIR}` before `${PROJECT_SOURCE_DIR}`, with a comment that points to this plan (D1, S1).
- `.github/workflows/ci.yml`: the last step of the autotools job, "CMake in the source tree configured by autotools" (D2, S2, S3). It checks that `config.h` exists in the source tree, so that the step does not pass without checking anything, adds the `#error` line to it, and configures and builds with CMake in `build`.
- `docs/build.md`: removed the note from Notes. `docs/dev/development.md`: the build with autotools from the repository is in the source tree (`./bootstrap`, `./configure`, `make`), and can share the tree with the CMake build in `build`. `docs/dev/todo.md` (and `docs/dev/todo_ja.md`): removed the item, and the section "Build", which had no other item (S5).
- NEWS: a line in "Changes of the CMake build" (S4).
- Checked before the commit (locally, Ubuntu 24.04), in copies in the scratchpad:
  - With the fix (a copy of the working tree): after `./bootstrap` and `./configure`, the commands of the new step of CI pass: the whole CMake build passes with the marked `config.h` of autotools in the source tree. `ctest` passes with the five tests.
  - Without the fix (a copy of HEAD, the commit of the plan): the same commands fail at the `#error` line of the `config.h` of autotools.
  - `./bootstrap`, `./configure` and `make -j4 distcheck` pass. The tarball builds with CMake, and `ctest` passes on it with the five tests.
  - CMake and the compiler give no new warning.
  - `.github/workflows/ci.yml` is parsed as YAML, and the new step is the last step of the autotools job.

## 5. Phases

| # | Work | Completion criteria |
|---|---|---|
| 1 | §4.1: the include order, the step of CI, the documents, NEWS | Locally, in a copy of the working tree with `./configure` run in the source tree and its `config.h` marked by `#error`, the CMake build and `ctest` pass. All the jobs of the CI pass, with the new step |

## 6. Tests

- Local, in a copy of the working tree in the scratchpad: the check of §2 with the fix (the CMake build and `ctest` with the marked `config.h` of autotools in the source tree), the usual CMake build and `ctest`, and `make distcheck`.
- That the new step fails without the fix is shown by the check of §2 (the same commands, before the swap).
- CI: all the jobs, with the new step.

## 7. Files to change (expected)

| File | Phase | Change |
|---|---|---|
| `rcss/CMakeLists.txt`, `rcss/clang/CMakeLists.txt`, `rcss/conf/CMakeLists.txt`, `rcss/gzip/CMakeLists.txt` | 1 | The order of the include directories |
| `.github/workflows/ci.yml` | 1 | The step of the check |
| `docs/build.md`, `docs/dev/development.md` | 1 | The note and the advice removed |
| `docs/dev/todo.md` | 1 | The item removed |
| `NEWS` | 1 | The change of the CMake build |

## 8. Out of scope

- `RCSSClient` without `HAVE_CONFIG_H` in the CMake build (§2). It uses no macro of `config.h`, so nothing is wrong.
- The other items of `docs/dev/todo.md`.

## 9. Record

### 2026-12-09: The plan is drafted

- The problem was found in Phase 4 of `docs/plan/2026-12-08-00_dev-environment.md`, and left for later there (D22, `docs/dev/todo.md`).
- Reproduced it in a copy of the working tree, and checked that swapping the include directories in the four targets fixes it (§2). Found that `rcss/CMakeLists.txt` and `rcss/gzip/CMakeLists.txt` have the same order, besides the two files named in `docs/dev/todo.md`.
- Decided D1 and D2 with Hidehisa.

Next: Hidehisa reviews the plan. Then the plan ID, and the plan Issue, which is also the Issue of Phase 1, as the plan has one Phase only.

### 2026-12-09: The plan is confirmed

- Hidehisa reviewed the plan.
- Assigned the plan ID SRV-02, and created the plan Issue (https://github.com/rcsoccersim/rcssserver/issues/168 ) in the Project. The plan has one Phase only, so the plan Issue is also the Issue of Phase 1, and there is no sub-Issue. No follow-up in another repository is needed (§1).

Next: Phase 1 (§4.1), after Hidehisa confirms its start.

### 2026-12-09: Phase 1

- Implemented §4.1 (4.1.2): the include order of the four targets, the step of the CI, the documents, `docs/dev/todo.md` and NEWS.
- The step of the CI first checks that `config.h` exists in the source tree (4.1.2).
- Checked locally: the commands of the new step pass with the fix and fail without it, `ctest`, `make distcheck`, and the CMake build of its tarball (4.1.2).

Next: push, and watch the CI. Then Hidehisa confirms Phase 1, and the pull request into develop.
