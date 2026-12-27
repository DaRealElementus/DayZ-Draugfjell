#!/usr/bin/env python3
"""Plays the infected's steering (DFB_Instance.Waypoint, DFB_Nav.Step, DFB_Brain.Around) on the generated layout: does everybody arrive?"""
import re, os, math, random, sys
s = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'DFB', 'scripts', '3_Game', 'DFB', 'DFB_LayoutData.c')).read(); s = s[:s.index('static DFB_Layout Intro(')]+s[s.index('static void Nav('):]
F = lambda n: [[float(x) if re.match(r'-?[\d.]+$', x.strip()) else x.strip().strip('"') for x in m.split(',')] for m in re.findall(r'l\.%s\((.*?)\);' % n, s)]
A, P, ST = F('AddArea'), F('AddPortal'), F('AddStation'); X0, Z0, W, H = [float(x) for x in re.search(r'n\.Setup\((.*?)\)', s).group(1).split(',')]; W, H = int(W), int(H)
G = [[int(b) for c in r for b in '{:04b}'.format(int(c, 16))][:W] for r in re.findall(r'n\.Row\("(\w+)"', s)]; assert len(G) == H
N = len(A); C = [((a[1]+a[3])/2, (a[2]+a[4])/2) for a in A]; INF = 1e5; SL = {int(q[0]): q[1:] for q in F('AddSlope')}
def fy(i, x, z):
    if i not in SL: return A[i][8]
    ax, a, b, ya, yb = SL[i]; return ya+(yb-ya)*min(1, max(0, ((x if ax == 'true' else z)-a)/(b-a)))
FC = [(c[0], fy(i, *c), c[1]) for i, c in enumerate(C)]
D = [[0 if i == j else INF for j in range(N)] for i in range(N)]; NX = [[-1]*N for _ in range(N)]
for k, p in enumerate(P):
    a, b = int(p[0]), int(p[1]); l = math.dist(FC[a], p[2:5])+math.dist(FC[b], p[2:5])+(0 if p[7].endswith('OPEN') else 6)
    if l < D[a][b]: D[a][b] = D[b][a] = l; NX[a][b] = NX[b][a] = k
for k in range(N):
    for i in range(N):
        for j in range(N):
            if D[i][k]+D[k][j] < D[i][j]: D[i][j] = D[i][k]+D[k][j]; NX[i][j] = NX[i][k]
