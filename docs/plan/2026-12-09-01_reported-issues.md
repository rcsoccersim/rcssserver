# Fixes for the issues reported from the development of the monitors: Plan

| Item | Content |
|---|---|
| Created | 2026-12-09 |
| Last updated | 2026-12-11 |
| Target | rcssserver develop (f5b40da) |
| Branch | `fix/reported-issues` (from develop; Hidehisa creates it on GitHub) |
| Plan ID | SRV-03 |
| Plan Issue | https://github.com/rcsoccersim/rcssserver/issues/170 |
| Related | The four reports that this plan fixes (R1 to R4, §1): https://github.com/rcsoccersim/rcssserver/issues/157 , https://github.com/rcsoccersim/rcssserver/issues/158 , https://github.com/rcsoccersim/rcssserver/issues/159 , https://github.com/rcsoccersim/rcssserver/issues/160 . The web version of the monitor, in whose development they were found: https://github.com/hidehisaakiyama/rcssmonitor-web . Its follow-up Issue (§4.4): https://github.com/hidehisaakiyama/rcssmonitor-web/issues/72 |

## Phases and Issues

| Phase | Content | Implementation record | Issue |
|---|---|---|---|
| 1 | The monitor commands: the side and the uniform number, and `change_player_type` (§4.1; D1, D2, S1–S4, S16, S17) | 4.1.2 (2026-12-09) | https://github.com/rcsoccersim/rcssserver/issues/171 |
| 2 | The strings of JSON, and the characters of a team graphic (§4.2; D1, D3, S5–S9, S16, S17) | 4.2.2 (2026-12-10) | https://github.com/rcsoccersim/rcssserver/issues/172 |
| 3 | The address to listen on (§4.3; D1, D4, S10–S16). Dropped (D5) | — | https://github.com/rcsoccersim/rcssserver/issues/173 |

## 1. Purpose and policy

- Fix the four problems that Hidehisa reported from the development of rcssmonitor-web and rcssmonitor:

  | # | Report | Problem |
  |---|---|---|
  | R1 | https://github.com/rcsoccersim/rcssserver/issues/157 | The monitor commands `dispcard` and `dispdiscard` use the uniform number without checking its range, and read outside the players of the stadium |
  | R2 | https://github.com/rcsoccersim/rcssserver/issues/158 | The monitor command `change_player_type` of the coach mode is never accepted |
  | R3 | https://github.com/rcsoccersim/rcssserver/issues/159 | The strings of the JSON monitor protocol and of the JSON game log can have control characters, which makes them invalid JSON |
  | R4 | https://github.com/rcsoccersim/rcssserver/issues/160 | The address that the server listens on cannot be chosen (a request) |

- Phase 3, for R4, was dropped at its start (D5). The plan fixes R1 to R3.
- Fix the causes in the server, so that the server is safe whatever a client sends: check the values that a client sends, and write valid JSON whatever the strings have.
- Each fix has a test that `ctest` runs, so that CI checks it.
- The fixes go into 20.0.0, which is not released yet, and NEWS has them.
- The work is in this repository only. rcssmonitor needs no follow-up (§4.4).

## 2. Current state

On develop f5b40da. The reports name 8f1097c; the code that they name is the same on f5b40da.

### 2.1 The monitor commands (R1, R2)

- `Monitor::parseCommand()` (`src/monitor.cpp:339`) passes `(dispplayer`, `(dispdiscard`, `(dispcard` and `(dispfoul` to their functions in all the modes, and the commands of the coach mode in the coach mode (`server::coach`) and the coach mode with the referee (`server::coach_w_referee`).
- `Stadium::getPlayer()` (`src/stadium.cpp:1131`) indexes `M_players` (22 players, the left team first) by `unum - 1` or `MAX_PLAYER + unum - 1` without a check. It returns `nullptr` for a side other than `LEFT` (1) and `RIGHT` (-1).
- The callers of `getPlayer()` all check for `nullptr`. `discardPlayer()`, `punishFoulPlay()`, `yellowCard()` and `redCard()` call it as it is. `movePlayer()` (`src/stadium.cpp:1493`) and `setPlayerState()` (`src/stadium.cpp:1937`) check `unum < 1 || MAX_PLAYER < unum` first, and print a message in the verbose mode. The referee calls `punishFoulPlay()`, `yellowCard()`, `redCard()` and `setPlayerState()` with players that exist.
- `Monitor::dispdiscard()` (`src/monitor.cpp:471`) and `Monitor::dispcard()` (`src/monitor.cpp:489`) pass the side and the number on as they are. `(dispcard 1 12 red)` gives the red card to the right team's player 1, and `(dispcard 1 0 red)` reads before the vector.
- `Monitor::dispplayer()` (`src/monitor.cpp:445`) is safe by the check of `movePlayer()`, but replies nothing to a number out of range.
- `Monitor::dispfoul()` (`src/monitor.cpp:416`) takes any side. `Stadium::callFoul()` (`src/stadium.cpp:1259`) takes a side other than `LEFT` as `RIGHT` for the free kick, but the referee's message is `foul_r` (a foul by the right team) for it, so the two disagree for a side other than 1, 0 and -1.
- The replies to a monitor command go only to the monitor that sent it (`Monitor::sendMsg()`, `src/monitor.cpp:304`). A malformed command gets `(error illegal_command_form)`. A command that is done gets no reply, except the commands of the coach mode (`(ok ...)`).
- In the coach mode, `parseCommand()` compares the command by `std::strcmp( message, "change_player_type" )` (`src/monitor.cpp:392`), which `(change_player_type TEAM UNUM TYPE)` never equals. The server replies `(error illegal_command_form)`, and `Monitor::coach_change_player_type()` (`src/monitor.cpp:682`) is never called. The line is as it is since 2007. The other commands of the coach mode are compared by `std::strncmp` with the opening parenthesis.
- rcssmonitor (develop) checks the side and the number before it sends `dispplayer`, `dispdiscard` and `dispcard` (its `src/monitor_client.cpp`), and does not send `change_player_type`. rcssmonitor-web checks them too (R1).

