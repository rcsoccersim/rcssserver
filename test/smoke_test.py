#!/usr/bin/env python3
"""Smoke tests of rcssserver and rcssclient, run by CTest.

usage: smoke_test.py <test> <rcssserver> <base port> [<rcssclient>]

<test> is one of:

start_stop  rcssserver starts, replies to the init of a player over UDP,
            stops on SIGINT with the exit status 0, and leaves the game log
            and the text log.
rcssclient  rcssclient (the last argument) connects to the server, and
            prints the reply to its init.
tcp         A player connects over TCP, and its init is accepted.
websocket   A player connects over WebSocket (the path /player), and its init
            is accepted.
monitor_commands
            In the coach mode, a monitor with the JSON protocol sends
            dispcard, dispdiscard, dispplayer and dispfoul with a side or a
            uniform number out of range. Each gets (error illegal_command_form)
            and changes no player. Then dispcard gives a yellow card, and
            change_player_type changes the player type.
json_strings
            A string server parameter with control characters, given in a
            configuration file, is read back the same from the JSON monitor
            protocol and the JSON game log. An online coach sends team
            graphics: the one with a tab is accepted, and the ones with a
            control character and with a byte from 0x80 are rejected.
home        rcssserver runs without RCSS_CONF_DIR, with HOME set to a
            directory in the temporary directory, and without USER and
            USERNAME. It writes server.conf, player.conf and CSVSaver.conf
            into $HOME/.rcssserver, and makes no directory named ~.

The server runs in a temporary directory, which is also its configuration
directory (RCSS_CONF_DIR), so that ~/.rcssserver is not touched; in the test
home, its configuration directory is ~/.rcssserver in a temporary HOME. It
uses the ports from <base port> to <base port> + 3: UDP for players, offline
coaches and online coaches, and TCP or WebSocket for the test of each. The
temporary directory is removed if the test passes, and kept otherwise.

Only the standard library of Python 3 is used.
(docs/plan/2026-12-08-00_dev-environment.md, D6, D14 and D15; the test home:
docs/plan/2026-12-12-00_windows-wsl2.md, S7)
"""

import base64
import json
import os
import re
import select
import shutil
import signal
import socket
import struct
import subprocess
import sys
import tempfile
import time

HOST = '127.0.0.1'
# seconds to wait for the server, a reply, or the end of a process
TIMEOUT = 10.0
INIT_REPLY = re.compile(rb'\(init [lr] 1 before_kick_off\)')


class Failure(Exception):
    pass


class Server:
    """rcssserver in a temporary directory"""

    def __init__(self, binary, base, workdir, extra=(), home=None):
        """The configuration directory is workdir (RCSS_CONF_DIR), or with
        home, ~/.rcssserver with HOME set to home, and without USER and
        USERNAME (the test home)."""
        self.workdir = workdir
        self.stdout_path = os.path.join(workdir, 'stdout.txt')
        env = dict(os.environ)
        if home is None:
            env['RCSS_CONF_DIR'] = workdir
        else:
            for name in ('RCSS_CONF_DIR', 'USER', 'USERNAME'):
                env.pop(name, None)
            env['HOME'] = home
        args = [binary,
                'server::port=%d' % base,
                'server::coach_port=%d' % (base + 1),
                'server::olcoach_port=%d' % (base + 2)] + list(extra)
        with open(self.stdout_path, 'wb') as log:
            # The game log and the text log go to the working directory.
            self.proc = subprocess.Popen(args, stdout=log, stderr=subprocess.STDOUT,
                                         cwd=workdir, env=env)

    def check_running(self):
        code = self.proc.poll()
        if code is not None:
            raise Failure('rcssserver exited with the status %d' % code)

    def stop(self):
        """stop the server with SIGINT, and check that it exits with 0"""
        self.check_running()
        self.proc.send_signal(signal.SIGINT)
        try:
            code = self.proc.wait(timeout=TIMEOUT)
        except subprocess.TimeoutExpired:
            self.proc.kill()
            self.proc.wait()
            raise Failure('rcssserver did not stop within %d seconds after SIGINT' % TIMEOUT)
        if code != 0:
            raise Failure('rcssserver exited with the status %d after SIGINT' % code)

    def kill(self):
        if self.proc.poll() is None:
            self.proc.kill()
            self.proc.wait()