def cell(x, z): return int((x-X0)//.5), int((z-Z0)//.5)
def free(x, z): i, j = cell(x, z); return 0 <= i < W and 0 <= j < H and G[j][i]
def clear(a, b): n = max(1, math.ceil(math.dist(a, b)/.3)); return all(free(a[0]+(b[0]-a[0])*k/n, a[1]+(b[1]-a[1])*k/n) for k in range(1, n+1))
CARS = [i for i in range(N) if A[i][0].startswith('car')]
def area(x, z, prev):
    for i, a in enumerate(A):
        if i in CARS: continue
        if a[1] <= x <= a[3] and a[2] <= z <= a[4]: return i
    return prev
def way(p, a, goal, ga, lane):
    if a == ga: return goal
    q = P[NX[a][ga]]; ax = 0 if q[5] in (90, 270) else 1; pos = (q[2], q[4]); tr = -1 if C[a][ax] > pos[ax] else 1; al = abs(p[ax]-pos[ax]); la = p[1-ax]-pos[1-ax]; hf = q[6]/2-.35; r = list(pos)
    if al < 1.4 and abs(la) <= hf: r[ax] = pos[ax]+tr*1.5; r[1-ax] = p[1-ax]
    else: r[ax] = pos[ax]-tr*.9; r[1-ax] = pos[1-ax]+lane*hf*.9
    return tuple(r)
def step(p, g, a):
    s0, t = cell(*p), cell(*g)
    if s0 == t: return g
    b = [math.floor((A[a][1]-X0)/.5), math.ceil((A[a][3]-X0)/.5)-1, math.floor((A[a][2]-Z0)/.5), math.ceil((A[a][4]-Z0)/.5)-1]; fr = {s0: None}; Q = [s0]; best = s0; bd = 1e9
    for c in Q:
        d = (c[0]-t[0])**2+(c[1]-t[1])**2
        if d < bd: bd = d; best = c
        if d == 0: break
        for di, dj in ((1, 0), (-1, 0), (0, 1), (0, -1), (1, 1), (-1, 1), (1, -1), (-1, -1)):
            n = (c[0]+di, c[1]+dj)
            if not (b[0] <= n[0] <= b[1] and b[2] <= n[1] <= b[3] and 0 <= n[0] < W and 0 <= n[1] < H) or n in fr or not G[n[1]][n[0]]: continue
            if di and dj and not (G[c[1]][n[0]] and G[n[1]][c[0]]): continue
            fr[n] = c; Q.append(n)
    if best == s0: return g
    pos = lambda c: (X0+(c[0]+.5)*.5, Z0+(c[1]+.5)*.5); c = best
    while fr[c] and fr[c] != s0 and not clear(p, pos(c)): c = fr[c]
    return pos(c)
def keep(p, a):                     # DFB_Instance.KeepInside, all doors open
    q = A[a]; mx, mz = min(.5, (q[3]-q[1])/2-.1), min(.5, (q[4]-q[2])/2-.1)
    if q[1]+mx <= p[0] <= q[3]-mx and q[2]+mz <= p[1] <= q[4]-mz: return p, a
    for d in P:
        if a not in (int(d[0]), int(d[1])) or int(d[0]) in CARS or int(d[1]) in CARS: continue
        ax = 0 if d[5] in (90, 270) else 1; pos = (d[2], d[4]); h = d[6]/2; o = int(d[1]) if a == int(d[0]) else int(d[0])
        if abs(p[1-ax]-pos[1-ax]) > h: continue
        past = p[ax]-pos[ax]; past = -past if C[a][ax] > pos[ax] else past
        if past < -.75 or past > .75 and not (A[o][1] <= p[0] <= A[o][3] and A[o][2] <= p[1] <= A[o][4]): continue
        r = list(p); r[1-ax] = min(max(p[1-ax], pos[1-ax]-h+.25), pos[1-ax]+h-.25); return tuple(r), o if past > 0 else a
    return (min(max(p[0], q[1]+mx), q[3]-mx), min(max(p[1], q[2]+mz), q[4]-mz)), a
def in_wall(p): return not any(q[1]+.25 <= p[0] <= q[3]-.25 and q[2]+.25 <= p[1] <= q[4]-.25 for i, q in enumerate(A) if i not in CARS) and not any(abs(p[0 if d[5] in (90, 270) else 1]-(d[2] if d[5] in (90, 270) else d[4])) <= .8 and abs(p[1 if d[5] in (90, 270) else 0]-(d[4] if d[5] in (90, 270) else d[2])) <= d[6]/2 for d in P)
walls = held = 0
R = random.Random(int(sys.argv[1]) if len(sys.argv) > 1 else 1); rooms = [i for i in range(N) if i not in CARS]
def spot(a):
    while True:
        x, z = R.uniform(A[a][1]+.8, A[a][3]-.8), R.uniform(A[a][2]+.8, A[a][4]-.8)
        if free(x, z): return x, z
bad = []; falls = []; runs = 0; blocked = 0; total = 0
for a in rooms:
    for ga in R.sample([r for r in rooms if D[a][r] < INF], 6):      # not to where only the tram goes
        p = spot(a); g = spot(ga); cur = a; lane = R.uniform(-1, 1); st = None; tm = 0; T = 0; runs += 1; home = a
        while T < 400:
            T += .1; tm -= .1; cur = area(*p, cur); y = fy(cur, *p)
            if T > .15 and cur != was[0] and abs(y-was[1]) > .6: falls.append((A[was[0]][0], A[cur][0], round(was[1], 1), round(y, 1)))
            was = cur, y; aim = way(p, cur, g, ga, lane)
            if cur == ga and math.dist(p, g) < .8: break
            if math.dist(p, aim) >= 1.6:
                if tm > 0 and (not st or math.dist(p, st) > .45): aim = st or aim
                elif clear(p, aim): st = None; tm = .4
                else: st = step(p, aim, cur); tm = .9; aim = st
            d = math.dist(p, aim) or 1; v = min(.3, d); n = (p[0]+(aim[0]-p[0])/d*v, p[1]+(aim[1]-p[1])/d*v); total += 1
            if not free(*n): blocked += 1
            if R.random() < .06: n = (n[0]+R.uniform(-.7, .7), n[1]+R.uniform(-.7, .7))      # shoved, as in the game
            p, home = keep(n, home); held += p != n; walls += in_wall(p)
        else: bad.append((A[a][0], A[ga][0], 'stuck in', A[cur][0], tuple(round(v, 1) for v in p)))
print(runs, 'walks,', len(bad), 'did not arrive;', '%.2f%% of the steps brush an obstacle' % (100*blocked/total)); print(held, 'times held back by a wall,', walls, 'steps inside a wall'); print('walked over a drop:', falls[:9] or 'never'); print(*bad[:25], sep='\n')
sys.exit(bool(bad or falls or walls))
