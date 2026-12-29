#!/usr/bin/env python3
"""Verify a staged Linux map installation against a separately provisioned runtime."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import subprocess
import tempfile


def output(args, env):
    return subprocess.check_output([str(arg) for arg in args], env=env, text=True,
                                   stderr=subprocess.STDOUT, timeout=30)


def record(path, location):
    digest = hashlib.sha256(path.read_bytes()).hexdigest()
    return {'type': 'file', 'name': path.name, 'hashes': [{'alg': 'SHA-256', 'content': digest}],
            'properties': [{'name': 'netra:delivery', 'value': location}]}


def verify(prefix, runtime, evidence):
    exe = prefix / 'bin/gcs'
    module, = (prefix / 'bin/maps').glob('libgcs_map_native.so')
    docs = prefix / 'share/doc/arkabotics-gcs'
    for notice in ('MAP_07.md', 'MAP_RUNTIME_LICENSES.md', 'THIRD_PARTY.md'):
        if not (docs / notice).is_file():
            raise RuntimeError(f'Missing installed notice {notice}')
    qt_plugins = runtime / 'qt/plugins'
    qt_qml = runtime / 'qt/qml'
    required = [qt_plugins / 'platforms/libqxcb.so', qt_plugins / 'platforms/libqoffscreen.so',
                qt_plugins / 'sqldrivers/libqsqlite.so', qt_qml / 'QtQuick/qmldir',
                qt_qml / 'QtQuick/Controls/qmldir', qt_qml / 'QtQuick/Layouts/qmldir']
    if not all(path.is_file() for path in required):
        raise RuntimeError('Missing required Qt platform, SQL or QML resources')
    with tempfile.TemporaryDirectory() as temp:
        env = dict(PATH='/usr/bin:/bin', LANG='C.UTF-8', XDG_CACHE_HOME=temp + '/cache',
                   XDG_CONFIG_HOME=temp + '/config', XDG_DATA_HOME=temp + '/data',
                   LD_LIBRARY_PATH=str(runtime / 'lib'), QT_PLUGIN_PATH=str(qt_plugins),
                   QML_IMPORT_PATH=str(qt_qml), QT_QPA_PLATFORM='offscreen',
                   QT_QUICK_BACKEND='software', GST_REGISTRY=temp + '/gst-registry')
        linked = set()
        for binary in [exe, module, *(path for path in required if path.suffix == '.so')]:
            dynamic = output(['readelf', '-d', binary], env)
            for search in re.findall(r'\((?:RPATH|RUNPATH)\)[^\n]*\[([^\]]*)\]', dynamic):
                if any(path not in {'$ORIGIN', '$ORIGIN/../lib'} for path in search.split(':')):
                    raise RuntimeError(f'Unexpected embedded runtime search path in {binary.name}')
            libraries = output(['ldd', binary], env)
            if 'not found' in libraries or '/workspace/' in libraries:
                raise RuntimeError(libraries)
            linked.update(Path(i) for i in re.findall(r'=> (/.+?) \(', libraries))
        if not any(p.name.startswith('libQMapLibre.so.3') for p in linked):
            raise RuntimeError('The installed module did not resolve MapLibre Core')
        info = json.loads(output([exe, '--map-backend-info'], env))
        if info.get('status') != 'loaded' or info.get('sdkVersion') != '3.0.0':
            raise RuntimeError(info)
        print(output([exe, '--version'], env).strip(), flush=True)
        print(output([exe, '--desktop', '--smoke-test'], env).strip(), flush=True)
    components = [record(p, 'application package') for p in (exe, module)]
    components += [record(p, 'external Qt runtime') for p in required]
    components += [record(p, 'external shared library') for p in sorted(linked)]
    bom = {'bomFormat': 'CycloneDX', 'specVersion': '1.5', 'version': 1,
           'metadata': {'component': {'type': 'application', 'name': 'NETRA - 1'},
                        'properties': [{'name': 'netra:scope',
                                        'value': 'Staged executables and observed loader dependencies. See license register for data and plugin scope.'}]},
           'components': components}
    evidence.write_text(json.dumps(bom, indent=2) + '\n')
    print(f'Installed native provider verified. SBOM lists {len(components)} files.')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('prefix', type=lambda p: Path(p).resolve())
    parser.add_argument('runtime', type=lambda p: Path(p).resolve())
    parser.add_argument('sbom', type=Path)
    args = parser.parse_args()
    verify(args.prefix, args.runtime, args.sbom)
