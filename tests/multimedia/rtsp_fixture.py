"""Loopback-only RTSP fixture. Never accepts a remote endpoint or user pipeline."""
import re
import socket
import struct
import subprocess
import threading
import time


def packets(nal):
    if len(nal) <= 1200:
        yield nal
        return
    for i in range(1, len(nal), 1198):
        flags = (128 if i == 1 else 0) | (64 if i + 1198 >= len(nal) else 0)
        yield bytes([(nal[0] & 224) | 28, flags | (nal[0] & 31)]) + nal[i:i + 1198]


def fixture(width=1280, height=720):
    data = subprocess.check_output([
        'ffmpeg', '-v', 'error', '-f', 'lavfi', '-i', f'testsrc2=size={width}x{height}:rate=30',
        '-frames:v', '30', '-c:v', 'libx264', '-threads', '2', '-profile:v', 'baseline',
        '-preset', 'veryfast', '-tune', 'zerolatency', '-x264-params', 'aud=1:keyint=30',
        '-f', 'h264', 'pipe:1'], timeout=25)
    frames = []
    for nal in re.split(b'\x00\x00\x00?\x01', data):
        if nal:
            if nal[0] & 31 == 9:
                frames.append([])
            frames[-1].extend(packets(nal))
    assert len(frames) == 30
    return frames


class Server:
    def __init__(self, frames, mode="normal"):
        self.frames = frames
        self.mode = mode
        self.connections = 0
        self.done = threading.Event()
        self.listener = socket.socket()
        self.listener.bind(('127.0.0.1', 0))
        self.listener.listen(1)
        self.listener.settimeout(.2)
        self.url = 'rtsp://127.0.0.1:%d/fixture' % self.listener.getsockname()[1]
        self.thread = threading.Thread(target=self.serve)

    def __enter__(self):
        self.thread.start()
        return self

    def __exit__(self, *_):
        self.done.set()
        self.thread.join(4)
        self.listener.close()
        assert not self.thread.is_alive()

    def serve(self):
        while not self.done.is_set():
            try:
                conn, _ = self.listener.accept()
                with conn:
                    conn.settimeout(2)
                    self.connections += 1
                    self.session(conn)
            except (ConnectionError, TimeoutError):
                continue

    def session(self, conn):
        if self.mode == 'silent':
            self.done.wait(6)
            return
        codec = 'H265' if self.mode == 'unsupported' else 'H264'
        sdp = ('v=0\r\no=- 1 1 IN IP4 127.0.0.1\r\ns=Fixture\r\nc=IN IP4 127.0.0.1\r\n'
               't=0 0\r\na=control:*\r\nm=video 0 RTP/AVP 96\r\n'
               f'a=rtpmap:96 {codec}/90000\r\na=fmtp:96 packetization-mode=1\r\n'
               'a=framerate:30\r\na=control:trackID=0\r\n')
        with conn.makefile('rb') as stream:
            while first := stream.readline():
                headers = {}
                while line := stream.readline().strip():
                    key, _, value = line.partition(b':')
                    headers[key.lower().decode()] = value.strip().decode()
                method = first.split()[0]
                extra = {b'OPTIONS': 'Public: DESCRIBE, SETUP, PLAY, TEARDOWN\r\n',
                         b'DESCRIBE': f'Content-Type: application/sdp\r\nContent-Base: {self.url}/\r\n',
                         b'SETUP': 'Transport: RTP/AVP/TCP;unicast;interleaved=0-1\r\nSession: 1234\r\n',
                         b'PLAY': 'Session: 1234\r\nRange: npt=0-\r\n'}.get(method, '')
                body = sdp if method == b'DESCRIBE' else ''
                conn.sendall((f'RTSP/1.0 200 OK\r\nCSeq: {headers["cseq"]}\r\n{extra}'
                              f'Content-Length: {len(body)}\r\n\r\n{body}').encode())
                if method == b'PLAY':
                    break
            else:
                return
        start = time.monotonic()
        seq = 10
        for n in range(2100):  # Outlive the 60 s first-frame timer and teardown.
            if self.done.wait(max(0, start + n / 30 - time.monotonic())):
                break
            if n == 45 and self.connections == 1:
                if self.mode == 'cut':
                    return
                if self.mode == 'gap':
                    seq += 1
                if self.mode == 'stale':
                    self.done.wait(1.2)
                    start += 1.2
            frame = self.frames[n % 30]
            wire = bytearray()
            for index, payload in enumerate(frame):
                last = index + 1 == len(frame)
                wire.extend(struct.pack('!BBHBBHII', 36, 0, 12 + len(payload), 128,
                                        224 if last else 96, seq % 65536, 3000 * n, 123))
                wire.extend(payload)
                seq += 1
            conn.sendall(wire)
