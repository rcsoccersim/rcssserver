# To-do

The work that a plan left for later. Each item names the plan and its decision.

## Tests

- Unit tests run by CTest, and what to do with `src/playerparamtest.cpp` and `src/serverparamtest.cpp`, which are in neither build. Left by `docs/plan/2026-12-08-00_dev-environment.md` (D6, §8).
- The network regression scripts used for the migration to boost::asio (`docs/plan/2026-10_asio-migration.md` §6). They are not in the repository: Hidehisa keeps them in `test-connection/` of a local working tree. Update them for the later changes (rcssclient on boost::asio, the removal of compressed messages, the paths in their README), put them in the repository, and run in CI the ones that pass or fail by themselves (`tcp_limits.py`, `ws_limits.py`, `exec_fds.py`). The others compare two builds (`udp_scenarios.py`, `tcp_scenarios.py`, `ws_scenarios.py`, `client_check.py` with `compare.py`), need a browser (`ws_browser.py`), or measure the timing (`timing.py`). Left by `docs/plan/2026-12-08-00_dev-environment.md` (D16, §8).

## CI

- CI on Ubuntu 22.04 (CMake 3.22, Boost 1.74), the oldest supported environment. CI runs on Ubuntu 24.04 and 26.04 only. Left by `docs/plan/2026-12-08-00_dev-environment.md` (D4, §8).
- Remove the compiler warnings, and make them errors in CI (`-Werror`). GCC 13 of Ubuntu 24.04 gives one warning (`-Wshift-negative-value` in `rcss/clang/clangutil.cpp:88`). Left by `docs/plan/2026-12-08-00_dev-environment.md` (D11, §8).

## Network and protocol

- rcssclient over IPv6. It opens an IPv4 UDP socket and resolves the host for IPv4 only (`src/client.cpp`), so it cannot connect to a server that listens on an IPv6 address (`server::listen_address`). Left by `docs/plan/2026-12-09-01_reported-issues.md` (§8).
- The scanset of the team names, `%15[+-_a-zA-Z0-9]` (the init of the players and of the online coaches, `src/stadium.cpp`), has the range from `+` to `_`, so a team name can have `\` and `,./:;<=>?@[]^`. Find out whether the range is meant, or the three characters `+`, `-` and `_`. Left by `docs/plan/2026-12-09-01_reported-issues.md` (§8).

## Configuration

- A command-line argument with a space or a tab fails to parse. `Parser::parse( int argc, const char * const * argv )` (`rcss/conf/parser.cpp`) puts such an argument between single quotes, with the name of the parameter, e.g. `'server::team_l_start=a b'`, which is not read as a parameter (`cmd line args: 1: error`). Such a value can be given in a configuration file read by `include=<file>`. Found and left by `docs/plan/2026-12-09-01_reported-issues.md` (S9, §8).