### 2.2 The strings of JSON (R3)

- The JSON writers write their strings by `std::quoted`, which escapes `"` and `\` only:
  - `src/serializermonitor.cpp` (`SerializerMonitorJSON`, from line 424): the show, the teams, the play mode, the team graphics and the messages of the board, for the JSON monitor protocol and the JSON game log.
  - `src/serializercommonjson.cpp`: the server parameters, the player parameters and the player types. A string server parameter is written as it was given on the command line or in a configuration file. The JSON monitors and the JSON game log get all the server parameters, also the ones of the version 999 (`InitSenderMonitorJSON` and `InitSenderLoggerJSON` use the version 999), e.g. `server::ws_allowed_origins`.
  - `src/heteroplayer.cpp` (the names of the parameters of the player types) and `src/initsenderlogger.cpp` (the header of the JSON game log): literal strings only. The time stamp of the header is written between two `"` by `std::put_time`, and has no character to escape.
- The strings that a client can choose:
  - A team graphic of an online coach (`OnlineCoach::team_graphic()`, `src/coach.cpp`, before the kick off only). `XPMHolder` (`src/xpmholder.cpp:35`) reads its color lines and pixel lines as any characters but `"` (`%8191[^\"]`). It checks the header, the number of the lines and the width of the pixel lines, and the coach gets `(error invalid_xpm_data)` for a wrong one. The tabs are replaced with spaces when the lines are written (`src/serializermonitor.cpp:807`, and `XPMHolder::print()`, `src/xpmholder.cpp:132`, for the S-expression protocols), but the other control characters and the bytes that are not UTF-8 are written as they are, to the monitors and the game logs of both JSON and S-expressions. A line feed also breaks the line of the S-expression game log, which has a message in a line.
  - The messages of the board (`say` of the players, the coaches and the trainers, and the messages of the coach language): the parsers limit their characters, e.g. `[-0-9a-zA-Z ().+*/?<>_]` (`src/param.h:227`, `src/player_command_tok.lpp:125`, `rcss/clang/coach_lang_tok.lpp:207`).
  - The team names: read by `%15[+-_a-zA-Z0-9]` (`src/stadium.cpp:2831` and `3135`). The scanset has the range from `+` to `_` (glibc), so a team name can have `\` and `,./:;<=>?@[]^`, but no control characters, `"`, spaces or parentheses.
- So a control character comes from a coach (a team graphic) or from the operator (a string server parameter).
- The parser of the configuration (`rcss/conf/parser.cpp`, from line 549) takes the value of a string parameter as a simple string (any characters but `:"'=`, space, tab and line feed) or a quoted string (any characters but `"`). A value given on the command line can have control characters.
- `XPMHolder::printEscaped()` (`src/xpmholder.cpp:160`) is not used.

### 2.3 The address to listen on (R4)

- `Stadium::openAcceptors()` (`src/stadium.cpp:343`) and `Stadium::openWSServer()` (`src/stadium.cpp:389`) open:
  - The UDP ports of the players and the monitors (`server::port`), the offline coaches (`server::coach_port`) and the online coaches (`server::olcoach_port`): `UDPAcceptor::open()` binds `0.0.0.0` (IPv4 only, `src/transport/udpacceptor.cpp:153`).
  - The TCP ports (`server::tcp_port`, `server::tcp_coach_port` and `server::tcp_olcoach_port`, 0 by default) and the WebSocket port (`server::ws_port`, 0 by default): `listen_tcp()` (`src/transport/tcplisten.cpp:93`) listens on `::` with the IPv4-mapped addresses (dual stack), or on `0.0.0.0` if IPv6 is not available. R4 names the WebSocket port only; the TCP ports are the same.
