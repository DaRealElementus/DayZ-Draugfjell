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
    return pts, [(-a, -b, -c) for a, b, c in nor], F, uv2         # stored pointing inwards, see p3d.py


CRASH = os.environ.get('CRASH') == '1'
def main(out):
    P = []
    for n, a in list(L.AREAS.items()):
        if n == 'car0': continue        # the one below the tunnel
        c = ((a[0]+a[2])/2, 0, (a[1]+a[3])/2); P.append(('dfb_area_'+n, c, 0)); i = 0
        while os.path.exists(os.path.join(MOD, 'dfb_set_%s_%d.p3d' % (n, i))): P.append(('dfb_set_%s_%d' % (n, i), c, 0)); i += 1
    S0 = L.SILO['pad']; pc = ((S0[0]+S0[2])/2, (S0[1]+S0[3])/2); top = L.FLOOR['pad']+L.AREAS['pad'][4]
    P += [('dfb_padsky', (pc[0], top+S0[4], pc[1]), 0), ('dfb_padrubble', (pc[0], L.FLOOR['pad'], pc[1]), 0)] if CRASH else [('dfb_padroof', (pc[0], top, pc[1]), 0)]
    for m, a, x, z, yaw, k, i in L.STATIONS:
        if k == 'BREACH' and not CRASH: continue
        P.append(('dfb_'+m, (x, L.floor_y(a, x, z), z), yaw))
    for a, x, z in L.LAMPS: t = L.AREAS[a][4]; P.append(('dfb_lamp', (x, L.FLOOR[a]+(4.4 if t > 5.5 or a == 'chapel' else t)-.02, z), 0))
    for a, b, x, z, ax, w, k in L.PORTALS:
        if k == 'open': continue
        A = L.AREAS[a]; c = ((A[0]+A[2])/2-x, (A[1]+A[3])/2-z); yaw = (90 if c[0] > 0 else 270) if ax == 'x' else (0 if c[1] > 0 else 180); P.append(('dfb_tramdoor' if k == 'tram' else 'dfb_door', (x, L.floor_y(a, x, z), z), 0 if k == 'tram' else yaw))
    SD = os.environ.get('STANDINS')          # folder made by standins.py: a pack in the corridor c7 and round the wreck
    if SD:
        import random; r = random.Random(4); P.append((os.path.join(SD, 'heli'), (pc[0], L.FLOOR['pad'], pc[1]), 0))
        for k in range(30): x = 110.3+k*.42+r.uniform(-.2, .2); P.append((os.path.join(SD, 'fig%d' % (k % 10)), (x, 0, 57.2+r.uniform(-.75, .75)), 270+r.uniform(-14, 14)))
        for k in range(9): P.append((os.path.join(SD, 'fig%d' % (k % 10)), (104.6+r.uniform(-1.6, 1.6), L.FLOOR['pad'], 121.6-k*.75), 185+r.uniform(-25, 25)))
    P += [(os.path.join(MOD, 'dfb_'+f) if '/' not in f else f, tuple(p), y) for f, p, y in json.loads(os.environ.get('EXTRA', '[]'))]      # [["isotope", [x, y, z], yaw], ...]
    blob = bytearray(); objs = []; cache = {}
    for f, c, yaw in P:
        if f not in cache:
            pts, nor, F, uv2 = visual(os.path.join(MOD, f+'.p3d')); g = {}; k2 = 0
            for v, t in F:
                b = g.setdefault(t.split('dfb_')[-1].rsplit('_', 1)[0] if 'dfb_' in t else 'black' if '0.01,0.01' in t else 'glass', [array.array('f') for _ in range(4)]); q = [(pts[i], nor[j], (u, w), uv2[2*(k2+n)], uv2[2*(k2+n)+1]) for n, (i, j, u, w) in enumerate(v)]; k2 += len(v)
                for tri in ((0, 2, 1), (0, 3, 2))[:len(v)-2]:
                    for i in tri: b[0].extend(q[i][0]); b[1].extend(q[i][1]); b[2].extend(q[i][2]); b[3].extend((q[i][3], q[i][4]))
            r = []
            for t, b in g.items():
                o = len(blob)
                for x in b: blob += x.tobytes()
                r.append(({'dfb_zone9': 'board_on', **{'dfb_zone%s' % q: 'board_on' for q in os.environ.get('ZONES', '2,6').split(',')}}.get(f, 'board_idle') if t == 'board' and 'dfb_zone' in f else 'board_on' if 'gridslot' in f else t, o, len(b[0])//3))
            cache[f] = r
        objs.append(dict(f=f, p=c, yaw=yaw, g=cache[f]))
    open(os.path.join(out, 'scene.bin'), 'wb').write(blob); json.dump(objs, open(os.path.join(out, 'scene.json'), 'w'))
    print(len(objs), 'objects', len(blob)>>20, 'MB')
main(sys.argv[1])
