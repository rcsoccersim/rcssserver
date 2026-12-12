# Releasing rcssserver (for maintainers)

| Item | Content |
|---|---|
| For | Maintainers who make an official release of rcssserver |
| See also | [development.md](development.md) (the versions, the CI) |
| Distribution | This document is not in the tarballs |

Check these in this order at every official release.
`X.Y.Z` stands for the version of the release, and `<last>` for the version of the last release.

## 0. Easy to forget

- The version files and `NEWS` change together: while a version is developed, the header of the first section of `NEWS` is `[X.Y.Z] (not released yet; the changes since <last>)`, and the version files still have `<last>`. At the release, set `X.Y.Z` in the version files, and make the header `[X.Y.Z]` (§1, §2).
- `git log develop..master` shows the commits that master has and develop does not. Merge them into develop first, if any.
- The merge brings into master the files that develop added or removed, e.g. the settings of the CI. After the merge, check that the CI of master passes (the badge of README shows it).
- `docs/dev/todo.md` may have work that must be done before the release.

## 1. Deciding the version

- `CMakeLists.txt`: `project(RCSSServer VERSION X.Y.Z)`.
- `configure.ac`: the version of `AC_INIT`, the same as above. The test `version` (`ctest`) fails if they differ.
- The libraries (`rcss/clang`, `rcss/conf` and `rcss/gzip`): `git diff rcssserver-<last> -- rcss/` shows how they changed since the last release.
  - When the structs or functions of their installed headers are no longer compatible with the last release, raise the soname of the library: `VERSION` and `SOVERSION` in `rcss/*/CMakeLists.txt`, and `-version-info CURRENT:REVISION:AGE` in `rcss/*/Makefile.am` (the soname is CURRENT - AGE). Keep the soname the same in CMake and autotools.
  - A library that is added or removed is written in `NEWS`.

## 2. What is shown, and the documents

- **The copyright**: the message `Copyright` in `src/version.h`, which the server prints at its start. Check whether it should have the year of the release.
- `NEWS`: the header `[X.Y.Z]` of the first section, and whether the changes are all there. `make dist` checks that the first 15 lines of `NEWS` have the version (`check-news`).
- `ChangeLog`: an entry with the date of the release, in the same form as the entries before (the date, the name, the files, the version).
- `README.md`, `docs/build.md` and `docs/windows.md`: whether the requirements and the steps are current. The command of `apt` that installs the dependencies is the same in the three (`docs/windows.md` installs `git` by a command of its own).

## 3. Checking

- The CI of develop passes in all its jobs.
- `./cmake-helper.sh distcheck`: the tarball of `git archive` builds, passes the tests, installs, starts and uninstalls.
- In a clean copy of the repository: `./bootstrap`, `./configure` and `make distcheck`.
- With rcssmonitor and rcssclient: connecting over UDP, TCP and WebSocket, and a game in normal mode and in sync mode.

## 4. Merging and the tag

- Merge develop into master by a pull request on GitHub, with a merge commit, as the releases so far.
- The tag of master is `rcssserver-X.Y.Z`, in the form of the tags so far. It can be made with the release on GitHub (§5), as the tags so far were.

## 5. Making the release

- At the commit of the release, in a clean copy of the repository, run `./bootstrap`, `./configure` and `make distcheck`. It makes `rcssserver-X.Y.Z.tar.gz`, the tarball of `make dist`, which has `configure`.
- Do not use the tarball of `./cmake-helper.sh dist` for the release: it is made by `git archive`, and has no `configure`.
- Make the release on GitHub from the tag `rcssserver-X.Y.Z`, with the same title. Write its notes from the section of `NEWS`, as the releases so far, and attach the tarball.

## 6. After the release

- Add a section at the top of `NEWS` for the next version: `[<next version>] (not released yet; the changes since X.Y.Z)`. Its header has `X.Y.Z`, which the version files keep until the next release, so that `check-news` and the test `version` pass.
