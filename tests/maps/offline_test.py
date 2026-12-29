"""Exercise the native disk cache across independent processes, without public requests."""
import os
from pathlib import Path
import sqlite3
import subprocess
import sys
import tempfile
import threading

from workspace_test import Fixture


def exercise(executable, root):
    with Fixture() as server:
        server.mode = 'offline'
        server.restored = root / 'flag'
        threading.Thread(target=server.serve_forever, daemon=True).start()

        def launch(mode, offline=False, folder='data'):
            env = dict(os.environ, GCS_MAP_TEST=mode, GCS_MAP_STORAGE='data',
                       GCS_MAP_OFFLINE=str(int(offline)), GCS_MAP_STYLE_URL=server.base + '/style',
                       XDG_CONFIG_HOME=str(root / 'config'), XDG_DATA_HOME=str(root / folder),
                       XDG_CACHE_HOME=str(root / 'cache'))
            env['GCS_FIXTURE_RESTORED'] = str(server.restored)
            before = (server.styles, server.tiles, server.heads)
            print(mode, flush=True)
            subprocess.run([executable], env=env, timeout=25, check=True)
            requests = (server.styles, server.tiles, server.heads)
            print('requests before/after', before, requests, flush=True)
            if mode in ('cached', 'blocked', 'partial') and before != requests:
                raise RuntimeError('Unexpected network access')
            if server.pending or any(not agent.startswith('Arkabotics-GCS-01/') for agent in server.agents):
                raise RuntimeError('Unexpected request identity or lifetime')

        launch('warm')
        if not server.styles or not server.tiles:
            raise RuntimeError('Fixture was not populated')
        db, = (root / 'data').rglob('tiles.sqlite')
        launch('cached', True)
        launch('switch')
        with sqlite3.connect(db) as connection:
            connection.execute("CREATE TABLE pressure (payload BLOB)")
            connection.execute("INSERT INTO pressure VALUES(zeroblob(33554432))")
        connection.close()
        launch('rebuild')
        rejected = db.with_suffix('.sqlite.rejected')
        if rejected.stat().st_size <= 33554432 or db.stat().st_size > 33554432:
            raise RuntimeError('Oversized database was reused')
        rejected.unlink()
        with sqlite3.connect(db) as connection:
            connection.execute('DELETE FROM tiles')
        connection.close()
        launch('partial', True)
        db.write_bytes(b'corrupt fixture')
        launch('rebuild')
        rejected = db.with_suffix('.sqlite.rejected')
        if rejected.read_bytes() != b'corrupt fixture':
            raise RuntimeError('Damaged database was not preserved')
        db.unlink()
        db.symlink_to(rejected)
        launch('blocked')
        db.unlink()
        with db.open('wb') as oversized:
            oversized.truncate(49 * 1024 * 1024)
        launch('blocked')
        server.mode = 'cold'
        launch('cold', True, 'cold')
        if server.early:
            raise RuntimeError('Cold cache contacted the network before user action')
        server.shutdown()


if __name__ == '__main__':
    if not any(os.environ.get(k) for k in ('DISPLAY', 'WAYLAND_DISPLAY', 'QT_QPA_PLATFORM')):
        sys.exit(77)
    with tempfile.TemporaryDirectory() as directory:
        exercise(sys.argv[1], Path(directory))