def init_message(team):
    return ('(init %s (version 19))' % team).encode()


def udp_player(server, port, team):
    """Send the init of a player over UDP until the server replies, and
    return the reply and the socket. The retries wait for the server to be
    ready. The caller closes the socket. The server disconnects the player
    when a message to it is refused, so soon after the socket is closed."""
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    deadline = time.monotonic() + TIMEOUT
    try:
        while time.monotonic() < deadline:
            server.check_running()
            sock.sendto(init_message(team) + b'\0', (HOST, port))
            readable, _, _ = select.select([sock], [], [], 0.2)
            if readable:
                data, _ = sock.recvfrom(65536)
                reply = data.rstrip(b'\0')
                if not INIT_REPLY.match(reply):
                    raise Failure('unexpected reply to init over UDP: %r' % reply)
                return reply.decode(), sock
        raise Failure('no reply to init over UDP within %d seconds' % TIMEOUT)
    except BaseException:
        sock.close()
        raise


def udp_init(server, port, team):
    """the reply to the init of a player over UDP (udp_player), with the
    socket closed"""
    reply, sock = udp_player(server, port, team)
    sock.close()
    return reply


def read_until(fileobj_or_sock, done, what):
    """Read from a pipe or a socket until done(data) is true, and return the data."""
    data = b''
    deadline = time.monotonic() + TIMEOUT
    while not done(data):
        remaining = deadline - time.monotonic()
        if remaining <= 0:
            raise Failure('%s: no expected data within %d seconds. Received: %r'
                          % (what, TIMEOUT, data))
        readable, _, _ = select.select([fileobj_or_sock], [], [], remaining)
        if not readable:
            continue
        if isinstance(fileobj_or_sock, socket.socket):
            chunk = fileobj_or_sock.recv(65536)
        else:
            chunk = os.read(fileobj_or_sock.fileno(), 65536)
        if not chunk:
            raise Failure('%s: closed before the expected data. Received: %r' % (what, data))
        data += chunk
    return data


def test_start_stop(server_binary, base, workdir, _args):
    server = Server(server_binary, base, workdir)
    try:
        print('UDP:', udp_init(server, base, 'SmokeTest'))
        server.stop()
    finally:
        server.kill()
    files = os.listdir(workdir)
    for suffix in ('.rcg', '.rcl'):
        logs = [f for f in files if f.endswith(suffix)]
        if not logs or os.path.getsize(os.path.join(workdir, logs[0])) == 0:
            raise Failure('no %s file, or an empty one, in %s: %s' % (suffix, workdir, files))
        print('log:', logs[0])


def test_rcssclient(server_binary, base, workdir, args):
    if len(args) != 1:
        raise Failure('the test rcssclient needs the path of rcssclient')
    server = Server(server_binary, base, workdir)
    client = None
    try:
        # A player of another team makes sure that the server is ready.
        udp_init(server, base, 'Probe')
        client = subprocess.Popen([args[0], '-server', HOST, '-port', str(base)],
                                  stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                                  stderr=subprocess.STDOUT)
        client.stdin.write(init_message('SmokeTest') + b'\n')
        client.stdin.flush()
        output = read_until(client.stdout, lambda d: INIT_REPLY.search(d), 'rcssclient')
        print('rcssclient:', INIT_REPLY.search(output).group(0).decode())
        # rcssclient keeps receiving after the end of its input, until a signal.
        client.send_signal(signal.SIGINT)
        try:
            client.wait(timeout=TIMEOUT)
        except subprocess.TimeoutExpired:
            raise Failure('rcssclient did not stop within %d seconds after SIGINT' % TIMEOUT)
        server.stop()
    finally:
        if client is not None and client.poll() is None:
            client.kill()
            client.wait()
        server.kill()