- A UDP client gets its own socket on the server (`UDPConnection::open()`, `src/transport/udpconnection.cpp:65`): an IPv4 socket, not bound, connected to the client.
- If a port cannot be opened, the server prints the error (`open_acceptor()`, `src/stadium.cpp`), and `main()` returns 1.
- `server::ws_allowed_origins` limits the web pages by the Origin header, not the hosts.
- rcssclient opens an IPv4 UDP socket, and resolves the host for IPv4 only (`src/client.cpp:140` and `375`).
- The parameters of the network (`server::tcp_port` and the others) have the version 999. They are not in the `server_param` message to the players and the coaches, but they are in the one to the JSON monitors and in the JSON game log (§2.2).

### 2.4 The tests

- `test/smoke_test.py` (Python 3, with its standard library only) has the smoke tests that `ctest` runs. Each test starts a server in a temporary directory with its own ports (from its base port to the base port + 3). The script has helpers: the server, the init of a player over UDP, reading with a timeout, and the frames of WebSocket. `test/CMakeLists.txt` registers a test by `add_smoke_test(<name> <base port>)`; the base ports from 16000 to 16030 are used. `docs/build.md` lists the tests.
- No test sends monitor commands or reads the JSON protocol.

## 3. Decisions

### 3.1 Decisions of the maintainer

