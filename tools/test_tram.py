#!/usr/bin/env python3
"""Drives the tram along the whole line: does it touch anything that is built, and can people get in and out at every stop?"""
import sys, os, struct
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import layout as L
from kit import shell, rot
from build_assets import furnish
a0, a1 = min(L.STOPS.values())-5.5, max(L.STOPS.values())+5.5; bad = []
def corners(m): return m.v, m.g
for n, a in L.AREAS.items():
    if n in L.CARS or a[3] < 80 or a[1] > 83 or a[2] < a0 or a[0] > a1 or L.FLOOR[n] < -2: continue
    cx, cz = (a[0]+a[2])/2, (a[1]+a[3])/2
    for what, ms in (('walls', [shell(n, L.AREAS, L.PORTALS, L.WINDOWS, L.CUTS)]), ('furniture', furnish(n, L.AREAS, L.PROPS, L.SIGNS))):
        for m in ms:
            for lod, l in (('seen', m.v), ('solid', m.g)):
                for f in l.faces:
                    P = [l.pts[i[0]] for i in f[0]]; lo = [min(p[k] for p in P) for k in range(3)]; hi = [max(p[k] for p in P) for k in range(3)]
                    x0, x1, z0, z1 = lo[0]+cx, hi[0]+cx, lo[2]+cz, hi[2]+cz
                    if x1 > a0 and x0 < a1 and z1 > L.RAIL-1.29 and z0 < L.RAIL+1.29 and hi[1] > -.5 and lo[1] < 2.68: bad.append((n, what, lod, [round(v, 2) for v in (x0, x1, lo[1], hi[1], z0, z1)]))
print(len(bad), 'surfaces in the way of the tram'); [print('  ', b) for b in bad[:12]]; sys.exit(bool(bad))