def test_tcp(server_binary, base, workdir, _args):
    port = base + 3
    server = Server(server_binary, base, workdir, ['server::tcp_port=%d' % port])
    try:
        udp_init(server, base, 'Probe')
        with socket.create_connection((HOST, port), timeout=TIMEOUT) as sock:
            # Over TCP, a message ends with a null character.
            sock.sendall(init_message('SmokeTest') + b'\0')
            data = read_until(sock, lambda d: b'\0' in d, 'TCP')
        reply = data.split(b'\0', 1)[0]
        if not INIT_REPLY.match(reply):
            raise Failure('unexpected reply to init over TCP: %r' % reply)
        print('TCP:', reply.decode())
        server.stop()
    finally:
        server.kill()


def ws_frame(payload):
    """a masked text frame from a client (RFC 6455)"""
    header = bytes([0x81])
    n = len(payload)
    if n < 126:
        header += bytes([0x80 | n])
    else:
        header += bytes([0x80 | 126]) + struct.pack('!H', n)
    mask = os.urandom(4)
    return header + mask + bytes(b ^ mask[i % 4] for i, b in enumerate(payload))


def ws_first_text(data):
    """the payload of the first complete text frame in data, or None"""
    while len(data) >= 2:
        opcode = data[0] & 0x0f
        n = data[1] & 0x7f
        pos = 2
        if n == 126:
            if len(data) < 4:
                return None
            n = struct.unpack('!H', data[2:4])[0]
            pos = 4
        elif n == 127:
            if len(data) < 10:
                return None
            n = struct.unpack('!Q', data[2:10])[0]
            pos = 10
        if len(data) < pos + n:
            return None
        if opcode == 0x1:
            return data[pos:pos + n]
        if opcode == 0x8:
            raise Failure('the server closed the WebSocket: %r' % data[pos:pos + n])
        data = data[pos + n:]
    return None


def test_websocket(server_binary, base, workdir, _args):
    port = base + 3
    server = Server(server_binary, base, workdir, ['server::ws_port=%d' % port])
    try:
        udp_init(server, base, 'Probe')
        with socket.create_connection((HOST, port), timeout=TIMEOUT) as sock:
            key = base64.b64encode(os.urandom(16)).decode()
            sock.sendall(('GET /player HTTP/1.1\r\n'
                          'Host: %s:%d\r\n'
                          'Upgrade: websocket\r\n'
                          'Connection: Upgrade\r\n'
                          'Sec-WebSocket-Key: %s\r\n'
                          'Sec-WebSocket-Version: 13\r\n'
                          '\r\n' % (HOST, port, key)).encode())
            data = read_until(sock, lambda d: b'\r\n\r\n' in d, 'WebSocket handshake')
            head, _, rest = data.partition(b'\r\n\r\n')
            status = head.split(b'\r\n', 1)[0]
            if b' 101 ' not in status + b' ':
                raise Failure('the WebSocket handshake failed: %r' % status)
            # Over WebSocket, a text message is a message, without a null character.
            sock.sendall(ws_frame(init_message('SmokeTest')))
            data = rest + read_until(sock, lambda d: ws_first_text(rest + d) is not None,
                                     'WebSocket')
        reply = ws_first_text(data)
        if not INIT_REPLY.match(reply):
            raise Failure('unexpected reply to init over WebSocket: %r' % reply)
        print('WebSocket:', reply.decode())
        server.stop()
    finally:
        server.kill()