| # | Content | Date | When |
|---|---|---|---|
| D1 | One plan for R1 to R4, in three Phases: Phase 1, the monitor commands (R1, R2); Phase 2, the strings of JSON (R3); Phase 3, the address to listen on (R4). Phase 3 is dropped by D5 (2026-12-10) | 2026-12-09 | Before the plan |
| D2 | R1: `Stadium::getPlayer()` returns `nullptr` for a uniform number out of range, so that all its callers are safe. Besides, the monitor commands check their side and uniform number, and reply `(error illegal_command_form)` to a value out of range: `dispplayer`, `dispdiscard` and `dispcard` (the side 1 or -1, the number from 1 to 11), and `dispfoul` (the side 1, 0 or -1) | 2026-12-09 | Before the plan |
| D3 | R3: a function that writes a JSON string, escaping `"`, `\` and the control characters, for all the strings of the JSON writers instead of `std::quoted`. Besides, `XPMHolder` rejects a team graphic with a character other than the printable ASCII characters and tab (the coach gets `(error invalid_xpm_data)`). This also keeps the line feeds out of the S-expression game log, and the bytes that are not UTF-8 out of JSON | 2026-12-09 | Before the plan |
| D4 | R4: a parameter `server::listen_address`: one IPv4 or IPv6 address (not a host name), on which UDP, TCP and WebSocket all listen. With an IPv6 address, UDP is IPv6 too. Empty by default, which keeps the current behavior. Withdrawn by D5 (2026-12-10) | 2026-12-09 | Before the plan |
| D5 | Phase 3 (R4) is dropped. `server::listen_address` would keep the hosts on the same network (e.g. a shared Wi-Fi, or the other teams at a competition) away from a server used locally, which is a small benefit against the changes to all the transports, and the parser of the configuration takes an address only between quotes (4.3.2). The request is recorded in `docs/dev/todo.md`, and R4 is closed as not planned | 2026-12-10 | At the start of Phase 3 |

### 3.2 Design decisions (Claude)

| # | Content | Reason |
|---|---|---|
| S1 | `getPlayer()` checks `unum < 1 \|\| MAX_PLAYER < unum` before it indexes `M_players`. The checks of `movePlayer()` and `setPlayerState()` stay | They print the messages of the verbose mode. The smallest change |
| S2 | The monitor commands check the values in `Monitor`, after `std::sscanf`, and reply as to a malformed command. One helper in the unnamed namespace of `src/monitor.cpp` checks a side and a number for `dispplayer`, `dispdiscard` and `dispcard` | The reply needs the monitor, which `Stadium` does not have. One check for the three commands |
| S3 | `change_player_type`: `std::strncmp( message, "(change_player_type", 19 )`, as R2 suggests | The same as the other commands of the coach mode. `coach_change_player_type()` parses the rest, and replies an error to a malformed command |
| S4 | NEWS: in the section of 20.0.0, the two fixes, and the new replies to the values out of range, also of `dispplayer` and `dispfoul` | A monitor that sends such values gets a new reply |
| S5 | The function is `json_quoted( std::string_view )` in `src/utility.h` and `src/utility.cpp`. Its result is written to a stream by `<<`, as `os << json_quoted( str )`, like `std::quoted`. Like `std::quoted`, it is used only in the expression that writes it | The replacement of `std::quoted` is mechanical, and the code reads the same. No new file, so the build files do not change |
| S6 | The escapes: `"` and `\` by `\"` and `\\`; U+0008, U+000C, U+000A, U+000D and U+0009 by `\b`, `\f`, `\n`, `\r` and `\t`; the other characters from U+0000 to U+001F by `\u00XX` (lower-case hexadecimal digits). The other bytes, also DEL (0x7F) and the bytes from 0x80, are written as they are | RFC 8259 §7 requires these escapes only. The strings from the clients are ASCII (§2.2, D3). Only a string server parameter, given by the operator, can have other bytes, which are taken as UTF-8 |
| S7 | `json_quoted()` replaces `std::quoted` in all the JSON writers (`SerializerMonitorJSON` in `src/serializermonitor.cpp`, `src/serializercommonjson.cpp`, `src/heteroplayer.cpp` and `src/initsenderlogger.cpp`), also for the literal keys. The writers of S-expressions keep `std::quoted` | One way to write a JSON string, so that a new string is not written by `std::quoted` by mistake. In S-expressions, `std::quoted` is the right escape |
| S8 | `XPMHolder` checks each color line and pixel line after reading it: a character other than 0x20 to 0x7E and tab (0x09) makes the team graphic invalid (`clear()`). The tabs are still replaced with spaces when the lines are written. The unused `printEscaped()` stays | XPM uses ASCII characters. A tab is common between the character and the color in a color line. The smallest change |
| S9 | The test of Phase 2 uses a JSON game log (`server::game_log_version=-1`) and a JSON monitor. `server::ws_allowed_origins` is given with control characters on the command line (it has no effect while `server::ws_port` is 0). Its value in the `server_param` of the monitor and of the game log is parsed by the json module of Python, and is the same as given. An online coach sends a team graphic with a tab (accepted), one with a control character and one with a byte from 0x80 (both rejected). Changed in Phase 2 (2026-12-10): the value is given in a configuration file read by `include=`, not on the command line, as a command-line argument with a tab or a space fails to parse (§8, 4.2.2) | The json module of Python rejects a control character in a string, so it checks the escapes. The parameter puts control characters into the JSON without a client, after the check of `XPMHolder` keeps them out of the team graphics |
| S10 | `Stadium::openAcceptors()` parses `server::listen_address` by `boost::asio::ip::make_address()`. For a value that is not an address, the server prints an error and `main()` returns 1, as for a port that cannot be opened | No host name (D4): a host name can have several addresses. The same end as for the other errors of the network |
| S11 | Empty: as now. An address: UDP, TCP and WebSocket bind it. An IPv6 address makes the sockets IPv6 only (`v6_only`), so `::` is all the IPv6 interfaces, without IPv4; `0.0.0.0` is all the IPv4 interfaces | The behavior of a given address does not depend on the default of `IPV6_V6ONLY` of the OS. The dual stack of TCP and WebSocket stays with the empty value |
| S12 | The socket of a UDP client (`UDPConnection`) is opened with the protocol of the address. With an address given, it is bound to the address (port 0) before it is connected | The replies to the client come from that address, and the sockets of the clients are on that address too |
| S13 | `server::listen_address` has the version 999, like the other parameters of the network | The players and the coaches do not need it. The JSON monitors and the JSON game log get it, as they get `server::ws_port` |
| S14 | The test of Phase 3, on Linux only (skipped on the other systems): with `server::listen_address=127.0.0.2`, the init of a player over UDP, TCP and WebSocket to 127.0.0.2 is accepted, and to 127.0.0.1 it is not (UDP: no reply; TCP and WebSocket: the connection is refused). If the system has the IPv6 loopback address, the same with `::1` (accepted over UDP, TCP and WebSocket). A value that is not an address makes the server exit with the status 1 | On Linux, all of 127.0.0.0/8 is the loopback, so one machine shows that the server listens on the given address only. macOS has 127.0.0.1 only. The runners of CI may not have IPv6 |
| S15 | Documents of Phase 3: NEWS ("New parameters" of 20.0.0, and UDP over IPv6 with an IPv6 address), README.md (a short section after "Connecting via TCP or WebSocket", with `server::listen_address=127.0.0.1`), and the help of the parameter | The users who start a local server find it in README.md |
| S16 | The tests of this plan are new tests in `test/smoke_test.py`, registered in `test/CMakeLists.txt` with their own base ports: `monitor_commands` (16040, Phase 1), `json_strings` (16050, Phase 2) and `listen_address` (16060, Phase 3). `docs/build.md` lists them | They use the helpers of the script. The script is already in the tarball (`Makefile.am`) |
| S17 | The tests connect a monitor over UDP with the JSON protocol (`(dispinit version -1)`), and read its messages (`msg` and `show`) by the json module of Python | The JSON protocol is easy to read in Python, and every message read is also a check of R3 |

