#!/usr/bin/env python3
"""Fires shots through the assembled bunker: is there something to see wherever collision stops a bullet?
python3 tools/test_shots.py [shots] [seed]"""
import sys, os, random, math, collections, multiprocessing
import numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import layout as L
from kit import shell, rot
from furniture import prop, singles
SLACK, CELL = .3, 1.0
def world():
    """every visible triangle and every fire box of the main bunker, in layout coordinates"""
    T, B, own = [], [], []; ST = {}; singles(lambda m, c, *a, **k: ST.setdefault(c.lower(), m))
    def add(m, off, yaw, tag):
        a = math.radians(yaw); c, s = math.cos(a), math.sin(a); M = np.array([[c, 0, s], [0, 1, 0], [-s, 0, c]]); o = np.array(off)
        P = np.array(m.v.pts) @ M.T + o if m.v.pts else np.zeros((0, 3))
        for ix, *_ in m.v.faces:
            q = [P[i[0]] for i in ix]; T.append((q[0], q[1], q[2]))
            if len(q) == 4: T.append((q[0], q[2], q[3]))
        F = np.array(m.f.pts) @ M.T + o if m.f.pts else None
        for n, (ps, fs) in m.f.sel.items():
            if not n.startswith('Component'): continue
            pl = []; ce = F[sorted(ps)].mean(0)
            for f in fs:
                q = [F[i[0]] for i in m.f.faces[f][0]]; nn = np.cross(q[1]-q[0], q[2]-q[0]); l = np.linalg.norm(nn); nn = nn/l if l else np.array([0, 1., 0]); nn = -nn if nn @ (ce-q[0]) > 0 else nn; pl.append((*nn, nn @ q[0]))
            B.append(pl); own.append((tag, n))
    for n, a in L.AREAS.items(): add(shell(n, L.AREAS, L.PORTALS, L.WINDOWS, L.CUTS), ((a[0]+a[2])/2, 0, (a[1]+a[3])/2), 0, 'room '+n)
    cnt = collections.Counter()
    for k, a, x, z, yaw in L.PROPS: cnt[a] += 1; add(prop(k, cnt[a] % 5)[0], (x, L.floor_y(a, x, z), z), yaw, k+' in '+a)
    for m, a, x, z, yaw, *_ in L.STATIONS:
        if m in ST and m != 'breach': add(ST[m], (x, L.floor_y(a, x, z), z), yaw, m+' in '+a)
    return np.array(T), np.array(B), own
def fire(job):
    n, seed = job; R = random.Random(seed); out = []; names = [a for a in L.AREAS if a not in L.CARS]; w = [(L.AREAS[a][2]-L.AREAS[a][0])*(L.AREAS[a][3]-L.AREAS[a][1])+30 for a in names]
    for _ in range(n):
        a = R.choices(names, w)[0]; r = L.AREAS[a]; x, z = R.uniform(r[0]+.4, r[2]-.4), R.uniform(r[1]+.4, r[3]-.4); o = np.array([x, L.floor_y(a, x, z)+R.uniform(1.0, 1.7), z]); y = R.uniform(0, 2*math.pi); d = np.array([math.sin(y), R.uniform(-.12, .15), math.cos(y)]); d /= np.linalg.norm(d)
        den = B[..., :3] @ d; num = B[..., 3]-B[..., :3] @ o
        if ((num > 0).all(1)).any(): continue                                   # stands inside something
        with np.errstate(divide='ignore', invalid='ignore'): t = num/den
        lo = np.where(den < -1e-9, t, np.where((abs(den) <= 1e-9) & (num < 0), np.inf, -np.inf)).max(1); hi = np.where(den > 1e-9, t, np.inf).min(1); lo = np.where((lo < hi) & (lo > 0), lo, np.inf); i = int(lo.argmin()); th = lo[i]
        if th > 60: out.append(('nothing', a, None)); continue
        back = 3.5 if own[i][0].startswith('room') else 1.2              # behind a vaulted roof or bulging rock there is more room
        c = set()
        for s in np.arange(max(0, th-back), th+SLACK+.2, .2): c.add(tuple(np.floor((o+d*s)/CELL).astype(int)))
        ids = sorted({k for q in c for k in G.get(q, ())}); seen = False
        if ids:
            q = T[ids]; e1, e2 = q[:, 1]-q[:, 0], q[:, 2]-q[:, 0]; h = np.cross(d, e2); det = (e1*h).sum(1)
            with np.errstate(divide='ignore', invalid='ignore'):
                s = o-q[:, 0]; u = (s*h).sum(1)/det; k = np.cross(s, e1); v = (k @ d)/det; tt = (e2*k).sum(1)/det
            seen = bool(((abs(det) > 1e-12) & (u >= -1e-6) & (v >= -1e-6) & (u+v <= 1+1e-6) & (tt > max(0, th-back)) & (tt < th+SLACK)).any())
        out.append(('ok' if seen else 'ghost', own[i], tuple(round(float(q), 1) for q in o+d*th)))
    return out
if __name__ == '__main__':
    N = int(sys.argv[1]) if len(sys.argv) > 1 else 20000; S = int(sys.argv[2]) if len(sys.argv) > 2 else 1
    T, B, own = world(); G = collections.defaultdict(list); lo, hi = np.floor(T.min(1)/CELL).astype(int), np.floor(T.max(1)/CELL).astype(int)
    for i, (a, b) in enumerate(zip(lo.tolist(), hi.tolist())):
        for x in range(a[0], b[0]+1):
            for y in range(a[1], b[1]+1):
                for z in range(a[2], b[2]+1): G[(x, y, z)].append(i)
    n = os.cpu_count()
    with multiprocessing.get_context('fork').Pool(n) as p: R = [r for q in p.map(fire, [(N//n, S*1000+i) for i in range(n)]) for r in q]
    c = collections.Counter(r[0] for r in R); print(len(T), 'triangles,', len(B), 'fire boxes;', dict(c), '-> %.2f%% of the shots stop at nothing' % (100*c['ghost']/len(R)))
    g = collections.defaultdict(list)
    for k, o, p in R:
        if k == 'ghost': g[o[0]].append(p)
    for k, v in sorted(g.items(), key=lambda q: -len(q[1]))[:45]: print('%5d  %-24s %s' % (len(v), k, v[:4]))
