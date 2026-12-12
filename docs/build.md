# Building rcssserver

This document describes how to build, install and test rcssserver from the repository or from the tarball of a release.
[README.md](../README.md) has the quick start.

rcssserver is built with CMake, which is the main build system.
It can also be built with autotools (`./configure`), the build system of the past releases, which still makes the tarballs of the releases.

## Requirements

| Item | Version | Note |
|---|---|---|
| C++ compiler | C++20 | GCC 11 or later, or Clang |
| CMake | 3.22 or later | |
| Boost | 1.70 or later | Only the headers are used (Asio and Beast) |
| bison | 3 | |
| flex | | With `FlexLexer.h`, the header of the C++ lexers |
| zlib | | |
| Python 3 | | Optional: the smoke tests (`ctest`) |
| autoconf, automake, libtool | | Only to build with autotools from the repository. The tarball of a release has `configure` |

rcssserver is developed and tested on Ubuntu 22.04 or later.
On Windows, it is built and run in Ubuntu on WSL2: [docs/windows.md](windows.md) tells how, step by step.
Other systems are not tested. For macOS, [the steps below](#macos-not-supported) are for reference only: macOS is not supported.

## Installing the dependencies

### Ubuntu

```bash
sudo apt install build-essential cmake bison flex libfl-dev libboost-dev zlib1g-dev
```

`libfl-dev` has `FlexLexer.h`; the package `flex` only recommends it.
Python 3 for the tests is installed on Ubuntu by default.
To build with autotools from the repository, also install `autoconf`, `automake` and `libtool`.
On Windows, install them in Ubuntu on WSL2 ([docs/windows.md](windows.md#4-building-and-installing-rcssserver)).

### macOS (not supported)

These steps are for reference only.
They were checked in the past on the macOS runners of the CI of GitHub Actions, but not enough on a real Mac, and they are not checked any more.
macOS is not supported: a problem that occurs only on macOS may not be fixed.

Install the Command Line Tools of Xcode (the compiler, `make` and `flex`) and [Homebrew](https://brew.sh/), and then:

```bash
brew install cmake boost bison
export PATH="$(brew --prefix bison)/bin:$PATH"
export CMAKE_PREFIX_PATH="$(brew --prefix)"
```

- The bison of macOS (2.3) is too old. The bison of Homebrew is keg-only: it is not in `PATH` until you put it there, as above.
- `CMAKE_PREFIX_PATH` lets CMake find the Boost of Homebrew.
- Use the flex of macOS, not the one of Homebrew. The lexers are compiled with the `FlexLexer.h` on the include path, which is the one of macOS, so they must be made by the flex of macOS.
- The installed executables find the libraries by their RPATH, `@loader_path/../lib`.

## Building with CMake

### cmake-helper.sh

`cmake-helper.sh` in the top directory runs the frequently used CMake commands.
It prints each command before it runs it, so that you can learn the actual commands.
Its build directory is `build`.

| Command | What it does |
|---|---|
| `./cmake-helper.sh configure` | (Re)configure the build directory |
| `./cmake-helper.sh build` | Configure (if needed) and build |
| `./cmake-helper.sh test` | Build and run the tests |
| `./cmake-helper.sh run [-- ARGS...]` | Build and run `rcssserver` with `ARGS`, in the top directory |
| `./cmake-helper.sh install [--prefix DIR]` | Build and install (into `~/.local` by default) |
| `./cmake-helper.sh uninstall` | Remove the files installed from the build directory |
| `./cmake-helper.sh dist` | Create the source tarball from the committed files (see [Creating the source tarball](#creating-the-source-tarball)) |
| `./cmake-helper.sh distcheck` | Create the source tarball, and check that it can be built, tested, installed and uninstalled |
| `./cmake-helper.sh clean` | Remove the build directory |
| `./cmake-helper.sh help` | Show the usage |

Environment variables:

- `CMAKE_ARGS`: options for the configuration, e.g. `CMAKE_ARGS="-DENABLE_RCSSCLIENT=OFF" ./cmake-helper.sh build`. The configuration is run again when it is set.
- `JOBS`: the number of parallel build jobs (default: the number of CPUs).

`run` runs the server in the top directory, where the server writes its game logs and text logs by default. Git ignores them there.

### Using cmake directly

```bash
cmake -S . -B build                     # configure
cmake --build build --parallel          # build
ctest --test-dir build --output-on-failure   # run the tests
cmake --install build                   # install
cmake --build build --target uninstall  # uninstall
```

### CMake options

Give them to the configuration as `-D<option>=<value>`, e.g. `cmake -S . -B build -DENABLE_RCSSCLIENT=OFF`.

| Option | Default | Meaning |
|---|---|---|
| `CMAKE_BUILD_TYPE` | `Release` | The build type (`Release`, `Debug`, `RelWithDebInfo` or `MinSizeRel`) |
| `CMAKE_INSTALL_PREFIX` | `~/.local` | Where to install |
| `ENABLE_RCSSCLIENT` | `ON` | Build and install `rcssclient`, a sample client |
| `RCSSSERVER_DIST_DIR` | The top directory | Where the `dist` target creates the source tarball |

### Installing and uninstalling

```bash
cmake --install build                      # into ~/.local
cmake --install build --prefix /opt/rcss   # into another directory
```

installs these files:

| Directory | Files |
|---|---|
| `bin` | `rcssserver`, `rcssclient` (unless `ENABLE_RCSSCLIENT` is off), and the script `rcsoccersim` |
| `lib` | The libraries of rcssserver: `librcssclangparser`, `librcssconfparser` and `librcssgz` |
| `include/rcss` | The headers of the libraries |

- No root privilege is needed for `~/.local`. For a directory such as `/usr/local`, give it by `--prefix` (or `CMAKE_INSTALL_PREFIX`), and install with `sudo`.
- The installed executables find the libraries in `../lib` from themselves (their RPATH is `$ORIGIN/../lib`), without `LD_LIBRARY_PATH`. The installed directory can be moved as a whole.
- On Ubuntu, `~/.profile` puts `~/.local/bin` in `PATH` if the directory exists when you log in. After the first install there, log in again, and `rcssserver` can be started by its name.
- `rcsoccersim` starts `rcssserver` and a monitor found in `PATH` (rcssmonitor, installed separately).

```bash
cmake --build build --target uninstall
```

removes the files listed in `install_manifest.txt` of the build directory, that is, the files installed from it.
It also removes `include/rcss` and its directories if they become empty, and keeps `include/rcss` if another package (e.g. rcssmonitor, which installs `include/rcss/rcg`) has files there.

### Running the tests

```bash
./cmake-helper.sh test
```

or `ctest --test-dir build --output-on-failure` after building.
The tests are:

| Test | What it checks |
|---|---|
| `version` | The version of `CMakeLists.txt` is the same as the one of `configure.ac`, and the first lines of `NEWS` have it |
| `smoke_start_stop` | The server starts, replies to a player over UDP, writes the game log and the text log, and stops on SIGINT |
| `smoke_tcp` | A player connects over TCP |
| `smoke_websocket` | A player connects over WebSocket |
| `smoke_monitor_commands` | In the coach mode, a monitor with the JSON protocol: the commands with a side or a uniform number out of range get `(error illegal_command_form)` and change nothing, and `dispcard` and `change_player_type` are done |
| `smoke_json_strings` | A string server parameter with control characters, given in a configuration file, is the same in the JSON monitor protocol and in the JSON game log, and the team graphics of an online coach with a control character or a byte from 0x80 get `(error invalid_xpm_data)` |
| `smoke_home` | Without `RCSS_CONF_DIR`, and with `HOME` set to a temporary directory, the server creates its configuration files in `$HOME/.rcssserver`: `~` is expanded by `$HOME` |
| `smoke_rcssclient` | `rcssclient` connects (unless `ENABLE_RCSSCLIENT` is off) |

- The smoke tests are written in Python 3. If Python 3 is not found, CMake does not add them, and only `version` runs.
- Each smoke test runs the server with its own ports (given in `test/CMakeLists.txt`, away from the default ports 6000 to 6002), and with its configuration files in a temporary directory (`RCSS_CONF_DIR`, or `.rcssserver` in a temporary `HOME` in `smoke_home`), so that the tests do not touch `~/.rcssserver`, and they can run at the same time (`ctest -j`).
- A smoke test that fails prints the output of the server, and keeps its temporary directory.

### Creating the source tarball

```bash
./cmake-helper.sh dist
```

creates `rcssserver-VERSION.tar.gz` in the top directory from the committed files of HEAD (by `git archive`).
It needs a git working tree, and does not include uncommitted changes.

```bash
./cmake-helper.sh distcheck
```

creates the tarball, and builds, tests, installs, starts and uninstalls it in `build/distcheck`.

The tarballs of the releases are made by `make dist` of autotools, and have `configure`; the tarball of `git archive` does not.

## Building with autotools

### Building

From the directory of the tarball of a release:

```bash
./configure
make
```

From the repository, run `./bootstrap` first, which makes `configure` (it needs autoconf, automake and libtool).

`src/rcssserver` will be the server, and `src/rcssclient` the sample client.
Before they are installed, they are scripts of libtool, which find the libraries in the build tree.

### Options of configure

| Option | Meaning |
|---|---|
| `--prefix=DIR` | Where to install (default: `/usr/local`) |
| `--disable-rcssclient` | Do not build `rcssclient` (it is built by default) |

`./configure --help` shows all the options.

### Installing and uninstalling

```bash
make install
```

installs the same files as CMake does (and the `.la` files of libtool).
Use `sudo` for the default prefix, `/usr/local`.

- After installing into `/usr/local`, run `sudo ldconfig`, so that the dynamic linker finds the new libraries in `/usr/local/lib`.
- Into a directory that the dynamic linker does not search (e.g. `--prefix=$HOME/.local`), libtool embeds the path of its `lib` in `rcssserver`, and no `LD_LIBRARY_PATH` is needed. Unlike the RPATH of CMake, the path is absolute: the installed directory cannot be moved.

```bash
make uninstall
```

removes the installed files, but not the directories.

The tests run with the CMake build only.

## Notes

- The configuration files are created in `~/.rcssserver` at the first start of the server. The environment variable `RCSS_CONF_DIR` gives another directory for them.
