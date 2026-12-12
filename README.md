# RoboCup Soccer Simulator Server

[![CI](https://github.com/rcsoccersim/rcssserver/actions/workflows/ci.yml/badge.svg)](https://github.com/rcsoccersim/rcssserver/actions/workflows/ci.yml)
![License](https://img.shields.io/github/license/rcsoccersim/rcssserver.svg)

![image](https://user-images.githubusercontent.com/1832537/49242985-f69a3c00-f3ea-11e8-97f5-9b0bfdfc4e1c.png)

The RoboCup Soccer Simulator Server (rcssserver) is a research and educational tool for multi-agent systems and artificial intelligence. It allows 11 simulated autonomous robotic players to play soccer (football).

For further reading, please check [the user's manual](https://rcsoccersim.readthedocs.io/).

## :soccer: Quick Start

rcssserver is written in C++20. It is built with [CMake](https://cmake.org/), and needs [Boost](https://www.boost.org/) (only its headers are used), bison, flex and zlib. [docs/build.md](docs/build.md#requirements) lists their versions.

On Windows, rcssserver is built and run in Ubuntu on WSL2: [docs/windows.md](docs/windows.md) is a tutorial, step by step, for those who are new to WSL and Ubuntu.

First, install the tools and libraries. On Ubuntu:

```bash
sudo apt install build-essential cmake bison flex libfl-dev libboost-dev zlib1g-dev
```

Then, clone the repository, or download the tarball from the [releases section](https://github.com/rcsoccersim/rcssserver/releases) and extract it. From its directory, execute:

```bash
cmake -S . -B build
cmake --build build --parallel
```

`build/rcssserver` will be the binary for the simulator server, and `build/rcssclient` a sample client.

`cmake-helper.sh` in the top directory runs the frequently used CMake commands, printing each of them:

```bash
./cmake-helper.sh build      # configure (if needed) and build
./cmake-helper.sh test       # build and run the tests
./cmake-helper.sh install    # build and install (into ~/.local by default)
./cmake-helper.sh help       # show the usage
```

[docs/build.md](docs/build.md) describes the details: the requirements, the CMake options, `cmake-helper.sh`, installing and uninstalling, the tests, and building with autotools (`./configure`).

## :package: Installing

```bash
cmake --install build
```

installs the server into `~/.local` by default (`--prefix DIR` installs into another directory): `rcssserver`, `rcssclient` and `rcsoccersim` into `bin`, and the libraries of rcssserver and their headers into `lib` and `include`.
The installed `rcssserver` finds its libraries by itself, without `LD_LIBRARY_PATH`.
On Ubuntu, `~/.local/bin` is in `PATH` after you log in again, and `rcssserver` can be started by its name.
See [docs/build.md](docs/build.md#installing-and-uninstalling) for the details.

## :wastebasket: Uninstalling

```bash
cmake --build build --target uninstall
```

removes the files installed from the build directory.

## :arrow_forward: Using the Server

To start the server, type

```bash
rcssserver
```

or `build/rcssserver` without installing it (`./cmake-helper.sh run` builds and runs it).
The server manages the simulation, and communicates with the client programs that control the simulated players.

rcssserver reads its configuration files from `~/.rcssserver/`:

- `~/.rcssserver/server.conf`
- `~/.rcssserver/player.conf`
- `~/.rcssserver/CSVSaver.conf`

If these files do not exist, they are created with the default values.
The environment variable `RCSS_CONF_DIR` gives another directory for them.
A parameter can also be given on the command line, e.g. `rcssserver server::synch_mode=true`; `rcssserver --help` shows how.
The game log (`.rcg`) and the text log (`.rcl`) of each game are written in the current directory by default (`server::game_log_dir` and `server::text_log_dir` change it).

To start the sample client, type `rcssclient` (or `build/rcssclient`).
Then type `(init sample)`. This connects the client to the server on `localhost`, port 6000.
You can then type in client commands to move the client around the field.

To see what is happening on the field, you will need a monitor, which is installed separately: [rcssmonitor](https://github.com/rcsoccersim/rcssmonitor), or any other third party monitor.
rcssmonitor also plays back the game logs.
If you installed the server and rcssmonitor, the `rcsoccersim` script starts both of them:

```bash
rcsoccersim
```

### Connecting via TCP or WebSocket

By default, the clients (players, coaches and monitors) connect to the server via UDP.
The server also accepts connections via TCP and WebSocket, which are disabled by default. Enable them by giving the port numbers:

```bash
rcssserver server::tcp_port=6000 server::ws_port=6080
```

See [NEWS](NEWS) for the parameters of the ports, and for the messages over TCP and WebSocket.

## :incoming_envelope: Contributing

For bug reports, feature requests and latest updates, please go to
https://github.com/rcsoccersim/rcssserver and open an issue or a pull request.
For developers, [docs/dev/development.md](docs/dev/development.md) describes how to build and test rcssserver from the repository.

> The RoboCup Soccer Server Maintenance Group