class JSONMonitor:
    """A monitor over UDP with the JSON protocol, (dispinit version -1).
    The server replies from the socket of the monitor, to which the commands
    are sent. (docs/plan/2026-12-09-01_reported-issues.md, S17)"""

    def __init__(self, server, port):
        self.server = server
        self.sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        self.addr = None
        # Sent once, after a player is accepted: the server is ready, and a
        # second dispinit would make a second monitor.
        self.sock.sendto(b'(dispinit version -1)\0', (HOST, port))

    def close(self):
        self.sock.close()

    def send(self, command):
        self.sock.sendto(command.encode() + b'\0', self.addr)

    def wait_for(self, done, what):
        """Read the messages until done(message) is true, and return the
        message. A reply of an error or a warning fails, unless done takes it."""
        deadline = time.monotonic() + TIMEOUT
        while True:
            remaining = deadline - time.monotonic()
            if remaining <= 0:
                raise Failure('%s: no expected message within %d seconds' % (what, TIMEOUT))
            self.server.check_running()
            readable, _, _ = select.select([self.sock], [], [], min(remaining, 0.2))
            if not readable:
                continue
            data, self.addr = self.sock.recvfrom(65536)
            try:
                message = json.loads(data.rstrip(b'\0').decode())
            except ValueError as e:
                raise Failure('%s: not JSON (%s): %r' % (what, e, data[:200]))
            if done(message):
                return message
            text = message.get('msg', {}).get('message', '')
            if text.startswith(('(error', '(warning')):
                raise Failure('%s: unexpected reply %r' % (what, text))


# the flags of the state of a player (src/types.h)
STAND = 0x00000001
DISCARD = 0x00000100
YELLOW_CARD = 0x00040000
RED_CARD = 0x00080000


def is_reply(text):
    return lambda message: message.get('msg', {}).get('message') == text


def player_in(message, side, unum):
    """the player in a show message, or None for another message"""
    if 'show' not in message:
        return None
    for player in message['show']['players']:
        if player['side'] == side and player['unum'] == unum:
            return player
    raise Failure('no player %s %d in the show' % (side, unum))


# Each names no player, so the server replies an error and does nothing
# (docs/plan/2026-12-09-01_reported-issues.md, D2).
COMMANDS_OUT_OF_RANGE = [
    '(dispcard 1 0 red)',
    '(dispcard 1 12 red)',
    '(dispcard -1 12 yellow)',
    '(dispcard 0 1 red)',
    '(dispdiscard 1 12)',
    '(dispdiscard 2 1)',
    '(dispplayer 1 12 0 0 0)',
    '(dispfoul 0 0 2)',
]


def test_monitor_commands(server_binary, base, workdir, _args):
    # (docs/plan/2026-12-09-01_reported-issues.md, 4.1.1)
    # The coach mode takes change_player_type from a monitor.
    server = Server(server_binary, base, workdir, ['server::coach=true'])
    sockets = []
    try:
        # The sockets of the players stay open, so that the players stay
        # connected: a card is given to a connected player only.
        for team in ('Left', 'Right'):
            _, sock = udp_player(server, base, team)
            sockets.append(sock)
        monitor = JSONMonitor(server, base)
        sockets.append(monitor.sock)
        monitor.wait_for(lambda m: 'show' in m, 'the first show')

        for command in COMMANDS_OUT_OF_RANGE:
            monitor.send(command)
            monitor.wait_for(is_reply('(error illegal_command_form)'), command)
        print('(error illegal_command_form) to %d commands' % len(COMMANDS_OUT_OF_RANGE))
        show = monitor.wait_for(lambda m: 'show' in m, 'a show after the commands')
        for side in ('l', 'r'):
            state = player_in(show, side, 1)['state']
            if not state & STAND or state & (DISCARD | YELLOW_CARD | RED_CARD):
                raise Failure('the player %s 1 is changed: the state 0x%x' % (side, state))

        monitor.send('(dispcard 1 1 yellow)')
        monitor.wait_for(lambda m: (player_in(m, 'l', 1) or {}).get('state', 0) & YELLOW_CARD,
                         '(dispcard 1 1 yellow)')
        print('(dispcard 1 1 yellow): the yellow card in the show')

        monitor.send('(change_player_type Left 1 1)')
        monitor.wait_for(is_reply('(ok change_player_type Left 1 1)'),
                         '(change_player_type Left 1 1)')
        monitor.wait_for(lambda m: (player_in(m, 'l', 1) or {}).get('type') == 1,
                         'the player type in the show')
        print('(change_player_type Left 1 1): ok, and the player type in the show')
        server.stop()
    finally:
        for sock in sockets:
            sock.close()
        server.kill()


