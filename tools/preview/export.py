#!/usr/bin/env python3
"""Reads the finished .p3d files back and writes scene.bin/scene.json for render.js (a stand-in renderer, not DayZ's)."""
import json, os, sys, struct, math, array
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
import layout as L
MOD = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'DFB', 'models')


def visual(path):
    d = open(path, 'rb').read(); _, _, np_, nn, nf, _ = struct.unpack('<IIIIII', d[16:40]); o = 40
    pts = [struct.unpack_from('<fff', d, o+16*i) for i in range(np_)]; o += 16*np_
    nor = [struct.unpack_from('<fff', d, o+12*i) for i in range(nn)]; o += 12*nn; F = []
    for _ in range(nf):
        k, = struct.unpack_from('<I', d, o); v = [struct.unpack_from('<IIff', d, o+4+16*j) for j in range(k)]; o += 72
        e = d.index(b'\0', o); t = d[o:e].decode(); o = e+1; e = d.index(b'\0', o); o = e+1; F.append((v, t))
    o += 4; uv2 = None
    while True:
        o += 1; e = d.index(b'\0', o); n = d[o:e]; sz, = struct.unpack_from('<I', d, e+1); o = e+5
        if n == b'#UVSet#' and struct.unpack_from('<I', d, o)[0] == 1: uv2 = struct.unpack_from('<%df' % ((sz-4)//4), d, o+4)
        if n == b'#EndOfFile#': break
        o += sz
    return pts, nor, F, uv2


def main(out):
    P = []
    for n, a in list(L.AREAS.items()):
        c = ((a[0]+a[2])/2, 0, (a[1]+a[3])/2); P.append(('dfb_area_'+n, c, 0)); i = 0
        while os.path.exists(os.path.join(MOD, 'dfb_set_%s_%d.p3d' % (n, i))): P.append(('dfb_set_%s_%d' % (n, i), c, 0)); i += 1
    for m, a, x, z, yaw, *_ in L.STATIONS: P.append(('dfb_'+m, (x, L.floor_y(a, x, z), z), yaw))
    for a, x, z in L.LAMPS: t = L.FLOOR[a]+L.AREAS[a][4]; P.append(('dfb_lamp', (x, (4.4 if t > 5.5 or a == 'chapel' else t)-.02, z), 0))
    for a, b, x, z, ax, w, k in L.PORTALS:
        if k == 'open': continue
        A = L.AREAS[a]; c = ((A[0]+A[2])/2-x, (A[1]+A[3])/2-z); yaw = (90 if c[0] > 0 else 270) if ax == 'x' else (0 if c[1] > 0 else 180); P.append(('dfb_tramdoor' if k == 'tram' else 'dfb_door', (x, L.floor_y(a, x, z), z), 0 if k == 'tram' else yaw))
    blob = bytearray(); objs = []; cache = {}
    for f, c, yaw in P:
        if f not in cache:
            pts, nor, F, uv2 = visual(os.path.join(MOD, f+'.p3d')); g = {}; k2 = 0
            for v, t in F:
                b = g.setdefault(t.split('dfb_')[-1].rsplit('_', 1)[0] if 'dfb_' in t else 'glass', [array.array('f') for _ in range(4)]); q = [(pts[i], nor[j], (u, w), uv2[2*(k2+n)], uv2[2*(k2+n)+1]) for n, (i, j, u, w) in enumerate(v)]; k2 += len(v)
                for tri in ((0, 1, 2), (0, 2, 3))[:len(v)-2]:
                    for i in tri: b[0].extend(q[i][0]); b[1].extend(q[i][1]); b[2].extend(q[i][2]); b[3].extend((q[i][3], q[i][4]))
            r = []
            for t, b in g.items():
                o = len(blob)
                for x in b: blob += x.tobytes()
                r.append((t, o, len(b[0])//3))
            cache[f] = r
        objs.append(dict(f=f, p=c, yaw=yaw, g=cache[f]))
    open(os.path.join(out, 'scene.bin'), 'wb').write(blob); json.dump(objs, open(os.path.join(out, 'scene.json'), 'w'))
    print(len(objs), 'objects', len(blob)>>20, 'MB')
main(sys.argv[1])