## 4. Design

### 4.1 Phase 1: The monitor commands

#### 4.1.1 Design

- `src/stadium.cpp`: `Stadium::getPlayer()` returns `nullptr` for `unum < 1 || MAX_PLAYER < unum` (D2, S1).
- `src/monitor.cpp` (D2, S2, S3):
  - A helper in the unnamed namespace: whether the side is `LEFT` or `RIGHT`, and the number is from 1 to `MAX_PLAYER`.
  - `dispplayer()`, `dispdiscard()` and `dispcard()`: after `std::sscanf`, reply `(error illegal_command_form)` and return `false` for a value out of range. `dispcard()` checks the card (`yellow` or `red`) as now.
  - `dispfoul()`: the same for a side other than `LEFT`, `NEUTRAL` and `RIGHT`.
  - `parseCommand()`: `std::strncmp( message, "(change_player_type", 19 )`.
- `test/smoke_test.py` and `test/CMakeLists.txt`: the test `monitor_commands` (base port 16040; S16, S17). A server in the coach mode (`server::coach=true`), the players 1 of two teams over UDP, and a JSON monitor:
  - The commands out of range are each replied `(error illegal_command_form)`: `(dispcard 1 0 red)`, `(dispcard 1 12 red)`, `(dispcard -1 12 yellow)`, `(dispcard 0 1 red)`, `(dispdiscard 1 12)`, `(dispdiscard 2 1)`, `(dispplayer 1 12 0 0 0)` and `(dispfoul 0 0 2)`. Then in the show, the players have no card and are not discarded.
  - `(dispcard 1 1 yellow)` gets no error, and the left player 1 has the yellow card in the show.
  - `(change_player_type <the left team> 1 1)` is replied `(ok change_player_type <the left team> 1 1)`, and the left player 1 has the player type 1 in the show.
  - The server stops on SIGINT with the status 0.
- `docs/build.md`: the test in the list of the tests.
- NEWS (S4).

#### 4.1.2 Implementation (2026-12-09)

- `src/stadium.cpp`: `Stadium::getPlayer()` returns `nullptr` for a uniform number out of range (S1). Its last `return` is also `nullptr` instead of `static_cast< Player * >( 0 )`, as Hidehisa chose.
- `src/monitor.cpp`: `is_player_id()` in the unnamed namespace checks a side and a number. `dispplayer()`, `dispdiscard()` and `dispcard()` check it, and `dispfoul()` checks the side, in the condition of `std::sscanf`, so that a value out of range gets the same reply as a malformed command (S2). `parseCommand()` compares `(change_player_type` by `std::strncmp` (S3).
- `test/smoke_test.py`:
  - `udp_player()`: the init of a player over UDP, which returns the socket open. `udp_init()` uses it, and closes the socket. The server disconnects a player soon after its socket is closed (a message to it is refused), and `Stadium::yellowCard()` gives a card to a connected player only, so the players of the new test keep their sockets open.
  - `JSONMonitor`: a monitor over UDP with the JSON protocol (S17). It sends `(dispinit version -1)` once, sends the commands to the address that the server replies from, and parses the messages by the json module of Python. A reply of an error or a warning that the test does not wait for fails the test.
  - `test_monitor_commands`: as in 4.1.1.
- `test/CMakeLists.txt`: `add_smoke_test(monitor_commands 16040)`. `docs/build.md`: the test in the list of the tests (S16).
- NEWS: the two fixes and the new replies (S4), and the smoke tests in the changes of the CMake build.
- Checked before the commit, on Ubuntu 24.04 (GCC 13.3, CMake 3.28), with a CMake build (Debug) out of the source tree:
  - The build gives no new warning.
  - `ctest` passes the 6 tests (`version` and the 5 smoke tests).
  - The server built from HEAD without the changes (the code of f5b40da) crashes at `(dispcard 1 0 red)` (SIGSEGV), and the new test fails.

### 4.2 Phase 2: The strings of JSON

#### 4.2.1 Design

- `src/utility.h` and `src/utility.cpp`: `json_quoted()` (D3, S5, S6).
- `src/serializermonitor.cpp` (`SerializerMonitorJSON`), `src/serializercommonjson.cpp`, `src/heteroplayer.cpp` and `src/initsenderlogger.cpp`: `json_quoted()` for `std::quoted` (D3, S7).
- `src/xpmholder.cpp`: the check of the characters of the color lines and the pixel lines (D3, S8).
- `test/smoke_test.py` and `test/CMakeLists.txt`: the test `json_strings` (base port 16050; S9, S16, S17). A server with a JSON game log, `server::ws_allowed_origins` with control characters (e.g. a tab, a line feed and U+0001), a player and its online coach over UDP, and a JSON monitor:
  - The value of `server::ws_allowed_origins` in the `server_param` of the monitor is the same as given.
  - The team graphic with a tab in a color line is replied `(ok team_graphic X Y)`, and the monitor gets it. The ones with U+0001 and with a byte from 0x80 in a pixel line are replied `(error invalid_xpm_data)`.
  - All the messages that the monitor gets are parsed by the json module.
  - After the server stops, the JSON game log is parsed by the json module, the value of `server::ws_allowed_origins` in its `server_param` is the same as given, and it has the accepted team graphic only.
