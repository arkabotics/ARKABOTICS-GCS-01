"""Longer preview control, from the checkout root with E set to a fresh directory."""
import json
import os
from pathlib import Path
import statistics
import sys
import tempfile

sys.path[:0] = ['tests/multimedia', 'benchmarks/scripts']
from display import environment_for
from observe import observe
from rtsp_fixture import Server, fixture


def main():
    frames = fixture()
    with Server(frames) as server, tempfile.TemporaryDirectory() as directory:
        row = observe(['build/media/bin/gcs_media_probe', '--rtsp', server.url,
                       '--duration-ms', '60000', '--profile', 'efficiency'],
                      environment_for(directory, None), 85, .5)
        row['connections'] = server.connections
        rss = [point['rssKiB'] / 1024 for point in row['process']]
        row['first10medianMiB'] = statistics.median(rss[:10]) if rss else None
        row['last10medianMiB'] = statistics.median(rss[-10:]) if rss else None
        row['maxThreads'] = max((point['threads'] for point in row['process']), default=None)
        row['maxFds'] = max((point['fds'] for point in row['process']), default=None)
        row['passed'] = (row['exit'] == 0 and server.connections == 1
                         and row['result']['delivered'] >= 1770 and row['result']['durationReached'])
        path = Path(os.environ['E']) / 'minute.json'
        with path.open('x') as target:
            print(json.dumps(row, indent=2), file=target)
        print(row['passed'], row['first10medianMiB'], row['last10medianMiB'])
        return 0 if row['passed'] else 1


if __name__ == '__main__':
    sys.exit(main())
