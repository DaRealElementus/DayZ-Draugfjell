"""Sculpts a creature out of blended volumes: every part is a list of ellipsoids and cones that melt into each other, turned into
a smooth mesh, unwrapped, and painted. Colour, normals and gloss are baked from the volumes themselves into one texture a creature."""
import math
import numpy as np

SKIN, MEAT, BONE, BOIL, EYE, DARK, CLOTH = range(7); NM = 7
F = np.float32
A = lambda *v: np.array(v, F)


def unit(v): return v/(np.linalg.norm(v, axis=-1, keepdims=True)+1e-9)


class Prim:
    def __init__(s, kind, mat, k, cut=False, fib=None): s.kind, s.mat, s.k, s.cut, s.fib = kind, mat, k, cut, fib


def E(c, r, mat=SKIN, k=.06, to=None, cut=False):
    """ellipsoid; `to` = direction of its Y axis"""
    p = Prim('e', mat, k, cut); p.c = A(*c); p.r = A(*(r if isinstance(r, tuple) else (r, r, r))); y = unit(A(*(to or (0, 1, 0)))); h = A(0, 0, 1) if abs(y[2]) < .9 else A(1, 0, 0)
    x = unit(np.cross(y, h)); p.B = np.stack([x, y, np.cross(x, y)]); p.fib = y; p.R = float(p.r.max()); return p


def M(a, b, r, mat=SKIN, k=.025, flat=1., fat=1.12):
    """a muscle from a to b"""
    a, b = A(*a), A(*b); d = b-a; L = float(np.linalg.norm(d)); return E(tuple((a+b)/2), (r, L/2*fat, r*flat), mat, k, tuple(d))


def C(a, b, ra, rb, mat=SKIN, k=.04, cut=False):
    p = Prim('c', mat, k, cut); p.a, p.b, p.ra, p.rb = A(*a), A(*b), ra, rb; p.c = (p.a+p.b)/2; p.R = float(np.linalg.norm(p.b-p.a))/2+max(ra, rb); p.fib = unit(p.b-p.a); return p


def chain(P, r0, r1, mat=SKIN, k=.03):
    n = len(P)-1; q = lambda i: r0+(r1-r0)*i/n; return [C(P[i], P[i+1], q(i), q(i+1), mat, k if i == 0 else .012) for i in range(n)]


def bend(a, b, c, n=7): a, b, c = A(*a), A(*b), A(*c); return [tuple((1-t)**2*a+2*t*(1-t)*b+t*t*c) for t in np.linspace(0, 1, n)]


def dist(p, P):
    if p.kind == 'e':
        q = (P-p.c)@p.B.T; k0 = np.sqrt(((q/p.r)**2).sum(1)); k1 = np.sqrt(((q/p.r**2)**2).sum(1)); return np.where(k0 < 1e-4, -p.r.min(), k0*(k0-1)/(k1+1e-9))
    d = p.b-p.a; w = P-p.a; t = np.clip(w@d/(d@d), 0, 1); return np.sqrt(((w-t[:, None]*d)**2).sum(1))-(p.ra+(p.rb-p.ra)*t)


def field(prims, P, full=False):
    """signed distance; with `full` also the share of every material and the nearest volume"""
    n = len(P); D = np.full(n, 9., F)
    if full: W = np.zeros((n, NM), F); near = np.zeros(n, np.int32); best = np.full(n, 9., F)
    for i, p in enumerate(prims):
        d = dist(p, P).astype(F); k = p.k
        if p.cut:
            h = np.maximum(k-np.abs(D+d), 0)/k; N = np.maximum(D, -d)+h*h*k*.25
            if full: t = np.clip(.5+.5*(-d-D)/k, 0, 1)[:, None]; W = W*(1-t); W[:, p.mat] += t[:, 0]
            D = N; continue
        h = np.maximum(k-np.abs(D-d), 0)/k
        if full:
            t = np.clip(.5+.5*(D-d)/min(k, .012), 0, 1)[:, None]; W = W*(1-t); W[:, p.mat] += t[:, 0]; b = d < best; near[b] = i; best[b] = d[b]
        D = np.minimum(D, d)-h*h*k*.25
    return (D, W, near) if full else D


def cells(P, size=.12):
    q = np.floor(P/size).astype(np.int64); key = (q[:, 0]+500)*1000003+(q[:, 1]+500)*1009+q[:, 2]+500; o = np.argsort(key, kind='stable'); s = np.flatnonzero(np.diff(key[o]))+1; return np.split(o, s)


def near_prims(prims, Q, extra):
    c = (Q.min(0)+Q.max(0))/2; R = float(np.linalg.norm(Q-c, axis=1).max())+extra; return [i for i, p in enumerate(prims) if np.linalg.norm(p.c-c)-p.R < R+p.k+.02]


