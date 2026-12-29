"""End-to-end UDP and renderer fallback checks against the loopback fixture."""
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import threading

from workspace_test import Fixture


def verify(executable, directory):
    with Fixture() as server:
        server.restored = directory / 'unused'
        threading.Thread(target=server.serve_forever, daemon=True).start()
        try:
            env = dict(os.environ, GCS_MAP_STYLE_URL=server.base + '/style',
                       GCS_MAP_OFFLINE='0', GCS_MAP_STORAGE='cache',
                       XDG_CONFIG_HOME=str(directory / 'config'),
                       XDG_CACHE_HOME=str(directory / 'cache'),
                       XDG_DATA_HOME=str(directory / 'data'))
            subprocess.run([executable, 'verification'],
                           env=dict(env, GCS_MAP_VERIFY='native'), timeout=25, check=True)
            before = (server.styles, server.tiles, server.heads)
            subprocess.run([executable, 'verification'],
                           env=dict(env, GCS_MAP_VERIFY='software', QT_QUICK_BACKEND='software'),
                           timeout=15, check=True)
            if before != (server.styles, server.tiles, server.heads):
                raise RuntimeError('Graphics fallback requested map resources')
        finally:
            server.shutdown()


if __name__ == '__main__':
    if not any(os.environ.get(k) for k in ('DISPLAY', 'WAYLAND_DISPLAY', 'QT_QPA_PLATFORM')):
        sys.exit(77)
    with tempfile.TemporaryDirectory() as folder:
        verify(sys.argv[1], Path(folder))
