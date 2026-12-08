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

The server runs in a temporary directory, which is also its configuration
directory (RCSS_CONF_DIR), so that ~/.rcssserver is not touched. It uses the
ports from <base port> to <base port> + 3: UDP for players, offline coaches
and online coaches, and TCP or WebSocket for the test of each. The
temporary directory is removed if the test passes, and kept otherwise.

Only the standard library of Python 3 is used.
(docs/plan/2026-12-08-00_dev-environment.md, D6, D14 and D15)
"""

import base64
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

    def __init__(self, binary, base, workdir, extra=()):
        self.workdir = workdir
        self.stdout_path = os.path.join(workdir, 'stdout.txt')
        env = dict(os.environ, RCSS_CONF_DIR=workdir)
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


def udp_init(server, port, team):
    """Send the init of a player over UDP until the server replies, and
    return the reply. The retries wait for the server to be ready."""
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
                return reply.decode()
    finally:
        sock.close()
    raise Failure('no reply to init over UDP within %d seconds' % TIMEOUT)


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


TESTS = {
    'start_stop': test_start_stop,
    'rcssclient': test_rcssclient,
    'tcp': test_tcp,
    'websocket': test_websocket,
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