def grid(prims, h):
    lo = np.min([p.c-p.R for p in prims if not p.cut], 0)-2*h; hi = np.max([p.c+p.R for p in prims if not p.cut], 0)+2*h; B = 8
    n = (np.ceil((hi-lo)/h/B).astype(int)+1)*B; V = np.full(tuple(n), 1., F); ax = [np.arange(B)*h]*3; O = np.stack(np.meshgrid(*ax, indexing='ij'), -1).reshape(-1, 3).astype(F)
    for i in range(0, n[0], B):
        for j in range(0, n[1], B):
            for k in range(0, n[2], B):
                P = O+(lo+np.array((i, j, k))*h).astype(F); ids = near_prims(prims, P, .05)
                if not any(not prims[q].cut for q in ids): continue
                V[i:i+B, j:j+B, k:k+B] = field([prims[q] for q in ids], P).reshape(B, B, B)
    return V, lo


def grad(prims, P, e=.004):
    d = field(prims, P); g = np.stack([field(prims, P+A(*[e*(a == b) for b in range(3)]))-d for a in range(3)], 1)/e; return d, g


def settle(prims, P, steps=2, lim=.03):
    out = P.copy(); N = np.zeros_like(P)
    for o in cells(P, .2):
        ids = near_prims(prims, P[o], .06); pr = [prims[i] for i in ids]; Q = P[o]
        for _ in range(steps): d, g = grad(pr, Q); Q = Q-np.clip(d, -lim, lim)[:, None]*g/((g*g).sum(1, keepdims=True)+.05)
        out[o] = Q; N[o] = unit(grad(pr, Q)[1])
    return out, N


def mesh(prims, h):
    """surface nets"""
    V, lo = grid(prims, h); S = V < 0; n = V.shape; acc = np.zeros(tuple(x-1 for x in n)+(3,), F); cnt = np.zeros(tuple(x-1 for x in n), F); r = lambda a, b: slice(a, None if b == 0 else b)
    c8 = [(a, b, c) for a in (0, 1) for b in (0, 1) for c in (0, 1)]; at = lambda X, q: X[tuple(r(q[i], q[i]-1) for i in range(3))]
    for p in c8:
        for ax in range(3):
            if p[ax]: continue
            q = tuple(p[i]+(i == ax) for i in range(3)); v0, v1 = at(V, p), at(V, q); m = at(S, p) != at(S, q); t = np.where(m, v0/np.where(m, v0-v1, 1), 0)
            for i in range(3): acc[..., i] += m*(p[i]+(t if i == ax else 0))
            cnt += m
    act = cnt > 0; idx = np.full(act.shape, -1, np.int64); idx[act] = np.arange(act.sum()); pos = np.argwhere(act); P = ((pos+acc[act]/cnt[act][:, None])*h+lo).astype(F); Q = []
    for ax in range(3):
        u, v = (ax+1) % 3, (ax+2) % 3; a = [slice(None)]*3; b = [slice(None)]*3; a[ax] = slice(0, -1); b[ax] = slice(1, None); m = S[tuple(a)] != S[tuple(b)]
        e = np.argwhere(m); e = e[(e[:, u] > 0) & (e[:, v] > 0)]; ins = S[tuple(a)][tuple(e.T)]
        def g(du, dv): q = e.copy(); q[:, u] -= du; q[:, v] -= dv; return idx[tuple(q.T)]
        f = np.stack([g(1, 1), g(0, 1), g(0, 0), g(1, 0)], 1); f[~ins] = f[~ins][:, ::-1]; Q.append(f)
    Q = np.concatenate(Q); Q = Q[(Q >= 0).all(1)]; P, N = settle(prims, P, 2, h*.6)
    # what floats loose inside or is a speck goes
    return P, N, Q


AX = [(np.array(n, F)) for n in ((1, 0, 0), (-1, 0, 0), (0, 1, 0), (0, -1, 0), (0, 0, 1), (0, 0, -1))]
UP = [A(0, 1, 0), A(0, 1, 0), A(0, 0, -1), A(0, 0, 1), A(0, 1, 0), A(0, 1, 0)]