- `docs/build.md`: the test in the list of the tests.
- NEWS: the fix of the strings of JSON, and the team graphics that are rejected now.

#### 4.2.2 Implementation (2026-12-10)

- `src/utility.h` and `src/utility.cpp`: `json_quoted( std::string_view )` returns a `JSONQuoted`, which holds the view, and its `operator<<` writes the JSON string (S5, S6). Hidehisa asked about its cost against `std::quoted`, which in libstdc++ builds a temporary `std::ostringstream` on each call. `json_quoted()` builds none, and writes the runs of the characters that need no escape at once by `std::ostream::write()`, as Hidehisa chose.
- `src/serializermonitor.cpp` (`SerializerMonitorJSON`, 64 places), `src/serializercommonjson.cpp` (8), `src/heteroplayer.cpp` (1) and `src/initsenderlogger.cpp` (3, one of them in a comment): `json_quoted()` for `std::quoted`, also for the literal keys (S7). The files include `utility.h` instead of `<iomanip>`, which `src/initsenderlogger.cpp` keeps for `std::put_time`. `std::quoted` is left in the S-expression writer of `src/xpmholder.cpp` only.
- `src/xpmholder.cpp`: `is_xpm_text()` in the unnamed namespace checks a color line or a pixel line in the condition of `std::sscanf` that reads it, so that a character other than 0x20 to 0x7E and tab makes the team graphic invalid (S8).
- `test/smoke_test.py`:
  - `udp_wait_for()` reads the datagrams of a socket until an expected one comes. `udp_olcoach()` sends the init of an online coach over UDP. `team_graphic()` makes the command of a tile of 8 x 8 pixels in one color.
  - `test_json_strings`: as in 4.2.1, except that `server::ws_allowed_origins` is given in a configuration file, which the test writes in its temporary directory and gives by `include=`, as a command-line argument with a tab or a space fails to parse (S9, §8). Its value `a\tb\nc\rd\be\ff\x01g\x1fh` has the five control characters that JSON escapes in short forms, and two that it escapes by `\u00XX`. The monitor gets the accepted team graphic with its tab replaced with a space.
- `test/CMakeLists.txt`: `add_smoke_test(json_strings 16050)`. `docs/build.md`: the test in the list of the tests (S16).
- NEWS: the fix of the strings of JSON, the team graphics that are rejected now, and the new smoke test in the changes of the CMake build.
- `docs/dev/todo.md`: the command-line argument with a space or a tab (§8).
- Checked before the commit, on Ubuntu 24.04 (GCC 13.3, CMake 3.28), with a CMake build (Debug) out of the source tree:
  - By a small program: `json_quoted()` writes each byte from 0x00 to 0x7F so that the json module of Python reads it back the same, and writes the bytes from 0x80 to 0xFF as they are.
  - A full rebuild gives no new warning.
  - `ctest` passes the 7 tests (`version` and the 6 smoke tests).
  - The new test fails with the server built from the commit of Phase 1, without the changes: the first `server_param` of the monitor is not JSON. With the changes but without the check of `src/xpmholder.cpp`, it fails at the team graphic (1 0), which is replied `(ok team_graphic 1 0)`.

### 4.3 Phase 3: The address to listen on

#### 4.3.1 Design

- `src/serverparam.h` and `src/serverparam.cpp`: `server::listen_address` (a string, empty by default, the version 999; S13), and its getter. Its help: the IPv4 or IPv6 address that UDP, TCP and WebSocket listen on, e.g. 127.0.0.1 or ::1; empty listens on all the interfaces.
- `src/stadium.cpp`: `openAcceptors()` parses the value (S10), and gives the address, or none for the empty value, to the acceptors and to the WebSocket server.
- `src/transport/udpacceptor.h` and `.cpp`: `open()` takes the address. None: as now. An address: bind it with its protocol, IPv6 only for an IPv6 address (S11). The sockets of the clients get the protocol and the address (S12).
- `src/transport/udpconnection.h` and `.cpp`: `open()` takes the protocol and the address, and binds the address (port 0) if it is given (S12).
- `src/transport/tcplisten.h` and `.cpp`: `listen_tcp()` takes the address. None: as now (dual stack, or IPv4). An address: listen on it, IPv6 only for an IPv6 address (S11).
- `src/transport/tcpacceptor.h` and `.cpp`, `src/transport/wsserver.h` and `.cpp`: `open()` takes the address and gives it to `listen_tcp()`.
- `test/smoke_test.py` and `test/CMakeLists.txt`: the test `listen_address` (base port 16060; S14, S16).
- `docs/build.md`: the test in the list of the tests.
- NEWS and README.md (S15).