def udp_wait_for(server, sock, done, what):
    """Read the datagrams until done(datagram) is true, and return the
    datagram, without its null character, and the address that it came from."""
    deadline = time.monotonic() + TIMEOUT
    while True:
        remaining = deadline - time.monotonic()
        if remaining <= 0:
            raise Failure('%s: no expected message within %d seconds' % (what, TIMEOUT))
        server.check_running()
        readable, _, _ = select.select([sock], [], [], min(remaining, 0.2))
        if readable:
            data, addr = sock.recvfrom(65536)
            data = data.rstrip(b'\0')
            if done(data):
                return data, addr


def udp_olcoach(server, port, team):
    """Send the init of an online coach over UDP, and return the socket and
    the address that the server replies from. A player of the team must be
    connected. The caller closes the socket."""
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    try:
        sock.sendto(('(init %s (version 19))' % team).encode() + b'\0', (HOST, port))
        reply, addr = udp_wait_for(server, sock, lambda d: d.startswith(b'(init'),
                                   'the init of an online coach')
        if not re.match(rb'\(init [lr] ok\)', reply):
            raise Failure('unexpected reply to the init of an online coach: %r' % reply)
        return sock, addr
    except BaseException:
        sock.close()
        raise


def team_graphic(x, y, color, pixel):
    """the team_graphic command of an online coach: a tile of 8 x 8 pixels,
    with one color line and eight same pixel lines"""
    lines = ['8 8 1 1', color] + [pixel] * 8
    return ('(team_graphic (%d %d %s))'
            % (x, y, ' '.join('"%s"' % line for line in lines))).encode('latin-1')


# the replies of the server to a team graphic
TEAM_GRAPHIC_REPLY = re.compile(rb'\((ok team_graphic|error|warning)[ )]')

# A string server parameter with the five control characters that JSON
# escapes in short forms, and two others (docs/plan/2026-12-09-01_reported-issues.md, S9).
# server::ws_allowed_origins has no effect while server::ws_port is 0.
ORIGINS = 'a\tb\nc\rd\be\ff\x01g\x1fh'


def check_origins(server_param, where):
    value = server_param.get('ws_allowed_origins')
    if value != ORIGINS:
        raise Failure('%s: server::ws_allowed_origins is %r, not %r' % (where, value, ORIGINS))


def test_json_strings(server_binary, base, workdir, _args):
    # (docs/plan/2026-12-09-01_reported-issues.md, 4.2.1)
    # A command line argument with a tab or a space fails to parse, so the
    # parameter is given in a configuration file.
    conf = os.path.join(workdir, 'strings.conf')
    with open(conf, 'w') as f:
        f.write('server::ws_allowed_origins = "%s"\n' % ORIGINS)
    server = Server(server_binary, base, workdir,
                    ['server::game_log_version=-1', 'include=' + conf])
    sockets = []
    try:
        _, sock = udp_player(server, base, 'Left')
        sockets.append(sock)
        # Every message that the monitor reads is parsed as JSON.
        monitor = JSONMonitor(server, base)
        sockets.append(monitor.sock)
        message = monitor.wait_for(lambda m: 'server_param' in m, 'server_param')
        check_origins(message['server_param'], 'the monitor')
        print('the monitor: server::ws_allowed_origins is %r' % ORIGINS)

        coach, coach_addr = udp_olcoach(server, base + 2, 'Left')
        sockets.append(coach)
        for x, color, pixel, expected in (
                (0, 'a\tc #ff0000', 'aaaaaaaa', '(ok team_graphic 0 0)'),
                (1, 'a c #ff0000', 'aaa\x01aaaa', '(error invalid_xpm_data)'),
                (2, 'a c #ff0000', 'aaa\x80aaaa', '(error invalid_xpm_data)')):
            coach.sendto(team_graphic(x, 0, color, pixel) + b'\0', coach_addr)
            reply, _ = udp_wait_for(server, coach, TEAM_GRAPHIC_REPLY.match,
                                    'the team graphic (%d 0)' % x)
            if reply.decode() != expected:
                raise Failure('the team graphic (%d 0): %r, not %r' % (x, reply, expected))
            print('the team graphic (%d 0) with %r: %s' % (x, color + ' ' + pixel, expected))
        message = monitor.wait_for(lambda m: 'team_graphic' in m, 'the team graphic')
        graphic = message['team_graphic']
        if (graphic['x'], graphic['y'], graphic['xpm'][1]) != (0, 0, 'a c #ff0000'):
            raise Failure('the monitor: unexpected team graphic %r' % graphic)
        print('the monitor: the team graphic (0 0), with the tab replaced with a space')
        server.stop()
    finally:
        for sock in sockets:
            sock.close()
        server.kill()

    logs = [f for f in os.listdir(workdir) if f.endswith('.rcg')]
    if len(logs) != 1:
        raise Failure('not one game log in %s: %s' % (workdir, logs))
    try:
        with open(os.path.join(workdir, logs[0]), 'rb') as f:
            log = json.loads(f.read().decode())
    except ValueError as e:
        raise Failure('the game log is not JSON: %s' % e)
    params = [item['server_param'] for item in log if 'server_param' in item]
    if len(params) != 1:
        raise Failure('the game log: %d server_param' % len(params))
    check_origins(params[0], 'the game log')
    tiles = [(item['team_graphic']['x'], item['team_graphic']['y'])
             for item in log if 'team_graphic' in item]
    if tiles != [(0, 0)]:
        raise Failure('the game log: the team graphics %r, not [(0, 0)]' % tiles)
    print('the game log: server::ws_allowed_origins, and the team graphic (0 0) only')


