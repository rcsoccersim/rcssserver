# To-do

The work that a plan left for later. Each item names the plan and its decision.

## Tests

- Unit tests run by CTest, and what to do with `src/playerparamtest.cpp` and `src/serverparamtest.cpp`, which are in neither build. Left by `docs/plan/2026-12-08-00_dev-environment.md` (D6, §8).
- The network regression scripts used for the migration to boost::asio (`docs/plan/2026-10_asio-migration.md` §6). They are not in the repository: Hidehisa keeps them in `test-connection/` of a local working tree. Update them for the later changes (rcssclient on boost::asio, the removal of compressed messages, the paths in their README), put them in the repository, and run in CI the ones that pass or fail by themselves (`tcp_limits.py`, `ws_limits.py`, `exec_fds.py`). The others compare two builds (`udp_scenarios.py`, `tcp_scenarios.py`, `ws_scenarios.py`, `client_check.py` with `compare.py`), need a browser (`ws_browser.py`), or measure the timing (`timing.py`). Left by `docs/plan/2026-12-08-00_dev-environment.md` (D16, §8).

## CI

- CI on Ubuntu 22.04 (CMake 3.22, Boost 1.74), the oldest supported environment. CI runs on Ubuntu 24.04 and 26.04 only. Left by `docs/plan/2026-12-08-00_dev-environment.md` (D4, §8).
- Remove the compiler warnings, and make them errors in CI (`-Werror`). GCC 13 of Ubuntu 24.04 gives one warning (`-Wshift-negative-value` in `rcss/clang/clangutil.cpp:88`). Left by `docs/plan/2026-12-08-00_dev-environment.md` (D11, §8).
- Shorten the wait for CI. The jobs run in parallel, so the longest one, the autotools job, decides when the result is out: about 5 minutes in https://github.com/rcsoccersim/rcssserver/actions/runs/48682390869 (make distcheck 110 s, the CMake build and the tests of the tarball 81 s, and the CMake build in the source tree configured by autotools 79 s). E.g. its last step builds everything only to check that the CMake build does not include the config.h of autotools; building only a target that includes config.h may be enough (not checked). The CMake job on ubuntu-26.04 overlaps the CMake build of the tarball (the same OS, compiler and CMake), but removing it would not shorten the wait, and its distcheck is the only one with CMake 4 (`docs/plan/2026-12-08-00_dev-environment.md`, S21). Noted after the CI of https://github.com/rcsoccersim/rcssserver/pull/174 (2026-12-11).

## Code

- Replace the byte swaps of this repository with `std::byteswap` of C++23, once C++23 is required. `docs/plan/2026-12-11-00_cxx20-byte-order.md` (Phase 3) writes them, as GCC 11 of Ubuntu 22.04 does not have `std::byteswap`. Left by that plan (§8).

## Network and protocol

- rcssclient over IPv6. It opens an IPv4 UDP socket and resolves the host for IPv4 only (`src/client.cpp`). The server listens on IPv4 only over UDP, so this is needed only if the server listens on IPv6 over UDP, e.g. with the address to listen on (the next item). Left by `docs/plan/2026-12-09-01_reported-issues.md` (§8).
- The address to listen on: a parameter, e.g. `server::listen_address`, that chooses the address of the server's machine on which UDP, TCP and WebSocket listen, e.g. the loopback address only, so that the hosts on the same network cannot connect to a server used locally. Now UDP listens on `0.0.0.0`, and TCP and WebSocket on `::` with the IPv4-mapped addresses (or on `0.0.0.0`). Requested by https://github.com/rcsoccersim/rcssserver/issues/160 , and dropped by `docs/plan/2026-12-09-01_reported-issues.md` (D5), whose §4.3 has a design. An address has to be given between quotes (the unquoted values, in Configuration).
- The scanset of the team names, `%15[+-_a-zA-Z0-9]` (the init of the players and of the online coaches, `src/stadium.cpp`), has the range from `+` to `_`, so a team name can have `\` and `,./:;<=>?@[]^`. Find out whether the range is meant, or the three characters `+`, `-` and `_`. Left by `docs/plan/2026-12-09-01_reported-issues.md` (§8).

## Configuration

- A command-line argument with a space or a tab fails to parse. `Parser::parse( int argc, const char * const * argv )` (`rcss/conf/parser.cpp`) puts such an argument between single quotes, with the name of the parameter, e.g. `'server::team_l_start=a b'`, which is not read as a parameter (`cmd line args: 1: error`). Such a value can be given in a configuration file read by `include=<file>`. Found and left by `docs/plan/2026-12-09-01_reported-issues.md` (S9, §8).
- The unquoted values of the string parameters. The parser reads an unquoted value first as a number, so a value that begins like a number, e.g. `127.0.0.1`, fails (`'server' has no numeric parameter called ...`). An unquoted value cannot have `:` either, e.g. `::1` or `http://localhost:8000`. Such a value is given between quotes, e.g. `'server::ws_allowed_origins="http://localhost:8000"'` in a shell. Checked on the command line. Found by `docs/plan/2026-12-09-01_reported-issues.md` (4.3.2).