#### 4.3.2 Dropped (2026-12-10)

- Dropped at the start of Phase 3 by D5. Nothing of 4.3.1 is implemented: S10 to S15, and the test `listen_address` of S16.
- Found before the decision: the parser of the configuration reads an unquoted value first as a number, and takes no `:` in it. On the command line, `server::ws_allowed_origins=127.0.0.1` fails (`'server' has no numeric parameter called 'ws_allowed_origins'`), and so do `=0.0.0.0` and `=::1`, while `="127.0.0.1"` and `="::1"`, with the quotes in the argument, are read. So the example of S15, `server::listen_address=127.0.0.1`, would not work. Recorded in `docs/dev/todo.md`.

### 4.4 The other repositories

- rcssmonitor: needs no follow-up. It checks the side and the number before it sends the monitor commands, and does not send `change_player_type` (§2.1). The escaped strings are read by any parser of JSON.
- rcssmonitor-web (not one of the related repositories that the CLAUDE.md of this repository names): it parses again a JSON message with its control characters escaped, as a workaround for R3, and its documents describe the protocol. They follow the fixes in the Issue https://github.com/hidehisaakiyama/rcssmonitor-web/issues/72 , made when the plan was confirmed: update the notes of `docs/protocol.md` on the four problems, and decide whether to keep the retry of `parseJson()` for the servers before the fix. The follow-up does not need to be done with this plan, so it is blocked by the Issues of the three Phases and is not a sub-Issue of the plan Issue. As R4 is dropped (D5), its note on the address to listen on stays.

## 5. Phases

| # | Work | Completion criteria |
|---|---|---|
| 1 | §4.1: `getPlayer()`, the checks and the replies of the monitor commands, `change_player_type`, the test `monitor_commands`, `docs/build.md`, NEWS | Locally, `ctest` passes with the new test, and the new test fails without the fix. All the jobs of the CI pass |
| 2 | §4.2: `json_quoted()` and its use in the JSON writers, the check of `XPMHolder`, the test `json_strings`, `docs/build.md`, NEWS | Locally, `ctest` passes with the new test, and the new test fails without the fix. All the jobs of the CI pass |
| 3 | Dropped (D5). §4.3: `server::listen_address`, the acceptors and the sockets of the UDP clients, the test `listen_address`, `docs/build.md`, NEWS, README.md | Locally, `ctest` passes with the new test. All the jobs of the CI pass |

## 6. Tests

- Local, in each Phase: the CMake build in `build` and `ctest`, with all the tests. The new test fails without the fix (Phase 1 and 2), on a build of the commit before the Phase in a copy in the scratchpad. CMake and the compiler give no new warning.
- The tests run the server and the clients on the loopback address in one process of `ctest`, so they run in the sandbox too.
- CI: all the jobs. The autotools job builds the same sources, as no file is added or removed.

## 7. Files to change (expected)

| File | Phase | Change |
|---|---|---|
| `src/stadium.cpp` | 1, 3 | `getPlayer()` (1). `openAcceptors()` and `openWSServer()` (3) |
| `src/monitor.cpp` | 1 | The checks of the monitor commands, `change_player_type` |
| `src/utility.h`, `src/utility.cpp` | 2 | `json_quoted()` |
| `src/serializermonitor.cpp`, `src/serializercommonjson.cpp`, `src/heteroplayer.cpp`, `src/initsenderlogger.cpp` | 2 | `json_quoted()` for `std::quoted` |
| `src/xpmholder.cpp` | 2 | The check of the characters |
| `src/serverparam.h`, `src/serverparam.cpp` | 3 | `server::listen_address` |
| `src/transport/udpacceptor.*`, `src/transport/udpconnection.*`, `src/transport/tcplisten.*`, `src/transport/tcpacceptor.*`, `src/transport/wsserver.*` | 3 | The address |
| `test/smoke_test.py`, `test/CMakeLists.txt` | 1, 2, 3 | The tests |
| `docs/build.md` | 1, 2, 3 | The list of the tests |
| `NEWS` | 1, 2, 3 | The changes |
| `README.md` | 3 | `server::listen_address` |

Phase 3 is dropped (D5), so the files of Phase 3 do not change in it.

## 8. Out of scope