def charts(P, N, Q):
    """groups of faces that look the same way: [(face numbers, T, B)] with T and B the directions of u and v in space"""
    n = unit(np.cross(P[Q[:, 2]]-P[Q[:, 0]], P[Q[:, 3]]-P[Q[:, 1]])); mean = unit(N[Q].mean(1)); n = n*np.sign((n*mean).sum(1, keepdims=True)+1e-9)
    e = np.concatenate([np.sort(Q[:, [i, (i+1) % 4]], 1) for i in range(4)]); f = np.tile(np.arange(len(Q)), 4); key = e[:, 0]*len(P)+e[:, 1]; o = np.argsort(key, kind='stable'); same = key[o][1:] == key[o][:-1]; a, b = f[o][:-1][same], f[o][1:][same]
    sc = np.stack([n@x for x in AX], 1); lab = sc.argmax(1)
    for _ in range(12):         # tidy the borders
        v = sc*2.2; np.add.at(v, (a, lab[b]), .35); np.add.at(v, (b, lab[a]), .35); v[sc < .25] = -9; lab = v.argmax(1)
    comp = np.arange(len(Q))
    while True:
        m = lab[a] == lab[b]; c2 = comp.copy(); lo = np.minimum(comp[a[m]], comp[b[m]]); np.minimum.at(c2, a[m], lo); np.minimum.at(c2, b[m], lo); c2 = c2[c2]
        if (c2 == comp).all(): break
        comp = c2
    out = []; o = np.argsort(comp, kind='stable'); mid = P[Q].mean(1); h = float(np.median(np.linalg.norm(P[Q[:, 0]]-P[Q[:, 1]], axis=1))); nb = [[] for _ in Q]
    for i, j in zip(a[lab[a] == lab[b]].tolist(), b[lab[a] == lab[b]].tolist()): nb[i].append(j); nb[j].append(i)
    todo = []
    for g in np.split(o, np.flatnonzero(np.diff(comp[o]))+1):       # no two layers on top of each other in one chart
        l = lab[g[0]]; q = np.stack([mid[g]@np.cross(UP[l], -AX[l]), mid[g]@UP[l]], 1)/h; cell = {f: (int(round(x)), int(round(y))) for f, (x, y) in zip(g.tolist(), q)}; deep = dict(zip(g.tolist(), (mid[g]@AX[l]).tolist())); left = set(g.tolist())
        while left:
            s0 = min(left); seen = {}; stack = [s0]; got = []; left.discard(s0)
            while stack:
                f = stack.pop(); c = cell[f]; d = deep[f]
                if any(abs(seen.get((c[0]+x, c[1]+y), d)-d) > 2.6*h*(1+abs(x)+abs(y)) for x in (-1, 0, 1) for y in (-1, 0, 1)): left.add(f); nb[f] = [k for k in nb[f] if k in left]; continue
                seen[c] = d; got.append(f)
                for k in nb[f]:
                    if k in left: left.discard(k); stack.append(k)
            if got: todo.append(np.array(got))
            else: todo.append(np.array([s0])); left.discard(s0)
    for g in todo: l = lab[g[0]]; B = -UP[l]; T = np.cross(UP[l], -AX[l]); out.append((g, T.astype(F), B.astype(F)))
    return out


def pack(sizes, n, pad):
    """biggest scale at which all rectangles (metres) fit on shelves in an n x n picture"""
    order = sorted(range(len(sizes)), key=lambda i: -sizes[i][1])
    def fit(s):
        x = y = sh = 0; at = [None]*len(sizes)
        for i in order:
            w, h = math.ceil(sizes[i][0]*s)+2*pad, math.ceil(sizes[i][1]*s)+2*pad
            if x+w > n: x = 0; y += sh; sh = 0
            if w > n or y+h > n: return None
            at[i] = (x+pad, y+pad); x += w; sh = max(sh, h)
        return at
    lo, hi = 10., 4000.
    for _ in range(26):
        m = (lo+hi)/2
        if fit(m): lo = m
        else: hi = m
    return lo, fit(lo)


# ---- noise in space
def _hash(i, j, k): h = (i*374761393+j*668265263+k*2147483647) & 0xffffffff; h = ((h ^ (h >> 13))*1274126177) & 0xffffffff; return ((h ^ (h >> 16)) & 0xffff).astype(F)/65535
def noise(P):
    f = np.floor(P); q = (P-f).astype(F); i = f.astype(np.int64)+4096; w = q*q*(3-2*q); r = 0
    for a in (0, 1):
        for b in (0, 1):
            for c in (0, 1): r = r+(w[:, 0] if a else 1-w[:, 0])*(w[:, 1] if b else 1-w[:, 1])*(w[:, 2] if c else 1-w[:, 2])*_hash(i[:, 0]+a, i[:, 1]+b, i[:, 2]+c)
    return r
def fbm(P, o=3): return sum(noise(P*2**i+17.3*i)*.5**i for i in range(o))/(2-.5**(o-1))
def ridge(P, o=2): return sum((1-np.abs(2*noise(P*2**i+9.1*i)-1))*.5**i for i in range(o))/(2-.5**(o-1))
def ss(x, a, b): t = np.clip((x-a)/(b-a), 0, 1); return t*t*(3-2*t)