def test_home(server_binary, base, workdir, _args):
    # (docs/plan/2026-12-12-00_windows-wsl2.md, S7) Without USER and
    # USERNAME, rcssserver before the plan did not expand ~, and made a
    # directory named ~ in its working directory; with them, it used the
    # real home directory.
    home = os.path.join(workdir, 'home')
    os.mkdir(home)
    server = Server(server_binary, base, workdir, home=home)
    try:
        print('UDP:', udp_init(server, base, 'SmokeTest'))
        server.stop()
    finally:
        server.kill()
    conf_dir = os.path.join(home, '.rcssserver')
    names = ['server.conf', 'player.conf', 'CSVSaver.conf']
    missing = [n for n in names if not os.path.isfile(os.path.join(conf_dir, n))]
    if missing:
        raise Failure('not in %s: %s' % (conf_dir, ', '.join(missing)))
    if os.path.exists(os.path.join(workdir, '~')):
        raise Failure('a directory named ~ is made in %s' % workdir)
    print('$HOME/.rcssserver:', ', '.join(names))


TESTS = {
    'start_stop': test_start_stop,
    'rcssclient': test_rcssclient,
    'tcp': test_tcp,
    'websocket': test_websocket,
    'monitor_commands': test_monitor_commands,
    'json_strings': test_json_strings,
    'home': test_home,
}


def main():
    if len(sys.argv) < 4 or sys.argv[1] not in TESTS:
        sys.exit('usage: smoke_test.py {%s} <rcssserver> <base port> [<rcssclient>]'
                 % '|'.join(TESTS))
    name, server_binary, base = sys.argv[1], sys.argv[2], int(sys.argv[3])
    workdir = tempfile.mkdtemp(prefix='rcssserver-smoke-%s-' % name)
    try:
        TESTS[name](server_binary, base, workdir, sys.argv[4:])
    except (Failure, OSError) as e:
        print('FAIL:', e)
        stdout_path = os.path.join(workdir, 'stdout.txt')
        if os.path.exists(stdout_path):
            with open(stdout_path, 'rb') as f:
                print('--- the output of rcssserver (the last 40 lines):')
                lines = f.read().decode(errors='replace').splitlines()
                print('\n'.join(lines[-40:]))
        print('The files are kept in', workdir)
        sys.exit(1)
    shutil.rmtree(workdir)
    print('PASS')


if __name__ == '__main__':
    main()