- rcssclient over IPv6: it opens an IPv4 UDP socket only (§2.3), so it cannot connect to a server that listens on an IPv6 address. Recorded in `docs/dev/todo.md`.
- The scanset of the team names (`%15[+-_a-zA-Z0-9]`, §2.2), which has the range from `+` to `_`. It is not known whether the range is meant. It does no harm to JSON, as `json_quoted()` escapes `\`. Recorded in `docs/dev/todo.md`.
- More than one address, and host names, for `server::listen_address` (D4).
- A check that the string server parameters are UTF-8 (S6).
- Unit tests of `json_quoted()` in C++: the unit tests by CTest are left by `docs/plan/2026-12-08-00_dev-environment.md` (D6), already in `docs/dev/todo.md`. The test `json_strings` checks the function through the server (S9).
- A command-line argument with a space or a tab fails to parse (`rcss/conf/parser.cpp`). Found in Phase 2. The test `json_strings` gives its value in a configuration file (S9). Recorded in `docs/dev/todo.md`.
- R4, the address to listen on (`server::listen_address`): dropped by D5. Recorded in `docs/dev/todo.md`, with the quotes that the parser needs for an address (4.3.2).

## 9. Record

### 2026-12-09: The plan is drafted

- Hidehisa wrote the four reports (R1 to R4) from the development of rcssmonitor-web and rcssmonitor, as https://github.com/rcsoccersim/rcssserver/issues/157 to https://github.com/rcsoccersim/rcssserver/issues/160 .
- Read the code of develop f5b40da (§2). Besides what the reports say, found that the TCP ports also listen on all the interfaces (R4 names the WebSocket port only), that `dispfoul` takes any side, that a line feed in a team graphic also breaks the S-expression game log, and that the JSON monitors and the JSON game log get the string server parameters, which the operator can give with control characters.
- Decided D1 to D4 with Hidehisa.
- Recorded two items of §8 in `docs/dev/todo.md`: rcssclient over IPv6, and the scanset of the team names.

Next: Hidehisa reviews the plan. Then the plan ID, the plan Issue, the sub-Issues of the three Phases, and how the reports R1 to R4 are tied to them.

### 2026-12-09: The plan is confirmed

- Hidehisa confirmed the plan. Assigned the plan ID SRV-03, and made the plan Issue https://github.com/rcsoccersim/rcssserver/issues/170 and the Issues of the Phases https://github.com/rcsoccersim/rcssserver/issues/171 , https://github.com/rcsoccersim/rcssserver/issues/172 and https://github.com/rcsoccersim/rcssserver/issues/173 .
- The reports are sub-Issues of the Phases that fix them: R1 and R2 of Phase 1, R3 of Phase 2, and R4 of Phase 3. Their titles stay as they are. The PR goes into develop, not the default branch, so the reports do not close by themselves; they are closed by hand after the merge into develop.
- Made the follow-up Issue in rcssmonitor-web, https://github.com/hidehisaakiyama/rcssmonitor-web/issues/72 (§4.4).

Next: Phase 1 (§4.1), after Hidehisa confirms its start.

### 2026-12-09: Phase 1 is implemented

- Implemented Phase 1 (4.1.2).
- Decided: `nullptr` in `Stadium::getPlayer()` (Hidehisa); `udp_player()`, because a player whose socket is closed is disconnected.
- Checked: the build, `ctest` with the 6 tests, and the failure of the new test without the changes (4.1.2).

Next: Phase 2 (§4.2), after Hidehisa confirms Phase 1 and the start of Phase 2.

### 2026-12-10: Phase 2 is implemented

- Implemented Phase 2 (4.2.2).
- Decided: `json_quoted()` writes the runs of the characters that need no escape at once (Hidehisa, after asking about its cost against `std::quoted`). The test gives `server::ws_allowed_origins` in a configuration file (S9).
- Found: a command-line argument with a space or a tab fails to parse. Recorded in `docs/dev/todo.md` (§8).
- Checked: `json_quoted()` for all the bytes, the build, `ctest` with the 7 tests, and the failures of the new test without the changes and without the check of `XPMHolder` (4.2.2).

Next: Phase 3 (§4.3), after Hidehisa confirms Phase 2 and the start of Phase 3.

### 2026-12-10: Phase 3 is dropped

- At the start of Phase 3, Hidehisa decided to drop it (D5).
- Found: the parser of the configuration takes an address only between quotes (4.3.2).
- Recorded in `docs/dev/todo.md`: the request R4, and the unquoted values of the string parameters. Rewrote the item of rcssclient over IPv6, which named `server::listen_address`.
- Decided: R4 (https://github.com/rcsoccersim/rcssserver/issues/160) and the Issue of Phase 3 are closed as not planned. The follow-up in rcssmonitor-web is told that the note on the address to listen on stays.

Next: the merge into develop, by a PR from `fix/reported-issues`, after Hidehisa confirms.
