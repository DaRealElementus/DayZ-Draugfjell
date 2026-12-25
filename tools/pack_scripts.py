#!/usr/bin/env python3
"""Packs DFB/scripts into packed/DFB_Scripts.pbo. A PBO is a plain archive, so this needs no DayZ Tools. The models do: see build.bat."""
import hashlib, os, struct
ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')); SRC = os.path.join(ROOT, 'DFB', 'scripts'); OUT = os.path.join(ROOT, 'packed', 'DFB_Scripts.pbo')
def pack():
    names = sorted(os.path.relpath(os.path.join(r, f), SRC).replace('/', '\\') for r, _, fs in os.walk(SRC) for f in fs)
    data = [open(os.path.join(SRC, n.replace('\\', '/')), 'rb').read() for n in names]
    b = b'\0'+b'sreV'+bytes(16)+b'prefix\0DFB\\scripts\0'+b'\0'
    for n, d in zip(names, data): b += n.encode()+b'\0'+struct.pack('<5I', 0, 0, 0, 0, len(d))
    b += b'\0'+bytes(20)+b''.join(data); b += b'\0'+hashlib.sha1(b).digest()
    os.makedirs(os.path.dirname(OUT), exist_ok=True); open(OUT, 'wb').write(b); return names
def read(path):
    b = open(path, 'rb').read(); assert b[-21] == 0 and hashlib.sha1(b[:-21]).digest() == b[-20:]; o = 0; props = {}; files = []
    def z():
        nonlocal o
        e = b.index(b'\0', o); s = b[o:e].decode(); o = e+1; return s
    while True:
        n = z(); h = struct.unpack_from('<5I', b, o); o += 20
        if h[0] == 0x56657273:
            while True:
                k = z()
                if not k: break
                props[k] = z()
        elif not n: break
        else: files.append((n, h[4]))
    out = {}
    for n, s in files: out[n] = b[o:o+s]; o += s
    assert o == len(b)-21; return props, out
if __name__ == '__main__':
    n = pack(); p, f = read(OUT); assert all(open(os.path.join(SRC, k.replace('\\', '/')), 'rb').read() == v for k, v in f.items()) and len(f) == len(n); print(OUT, p, len(f), 'files', os.path.getsize(OUT), 'bytes')
