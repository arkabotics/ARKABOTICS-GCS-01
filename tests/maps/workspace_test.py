"""Exercise the production Qt Quick workspace using a disposable loopback MVT source."""
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import json
import os
from pathlib import Path
import re
import select
import socket
import subprocess
import sys
import tempfile
import threading


def varint(value):
    data = bytearray()
    while value > 127:
        data.append(128 | (value & 127))
        value >>= 7
    data.append(value)
    return bytes(data)


def field(number, data):
    return varint(number * 8 + 2) + varint(len(data)) + data


# A single clockwise square in a 4096-unit MVT extent. Green fill on a blue
# background lets the pixel check distinguish decoded geometry from style load.
geometry = b''.join(map(varint, (9, 1024, 1024, 26, 6144, 0, 0, 6144, 6143, 0, 15)))
feature = bytes((24, 3)) + field(4, geometry)
TILE = field(3, bytes((120, 2, 40)) + varint(4096) + field(1, b'fixture') + field(2, feature))


class Fixture(ThreadingHTTPServer):
    daemon_threads = True

    def __init__(self):
        super().__init__(('127.0.0.1', 0), Handler)
        self.base = f'http://127.0.0.1:{self.server_port}'
        self.mode = ''
        self.early = False
        self.heads = 0
        self.styles = self.tiles = self.pending = 0
        self.agents = set()
        self.lock = threading.Lock()


class Handler(BaseHTTPRequestHandler):
    def log_message(self, *args):
        pass

    def do_HEAD(self):
        with self.server.lock:
            if self.server.mode == 'cold' and not self.server.restored.exists():
                self.server.early = True
            self.server.agents.add(self.headers.get('User-Agent', ''))
            self.server.heads += 1
        self.send_response(200)
        self.end_headers()

    def do_GET(self):
        fixture = self.server
        style = self.path == '/style'
        with fixture.lock:
            if fixture.mode == 'cold' and not fixture.restored.exists():
                fixture.early = True
            fixture.agents.add(self.headers.get('User-Agent', ''))
            fixture.styles += int(style)
            fixture.tiles += int(not style)
        unavailable = not fixture.restored.exists()
        if fixture.mode == 'cancel' or (
                fixture.mode == 'tile-timeout' and not style and unavailable):
            with fixture.lock:
                fixture.pending += 1
            try:
                # Wait for the client to retire the outstanding request.
                if fixture.mode == 'cancel':
                    Path(str(fixture.restored) + '.pending').touch()
                readable, _, _ = select.select([self.connection], [], [], 55)
                if fixture.mode == 'cancel' and readable:
                    try:
                        closed = self.connection.recv(1, socket.MSG_PEEK) == b''
                    except ConnectionResetError:
                        closed = True
                    if closed:
                        Path(str(fixture.restored) + '.closed').touch()
            finally:
                with fixture.lock:
                    fixture.pending -= 1
            return
        if style:
            data = json.dumps({
                'version': 8,
                'sources': {'local': {'type': 'vector', 'tiles': [
                    fixture.base + '/tile/{z}/{x}/{y}']}},
                'layers': [
                    {'id': 'background', 'type': 'background',
                     'paint': {'background-color': '#374c6b'}},
                    {'id': 'geometry', 'type': 'fill', 'source': 'local',
                     'source-layer': 'fixture', 'paint': {'fill-color': '#47775c'}},
                ],
            }).encode()
            if fixture.mode == 'recover' and unavailable:
                data = b'invalid style'
        else:
            data = TILE
        self.send_response(200)
        if fixture.mode == 'offline':
            self.send_header('Cache-Control', 'public, max-age=3600')
            self.send_header('Last-Modified', 'Wed, 01 Jan 2025 00:00:00 GMT')
        else:
            self.send_header('Cache-Control', 'no-store')
        self.send_header('Content-Type', 'application/json' if style else 'application/vnd.mapbox-vector-tile')
        self.send_header('Content-Length', str(len(data)))
        self.end_headers()
        try:
            self.wfile.write(data)
        except (BrokenPipeError, ConnectionResetError):
            pass


def run(executable, root, map_only=False):
    expected = {}
    entry = 'geometry' if map_only else 'exercise'
    for mode in (entry, 'restore', 'position', 'recover', 'tile-timeout', 'cancel', 'cache'):
        state = root / (entry if mode == 'restore' else mode)
        with Fixture() as fixture:
            fixture.mode = mode
            fixture.restored = root / (mode + "-restored")
            threading.Thread(target=fixture.serve_forever, daemon=True).start()
            env = dict(os.environ, **expected, GCS_MAP_TEST=mode, GCS_FIXTURE_RESTORED=str(fixture.restored),
                       GCS_MAP_STYLE_URL=fixture.base + '/style',
                       XDG_CONFIG_HOME=str(state / 'config'), XDG_CACHE_HOME=str(state / 'cache'),
                       XDG_DATA_HOME=str(state / 'data'))
            if mode == 'cache':
                cache = Path(str(fixture.restored) + '.cache')
                cache.write_text('cache-test')
                env['XDG_CACHE_HOME'] = str(cache)
            result = subprocess.run([executable], env=env, capture_output=True, text=True,
                                    timeout=90)
            print(mode, result.stdout, result.stderr, flush=True)
            if result.returncode:
                raise RuntimeError(f'{mode} exited {result.returncode}')
            if mode == entry:
                match = re.search(r'RESTORE ([^\n|]+) \| ([^\n]+)', result.stdout + result.stderr)
                expected = dict(GCS_EXPECT_CENTER=match[1].strip(), GCS_EXPECT_SCALE=match[2].strip())
            if mode == 'cancel' and fixture.styles != 1:
                raise RuntimeError('Closing the page did not retire scheduled work')
            print('style requests', fixture.styles, 'tile requests', fixture.tiles,
                  'outstanding', fixture.pending, 'user agents', sorted(fixture.agents), flush=True)
            if not fixture.agents or not all(agent.startswith('Arkabotics-GCS-01/') for agent in fixture.agents):
                raise RuntimeError('Map request missing the application user agent')
            if fixture.pending:
                raise RuntimeError('Outstanding loopback request after shutdown')
            fixture.shutdown()


if __name__ == '__main__':
    if not (os.environ.get('DISPLAY') or os.environ.get('WAYLAND_DISPLAY') or os.environ.get('QT_QPA_PLATFORM')):
        print('A Qt Quick OpenGL display is required for map.workspace')
        sys.exit(77)
    with tempfile.TemporaryDirectory() as folder:
        run(sys.argv[1], Path(folder), '--map-only' in sys.argv[2:])