def relief(P, W, fib):
    """fine height in metres, finer than the mesh: fibres in the meat, wrinkles and veins in the skin, grain in the bone"""
    ax = (P*fib).sum(1, keepdims=True)*fib; q = P-ax
    meat = ridge(q/.021+ax/.19, 2)*.0055+ridge(q/.0085+ax/.09+5, 1)*.002+fbm(P/.05, 2)*.004
    vein = ss(ridge(P/.105+fbm(P/.16, 2)[:, None]*1.6, 1), .9, .985)
    skin = fbm(P/.045, 3)*.0055-ss(ridge(q/.03+ax/.1+40, 1), .86, 1)*.0028+vein*.0042+noise(P/.006)*.0007
    bone = -ridge(q/.012+ax/.16, 2)*.0022; boil = vein*.0012+fbm(P/.05, 1)*.002; cloth = ridge(q/.055+ax/.2+7, 2)*.009+noise(P/.003)*.0004
    return W[:, SKIN]*skin+W[:, MEAT]*meat+W[:, BONE]*bone+W[:, BOIL]*boil+W[:, DARK]*meat+W[:, CLOTH]*cloth, vein


def raster(uv, vals, n, out, mask):
    """uv in pixels, triangles (m,3,2); vals (m,3,c)"""
    for t in range(len(uv)):
        a, b, c = uv[t]; x0, x1 = int(max(0, math.floor(min(a[0], b[0], c[0])-.5))), int(min(n-1, math.ceil(max(a[0], b[0], c[0])))); y0, y1 = int(max(0, math.floor(min(a[1], b[1], c[1])-.5))), int(min(n-1, math.ceil(max(a[1], b[1], c[1]))))
        D = (b[1]-c[1])*(a[0]-c[0])+(c[0]-b[0])*(a[1]-c[1])
        if abs(D) < 1e-6: continue
        X = np.arange(x0, x1+1)[None]+.5; Y = np.arange(y0, y1+1)[:, None]+.5; w0 = ((b[1]-c[1])*(X-c[0])+(c[0]-b[0])*(Y-c[1]))/D; w1 = ((c[1]-a[1])*(X-c[0])+(a[0]-c[0])*(Y-c[1]))/D; w2 = 1-w0-w1
        m = (w0 >= -.02) & (w1 >= -.02) & (w2 >= -.02)
        if m.any(): v = vals[t]; out[y0:y1+1, x0:x1+1][m] = np.stack([w0[m], w1[m], w2[m]], 1)@v; mask[y0:y1+1, x0:x1+1] |= m


def paint(prims, P, look):
    """colour, normal, wet for points on the surface"""
    n = len(P); col = np.zeros((n, 3), F); nor = np.zeros((n, 3), F); wet = np.zeros(n, F)
    for o in cells(P, .12):
        ids = near_prims(prims, P[o], .16); pr = [prims[i] for i in ids]; Q = P[o]; D, W, near = field(pr, Q, True); W = W/(W.sum(1, keepdims=True)+1e-6)
        if look.over: W = look.over(Q, W)
        fib = np.stack([p.fib for p in pr])[near].astype(F); _, g = grad(pr, Q, .003); N = unit(g); h, vein = relief(Q, W, fib); e = .0016
        dh = np.stack([relief(Q+A(*[e*(a == b) for b in range(3)]), W, fib)[0]-h for a in range(3)], 1)/e; dh = dh-(dh*N).sum(1, keepdims=True)*N; nor[o] = unit(N-dh*1.15)
        ao = np.ones(len(o), F)
        for d, w in ((.012, .35), (.035, .4), (.09, .45)): ao *= 1-w*(1-np.clip(field(pr, Q+N*d)/d, 0, 1))
        c, s = look.colour(Q, W, h, vein, ao, near, pr); col[o] = c; wet[o] = s
    return col, nor, wet


def bake(job):
    """one part: returns pixel positions and what goes there"""
    prims, P, N, faces, scale, n, look = job; pos = np.zeros((n, n, 3), F); mask = np.zeros((n, n), bool); tb = np.zeros((n, n), np.int16)
    for ci, (Q, uv) in enumerate(faces):
        T = np.concatenate([Q[:, [0, 1, 2]], Q[:, [0, 2, 3]]]); U = np.concatenate([uv[:, [0, 1, 2]], uv[:, [0, 2, 3]]]); m0 = np.zeros_like(mask); raster(U, P[T], n, pos, m0); tb[m0] = ci; mask |= m0
    y, x = np.nonzero(mask); S, _ = settle(prims, pos[y, x], 1, .012); return y, x, tb[y, x], paint(prims, S, look)
