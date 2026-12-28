"""Building kit: materials, bevelled boxes, room shells and furniture. Everything is metres, Y up."""
import math, random
import layout as L
from textures import SCALE
from p3d import Model, PEN_METAL, PEN_CONCRETE, norm, cross, sub
W, D = L.WALL, 'DFB\\data\\'
PW = r'dz\data\data\penetration\wood_plank.rvmat'
def tx(n): return (D+'dfb_%s_co.paa' % n, D+'dfb_%s.rvmat' % n)
def key(t): return t[0].split('dfb_')[-1].rsplit('_', 1)[0]
GLASS = ('#(argb,8,8,3)color(0.42,0.52,0.48,0.22,ca)', D+'dfb_glass.rvmat')
POND = ('#(argb,8,8,3)color(0.04,0.13,0.14,0.6,ca)', D+'dfb_glass.rvmat')
DEC = (D+'dfb_decals_ca.paa', D+'dfb_decals.rvmat')


# ---------------------------------------------------------------- primitives
def box(m, a, b, t, bev=.012, scale=None, sels=(), hull=False, pen=PEN_METAL, uv=None):
    """box with worn (bevelled) edges; t = material name. uv=(u0,v0,u1,v1) maps the +Z face once."""
    lo = [min(a[i], b[i]) for i in range(3)]; hi = [max(a[i], b[i]) for i in range(3)]
    s = scale or SCALE.get(t, 1); T = tx(t); e = min([bev]+[(hi[i]-lo[i])*.3 for i in range(3)])
    grain = t.startswith('wood') and hi[1]-lo[1] > 1.5*max(hi[0]-lo[0], hi[2]-lo[2])      # posts: grain runs up
    for ax in range(3):
        u, v = [(2, 1), (0, 2), (0, 1)][ax]
        for sg in (-1, 1):
            c = hi[ax] if sg > 0 else lo[ax]; q = []
            for du, dv in ((0, 0), (1, 0), (1, 1), (0, 1)):
                p = [0, 0, 0]; p[ax] = c; p[u] = hi[u]-e if du else lo[u]+e; p[v] = hi[v]-e if dv else lo[v]+e; q.append(tuple(p))
            n = [0, 0, 0]; n[ax] = sg
            w = [(p[u]/s, -p[v]/s) for p in q]
            if grain: w = [(b_, a_) for a_, b_ in w]
            if uv and ax == 2 and sg > 0: w = [(uv[2], uv[3]), (uv[0], uv[3]), (uv[0], uv[1]), (uv[2], uv[1])]
            m.v.face(q, tuple(n), *T, w, sels)
            if e > .004 and ax < 2:                        # chamfers along the two other edge families
                for o in range(ax+1, 3):
                    r = 3-ax-o
                    for so in (-1, 1):
                        co = hi[o] if so > 0 else lo[o]; q = []
                        for (ca, cb), rr in (((c, co-so*e), 0), ((c, co-so*e), 1), ((c-sg*e, co), 1), ((c-sg*e, co), 0)):
                            p = [0, 0, 0]; p[ax] = ca; p[o] = cb; p[r] = hi[r]-e if rr else lo[r]+e; q.append(tuple(p))
                        n = [0, 0, 0]; n[ax] = sg; n[o] = so; nn = norm(tuple(n))
                        m.v.face(q, nn, *T, [(-p[1]/s, w_) if grain else (w_, -p[1]/s) for p in q for w_ in [(p[0]-(sg*so if o == 2 else -1)*p[2])/s]], sels)
    if hull: m.hull(tuple(lo), tuple(hi), pen, sels)


def cyl(m, c, r, h, ax, t, n=12, r2=None, sels=(), scale=None):
    k = len(m.v.faces); m.v.cyl(c, r, h, ax, *tx(t), n=n, r2=r2, sels=sels); s = scale or SCALE.get(t, 1)
    for i in range(k, len(m.v.faces)):                     # metric UVs
        ix, a, b, u2 = m.v.faces[i]; m.v.faces[i] = ([(p, q, v/s, u*2*math.pi*r/3/s) if t.startswith('wood') else (p, q, u*2*math.pi*r/3/s, v/s) for p, q, u, v in ix], a, b, u2)


def tube(m, pts, r, t, n=6, sag=0):
    """pipe or cable through a list of points"""
    if sag:
        a, b = pts; pts = [tuple(a[i]+(b[i]-a[i])*k/8-(sag*4*(k/8)*(1-k/8) if i == 1 else 0) for i in range(3)) for k in range(9)]
    s = SCALE.get(t, 1); T = tx(t); rings = []; d0 = 0
    for i, p in enumerate(pts):
        a, b = pts[max(0, i-1)], pts[min(len(pts)-1, i+1)]; d = norm(sub(b, a)); up = (0, 1, 0) if abs(d[1]) < .9 else (1, 0, 0); x = norm(cross(d, up)); y = cross(x, d)
        if i: d0 += math.dist(pts[i-1], p)
        rings.append([(tuple(p[j]+r*(math.cos(k*2*math.pi/n)*x[j]+math.sin(k*2*math.pi/n)*y[j]) for j in range(3)), tuple(math.cos(k*2*math.pi/n)*x[j]+math.sin(k*2*math.pi/n)*y[j] for j in range(3)), (k/n*.5, d0/s)) for k in range(n+1)])
    for A, B in zip(rings, rings[1:]):
        for k in range(n):
            q = [A[k], A[k+1], B[k+1], B[k]]; m.v.face([w[0] for w in q], norm(tuple(sum(w[1][j] for w in q) for j in range(3))), *T, [w[2][::-1] if t.startswith('wood') else w[2] for w in q], (), [w[1] for w in q])


def quad(m, pts, out, t, uv=None, sels=()):
    s = SCALE.get(t, 1) if isinstance(t, str) else 1; T = tx(t) if isinstance(t, str) else t
    m.v.face(list(pts), out, *T, uv or [(p[0]/s+p[1]*.0, (p[2] if abs(out[1]) > .5 else -p[1])/s) for p in pts], sels)


def cloth(m, x0, x1, y1, y0, z, t, seed=0, fold=.05):
    """hanging fabric, visible from both sides"""
    n = max(4, int((x1-x0)/.12)); s = SCALE[t]
    P = [(x0+(x1-x0)*i/n, z+math.sin(i*2.1+seed)*fold) for i in range(n+1)]
    for (a, za), (b, zb) in zip(P, P[1:]):
        for sg in (1, -1):
            nr = norm((-(zb-za)*sg, 0, (b-a)*sg)); e = .003*sg
            m.v.face([(a, y0+math.sin(a*9+seed)*.03, za*1.0+e), (b, y0+math.sin(b*9+seed)*.03, zb+e), (b, y1, z+(zb-z)*.4+e), (a, y1, z+(za-z)*.4+e)], nr, *tx(t), [(a/s, -y0/s), (b/s, -y0/s), (b/s, -y1/s), (a/s, -y1/s)])


def decal(m, c, n, size, cell, rot=0.0):
    """alpha decal; cell 0 blood, 1 water stain, 2 soot, 3 writing"""
    cu, cv = (cell % 2)*.5, (cell//2)*.5; n = norm(n); up = (0, 1, 0) if abs(n[1]) < .9 else (math.sin(rot), 0, math.cos(rot)); x = norm(cross(n, up)); y = cross(x, n); q = []   # x = the reader's right hand in left-handed game space
    for a, b in ((-.5, -.5), (.5, -.5), (.5, .5), (-.5, .5)): q.append(tuple(c[i]+x[i]*a*size+y[i]*b*size+n[i]*.008 for i in range(3)))
    m.v.face(q, n, *DEC, [(cu+.004, cv+.496), (cu+.496, cv+.496), (cu+.496, cv+.004), (cu+.004, cv+.004)])


def rot(p, yaw):
    a = math.radians(yaw); c, s = math.cos(a), math.sin(a)
    return (p[0]*c+p[2]*s, p[1], -p[0]*s+p[2]*c)


def merge(dst, src, off, yaw):
    for k in 'vgwfmr':
        a, b = getattr(dst, k), getattr(src, k); np_, nn, nf = len(a.pts), len(a.nor), len(a.faces)
        for p in b.pts:
            q = rot(p, yaw); a.pts.append((q[0]+off[0], q[1]+off[1], q[2]+off[2]))
        a.nor += [rot(n, yaw) for n in b.nor]
        a.faces += [([(i[0]+np_, i[1]+nn, i[2], i[3]) for i in ix], t, m, u) for ix, t, m, u in b.faces]
        for s, (ps, fs) in b.sel.items():
            if s.startswith('Component'): s = 'Component%02d' % (int(s[9:])+a.ncomp)
            t = a.sel.setdefault(s, (set(), set())); t[0].update(i+np_ for i in ps); t[1].update(i+nf for i in fs)
        a.ncomp += b.ncomp


# ---------------------------------------------------------------- rough rock
def bump(x, y, z):
    return (.5+.5*math.sin(x*1.13+math.sin(z*.9)*1.7+y*.6))*.34+(.5+.5*math.sin(z*1.31+x*.7+math.sin(y*1.7)*1.3))*.34+(.5+.5*math.sin(x*3.1+z*2.7+y*3.3))*.2+(.5+.5*math.sin(x*6.7-z*5.9+y*7.1))*.12


def rough(m, o, eu, ev, nu, nv, n, depth, t, world, mask=lambda p: 1.0):
    """displaced sheet: o + i/nu*eu + j/nv*ev, pushed along n"""
    s = SCALE[t]; lu, lv = math.dist((0, 0, 0), eu), math.dist((0, 0, 0), ev); G = []
    for j in range(nv+1):
        r = []
        for i in range(nu+1):
            p = tuple(o[k]+eu[k]*i/nu+ev[k]*j/nv for k in range(3)); d = depth*bump(p[0]+world[0], p[1], p[2]+world[2])*mask(p)
            r.append(tuple(p[k]+n[k]*d for k in range(3)))
        G.append(r)
    def N(i, j):
        a, b = G[j][max(0, i-1)], G[j][min(nu, i+1)]; c, d = G[max(0, j-1)][i], G[min(nv, j+1)][i]; q = norm(cross(sub(b, a), sub(d, c)))
        return q if sum(q[k]*n[k] for k in range(3)) > 0 else tuple(-k for k in q)
    for j in range(nv):
        for i in range(nu):
            ij = [(i, j), (i+1, j), (i+1, j+1), (i, j+1)]; m.v.face([G[b][a] for a, b in ij], n, *tx(t), [(a/nu*lu/s, -b/nv*lv/s) for a, b in ij], (), [N(a, b) for a, b in ij])


# ---------------------------------------------------------------- room shells
THEMES = {   # wall panels, dado (material, height) or None, floor, ceiling, trim, pipes, ribs
    'conc': (('wall', 'wall', 'wall_b', 'wall_d', 'wall'), None, 'floor', 'ceiling', 'wall_b', 3, 1), 'home': (('plaster_w', 'plaster_w', 'plaster_r'), ('plaster_g', 1.25), 'floor', 'ceiling', 'wood_d', 2, 1),
    'cavern': (('wall', 'wall_b', 'wall_d', 'wall'), ('plaster_g', 2.6), 'floor', 'ceiling', 'steel', 2, 1), 'mil': (('wall', 'wall', 'wall_b'), ('plaster_m', 1.3), 'floor', 'ceiling', 'steel', 3, 1),
    'plant': (('wall', 'wall_c', 'wall_b', 'wall'), None, 'floor', 'ceiling', 'plate', 4, 1), 'station': (('plaster_w', 'plaster_w', 'plaster_r'), ('metro', 2.9), 'floor_t', 'ceiling', 'steel', 0, 0),
    'lab': (('tile',), None, 'tile', 'ceiling', 'steel', 3, 1), 'med': (('plaster_m',), ('tile_w', 1.7), 'floor_c', 'ceiling', 'steel', 2, 0), 'wash': (('plaster_w',), ('tile_w', 2.0), 'floor_t', 'ceiling', 'steel', 3, 0),
    'canteen': (('plaster_y', 'plaster_y', 'plaster_w'), ('plaster_g', 1.3), 'floor_c', 'ceiling', 'wood_d', 1, 1), 'school': (('plaster_y',), ('wood_p', 1.1), 'wood', 'ceiling', 'wood_d', 0, 1), 'chapel': (('plaster_w', 'plaster_r'), ('wood', 1.4), 'wood_d', 'ceiling', 'wood', 0, 1),
    'cell': (('plaster_w', 'plaster_g', 'plaster_y'), None, 'wood_d', 'ceiling', 'wood_d', 1, 0), 'farm': (('corr', 'wall', 'corr'), None, 'floor', 'ceiling', 'steel', 4, 1), 'tunnel': (('wall_d', 'wall', 'wall_c', 'wall_b'), None, 'ballast', 'ceiling', 'wall_b', 0, 0),
}


def cuts_between(lo, hi, extra):
    r = sorted({lo, hi, *[e for e in extra if lo+.05 < e < hi-.05]}); o = [r[0]]
    for v in r[1:]:
        if v-o[-1] > .02: o.append(v)
    return o


def shell(name, areas, portals, windows, cuts):
    x0, z0, x1, z1, h, room, tier = areas[name]; th = L.THEME[name]; cx, cz = (x0+x1)/2, (z0+z1)/2; m = Model(mass=20000); R = random.Random(name)
    base = L.FLOOR[name]; top = base+h; X0, X1, Z0, Z1 = x0-cx, x1-cx, z0-cz, z1-cz; fl = lambda x, z: L.floor_y(name, x+cx, z+cz); sl = L.SLOPE.get(name)
    if th == 'car': return car(m, x1-x0, z1-z0, h, name != 'car0')
    rock = th == 'rock'; pan, dado, fm, cm, trim, npipe, ribs = THEMES.get(th, THEMES['conc']) if not rock else (('rock',), None, 'soil', 'rock', 'rock', 1, 0)
    if th == 'cell': pan = (pan[sum(map(ord, name)) % 3],)
    # ---- openings per side: (lo, hi, bottom, top) along the wall
    H = {'-x': [], '+x': [], '-z': [], '+z': []}
    def add(ax, x, z, lo, hi, bot, tp): H[('-x' if abs(x-x0) < .01 else '+x') if ax == 'x' else ('-z' if abs(z-z0) < .01 else '+z')].append((lo-(cz if ax == 'x' else cx), hi-(cz if ax == 'x' else cx), bot, min(tp, top)))
    cutpairs = {(a, b) for a, b, *_ in cuts}
    for a, b, x, z, ax, w, kind in portals:
        if name not in (a, b) or (a, b) in cutpairs or kind == 'tram': continue      # tram: a cut in the platform's wall
        c = z if ax == 'x' else x; f = L.floor_y(name, x, z); rk = {L.THEME[a], L.THEME[b]} & {'rock'}
        hh = 2.3 if kind != 'open' else (2.5 if rk else 2.25)
        add(ax, x, z, c-w/2, c+w/2, f, f+hh)
    for a, b, ax, co, lo, hi, bot, tp in cuts:
        if name in (a, b): add(ax, co, co, lo, hi, bot, tp)
    for a, b, wz, wx0, wx1 in windows:
        if name in (a, b):
            add('z', 0, wz, wx0, wx1, .9, 2.2)
            if name == a:
                z = wz-cz; m.v.box((wx0-cx, .9, z-.02), (wx1-cx, 2.2, z+.02), *GLASS); m.hull((wx0-cx, .9, z-.05), (wx1-cx, 2.2, z+.05), view=False, fire=False); u = wx0-cx
                while u <= wx1-cx+.01: box(m, (u-.035, .9, z-.09), (u+.035, 2.2, z+.09), 'steel'); u += 1.5
                for y in (.86, 2.16): box(m, (wx0-cx, y, z-.12), (wx1-cx, y+.08, z+.12), 'steel')
    # ---- walls
    ao = lambda u, a, b, k: .5*min(1, min(u-a, b-u)/k)
    for side, holes in H.items():
        alongx = side[1] == 'z'; sg = 1 if side[0] == '-' else -1; edge = {'-x': X0, '+x': X1, '-z': Z0, '+z': Z1}[side]; inner = edge+sg*W
        lo, hi = (X0+W, X1-W) if alongx else (Z0+W, Z1-W); n = (0, 0, sg) if alongx else (sg, 0, 0); pt = (lambda u, y, d=0: (u, y, inner+sg*d)) if alongx else (lambda u, y, d=0: (inner+sg*d, y, u))
        def hullbox(u0, u1, y0, y1):
            if u1-u0 > 1e-3 and y1-y0 > 1e-3: m.hull((u0, y0, edge) if alongx else (edge, y0, u0), (u1, y1, inner) if alongx else (inner, y1, u1))
        cur = lo if alongx else Z0
        for a, b, bo, tp in sorted(holes):
            assert a >= cur-1e-6, ('openings overlap', name, side, a, cur)
            hullbox(cur, a, base-.3, top); hullbox(a, b, tp, top); hullbox(a, b, base-.3, bo); cur = b
        hullbox(cur, hi if alongx else Z1, base-.3, top)
        in_hole = lambda u, y: any(a < u < b and bo < y < tp for a, b, bo, tp in holes)
        if rock:
            def mask(p):
                u = p[0] if alongx else p[2]; q = 1.0
                for a, b, bo, tp in holes: q = min(q, max(0, max(a-u, u-b, p[1]-tp)-.05)/.8)
                return max(0, min(1, q))*(.55 if p[1] < base+1.9 and min(x1-x0, z1-z0) < 4 else 1)
            us = cuts_between(lo, hi, [v for a, b, *_ in holes for v in (a, b)]); ys = cuts_between(base-.1, top, [v for *_, bo, tp in holes for v in (bo, tp)])
            for ua, ub in zip(us, us[1:]):
                for ya, yb in zip(ys, ys[1:]):
                    if in_hole((ua+ub)/2, (ya+yb)/2): continue
                    e = (ub-ua, 0, 0) if alongx else (0, 0, ub-ua); rough(m, pt(ua, ya), e, (0, yb-ya, 0), max(1, round((ub-ua)/.55)), max(1, round((yb-ya)/.55)), n, .55, 'rock', (cx, 0, cz), mask)
        else:
            us = cuts_between(lo, hi, [v for a, b, *_ in holes for v in (a, b)]+[lo+1.3, hi-1.3]+[lo+k*2.6 for k in range(1, int((hi-lo)/2.6)+1)])
            ytop = base+3.9 if th == 'tunnel' and alongx else top
            ys = cuts_between(base-.05, ytop, [v for *_, bo, tp in holes for v in (bo, tp)]+[base+.7, ytop-.8]+([base+dado[1]] if dado else []))
            for ua, ub in zip(us, us[1:]):
                pm = R.choice(pan)
                for ya, yb in zip(ys, ys[1:]):
                    if in_hole((ua+ub)/2, (ya+yb)/2): continue
                    t = dado[0] if dado and (ya+yb)/2 < base+dado[1] else pm; s = SCALE[t]; c = [(ua, ya), (ub, ya), (ub, yb), (ua, yb)]; o = cx if alongx else cz
                    m.v.face([pt(*k) for k in c], n, *tx(t), [((u+o)/s, -y/s) for u, y in c], (), None, [(ao(u, lo, hi, 1.3), ao(y, base-.05, top, .8)) for u, y in c])
            if dado:       # rail on top of the dado, interrupted by openings
                seg = lo
                for a, b, bo, tp in sorted(holes)+[(hi, hi, 0, 9)]:
                    if a-seg > .1: box(m, pt(seg, base+dado[1]-.03, 0), pt(a-.02 if a < hi else a, base+dado[1]+.03, .025), trim if trim != 'wall_b' else 'steel', .008)
                    seg = b+.02
            seg = lo
            for a, b, bo, tp in sorted(holes)+[(hi, hi, 9, 9)]:      # skirting
                if a-seg > .1 and not sl and th != 'tunnel': box(m, pt(seg, base, 0), pt(a, base+.13, .03), trim, .01)
                seg = b if bo <= base+.1 else a
            for a, b, bo, tp in holes:                               # opening frame
                if b-a > 4: continue
                for u, d in ((a, 1), (b, -1)): box(m, pt(u-d*.14, bo, 0), pt(u+d*.02, tp+.02, .06 if th != 'tunnel' else .025), trim if th in ('home', 'school', 'chapel', 'cell', 'canteen') else 'steel', .012)
                box(m, pt(a-.14, tp, 0), pt(b+.14, tp+.15, .07 if th != 'tunnel' else .03), trim if th in ('home', 'school', 'chapel', 'cell', 'canteen') else 'steel', .012)
        for a, b, bo, tp in holes:                                   # the thickness of the wall
            J = 'rock' if rock else 'wall_b' if th != 'lab' else 'tile'; s = SCALE[J]
            def P(u, y, d): return (u, y, d) if alongx else (d, y, u)
            for u, o in ((a, 1), (b, -1)):
                nn = (o, 0, 0) if alongx else (0, 0, o); m.v.face([P(u, bo, edge), P(u, bo, inner), P(u, tp, inner), P(u, tp, edge)], nn, *tx(J), [(0, -bo/s), (W/s, -bo/s), (W/s, -tp/s), (0, -tp/s)])
            for y, o in ((tp, -1), (bo, 1)): m.v.face([P(a, y, edge), P(b, y, edge), P(b, y, inner), P(a, y, inner)], (0, o, 0), *tx(J if o < 0 else fm), [(a/s, 0), (b/s, 0), (b/s, W/s), (a/s, W/s)])
    # ---- floor
    fx = cuts_between(X0+W, X1-W, [X0+W+1.3, X1-W-1.3]+[X0+W+k*4 for k in range(1, 99)]+([sl[1]-cx, sl[2]-cx] if sl and sl[0] == 'x' else [])); fz = cuts_between(Z0+W, Z1-W, [Z0+W+1.3, Z1-W-1.3]+[Z0+W+k*4 for k in range(1, 99)]+([sl[1]-cz, sl[2]-cz] if sl and sl[0] == 'z' else []))
    pit = getattr(L, 'PITS', {}).get(name)
    if pit: px0, pz0, px1, pz1 = pit[0]-cx, pit[1]-cz, pit[2]-cx, pit[3]-cz; fx = cuts_between(X0+W, X1-W, [px0, px1]+[v for v in fx if min(abs(v-px0), abs(v-px1)) > .1]); fz = cuts_between(Z0+W, Z1-W, [pz0, pz1]+[v for v in fz if min(abs(v-pz0), abs(v-pz1)) > .1])
    in_pit = lambda x, z, e=0: bool(pit) and px0-e < x < px1+e and pz0-e < z < pz1+e
    s = SCALE[fm]; narrow = min(x1-x0, z1-z0) < 4; k1 = 1.3
    for xa, xb in zip(fx, fx[1:]):
        for za, zb in zip(fz, fz[1:]):
            if in_pit((xa+xb)/2, (za+zb)/2): continue
            c = [(xa, za), (xb, za), (xb, zb), (xa, zb)]; P = [(x, fl(x, z), z) for x, z in c]; nn = norm(cross(sub(P[3], P[0]), sub(P[1], P[0])))
            m.v.face(P, nn if nn[1] > 0 else tuple(-q for q in nn), *tx(fm), [((x+cx)/s, (z+cz)/s) for x, z in c], (), None, [(ao(x, X0+W, X1-W, k1), ao(z, Z0+W, Z1-W, k1)) for x, z in c])
            m.r.face(P, (0, 1, 0), r'dz\surfaces\data\roadway\%s.tga' % ('gravel_ext' if fm in ('ballast', 'soil') else 'concrete_int'), '', [(p[0], p[2]) for p in P])
    # the strip of floor inside the openings also has to be walkable
    for side, holes in H.items():
        for a, b, bo, tp in holes:
            e = {'-x': (X0, X0+W), '+x': (X1-W, X1), '-z': (Z0, Z0+W), '+z': (Z1-W, Z1)}[side]; q = [(e[0], bo, a), (e[1], bo, a), (e[1], bo, b), (e[0], bo, b)] if side[1] == 'x' else [(a, bo, e[0]), (b, bo, e[0]), (b, bo, e[1]), (a, bo, e[1])]
            m.r.face(q, (0, 1, 0), r'dz\surfaces\data\roadway\concrete_int.tga', '', [(p[0], p[2]) for p in q])
    if sl:
        ax, a, b, ya, yb = sl; o = cx if ax == 'x' else cz; e = (X0, X1) if ax == 'x' else (Z0, Z1)
        for u0, u1 in ((e[0], a-o), (a-o, b-o), (b-o, e[1])):
            q = ((u0, base-.4, Z0), (u1, 1, Z1)) if ax == 'x' else ((X0, base-.4, u0), (X1, 1, u1)); m.hull(*q, top=fl)
    elif pit:
        for q in ((X0, Z0, px0, Z1), (px1, Z0, X1, Z1), (px0, Z0, px1, pz0), (px0, pz1, px1, Z1)): m.hull((q[0], base-.3, q[1]), (q[2], base, q[3]))
        yb = base-pit[4]; m.hull((px0-.3, yb-.3, pz0-.3), (px1+.3, yb, pz1+.3))
        for q in ((px0-.3, pz0-.3, px0, pz1+.3), (px1, pz0-.3, px1+.3, pz1+.3), (px0, pz0-.3, px1, pz0), (px0, pz1, px1, pz1+.3)): m.hull((q[0], yb, q[1]), (q[2], base-.3, q[3]))
        P = [(px0, yb, pz0), (px1, yb, pz0), (px1, yb, pz1), (px0, yb, pz1)]; m.r.face(P, (0, 1, 0), r'dz\surfaces\data\roadway\concrete_int.tga', '', [(p[0], p[2]) for p in P]); s2 = SCALE['wall_d']
        n = 4; g = lambda a, b, k: a+(b-a)*k/n
        for i in range(n):
            for j in range(n):
                q = [(g(px0, px1, i+a), g(pz0, pz1, j+b)) for a, b in ((0, 0), (1, 0), (1, 1), (0, 1))]; m.v.face([(x, yb, z) for x, z in q], (0, 1, 0), *tx('wall_d'), [(x/s2, z/s2) for x, z in q], (), None, [(ao(x, px0, px1, 2), ao(z, pz0, pz1, 2)) for x, z in q])
                ya, yc = g(yb, base, j), g(yb, base, j+1); t = ('wall_d', 'wall_b', 'wall_b', 'wall')[j]; k = .5*j/n; k2 = .5*(j+1)/n
                for (u0, v0), (u1, v1), nn in (((px0, pz0), (px1, pz0), (0, 0, 1)), ((px0, pz1), (px1, pz1), (0, 0, -1)), ((px0, pz0), (px0, pz1), (1, 0, 0)), ((px1, pz0), (px1, pz1), (-1, 0, 0))):
                    A, B = (g(u0, u1, i), g(v0, v1, i)), (g(u0, u1, i+1), g(v0, v1, i+1)); m.v.face([(A[0], ya, A[1]), (B[0], ya, B[1]), (B[0], yc, B[1]), (A[0], yc, A[1])], nn, *tx(t), [((A[0]+A[1])/s2, -ya/s2), ((B[0]+B[1])/s2, -ya/s2), ((B[0]+B[1])/s2, -yc/s2), ((A[0]+A[1])/s2, -yc/s2)], (), None, [(.4, k), (.4, k), (.4, k2), (.4, k2)])
    else: m.hull((X0, base-.3, Z0), (X1, base, Z1))
    if name not in getattr(L, 'SILO', {}): m.hull((X0, top, Z0), (X1, top+.3, Z1))
    else:       # concrete silo above a hole in the ceiling
        a, b, c, d, up = L.SILO[name]; a, c, b, d = a-cx, c-cx, b-cz, d-cz; s = SCALE['wall']
        for q in ((X0, Z0, a, Z1), (c, Z0, X1, Z1), (a, Z0, c, b), (a, d, c, Z1)): m.hull((q[0], top, q[1]), (q[2], top+.3, q[3]))
        for k in range(3):
            y0, y1 = top+k*up/3, top+(k+1)*up/3; t = ('wall_b', 'wall_c', 'wall_d')[k]
            for p, q, n in (((a, b), (c, b), (0, 0, 1)), ((a, d), (c, d), (0, 0, -1)), ((a, b), (a, d), (1, 0, 0)), ((c, b), (c, d), (-1, 0, 0))):
                m.v.face([(p[0], y0, p[1]), (q[0], y0, q[1]), (q[0], y1, q[1]), (p[0], y1, p[1])], n, *tx(t), [((p[0]+p[1])/s, -y0/s), ((q[0]+q[1])/s, -y0/s), ((q[0]+q[1])/s, -y1/s), ((p[0]+p[1])/s, -y1/s)])
        for x0_, z0_, x1_, z1_ in ((a-.3, b-.3, c+.3, b), (a-.3, d, c+.3, d+.3), (a-.3, b, a, d), (c, b, c+.3, d)): box(m, (x0_, top-.35, z0_), (x1_, top+.02, z1_), 'hazard', .03)
    if name in getattr(L, 'WET', ()) and top > L.WATER+.3:         # the water table, seen from both sides; the sloping floor cuts it off
        y = L.WATER; a, b, c, d = X0+W, X1-W, Z0+W, Z1-W
        for o in (1, -1): m.v.face([(a, y, c), (b, y, c), (b, y, d), (a, y, d)], (0, o, 0), *POND, [(0, 0), (1, 0), (1, 1), (0, 1)])
    # ---- ceiling
    silo = getattr(L, 'SILO', {}).get(name)
    if silo: silo_ = (silo[0]-cx, silo[1]-cz, silo[2]-cx, silo[3]-cz); fx = cuts_between(X0+W, X1-W, fx+[silo_[0], silo_[2]]); fz = cuts_between(Z0+W, Z1-W, fz+[silo_[1], silo_[3]]); ribs = 0
    if th == 'tunnel':
        hw = (Z1-Z0)/2-W; spr, cr = base+3.9, top-.35; n = 12; s = SCALE['wall']; us = cuts_between(X0+W, X1-W, [X0+W+k*5 for k in range(1, 20)])
        arc = [(-hw*math.cos(math.pi*i/n), spr+(cr-spr)*math.sin(math.pi*i/n)) for i in range(n+1)]; nor = [norm((math.cos(math.pi*i/n)/hw, -math.sin(math.pi*i/n)/(cr-spr), 0)) for i in range(n+1)]
        for xa, xb in zip(us, us[1:]):
            t = R.choice(('wall', 'wall_b', 'wall_d', 'ceiling')); d = 0
            for i in range(n):
                (za, ya), (zb, yb) = arc[i], arc[i+1]; l = math.hypot(zb-za, yb-ya); na, nb = (0, nor[i][1], nor[i][0]), (0, nor[i+1][1], nor[i+1][0]); na, nb = (0, na[1], na[2]), (0, nb[1], nb[2])
                m.v.face([(xa, ya, za), (xb, ya, za), (xb, yb, zb), (xa, yb, zb)], norm((0, na[1]+nb[1], na[2]+nb[2])), *tx(t), [((xa+cx)/s, d/s), ((xb+cx)/s, d/s), ((xb+cx)/s, (d+l)/s), ((xa+cx)/s, (d+l)/s)], (), [na, na, nb, nb]); d += l
        for xa in us[1:-1]:                                          # ring beams
            for i in range(n):
                (za, ya), (zb, yb) = arc[i], arc[i+1]; q = .94
                for xs, o in ((xa-.2, -1), (xa+.2, 1)): m.v.face([(xs, ya, za), (xs, yb, zb), (xs, spr+(yb-spr)*q, zb*q), (xs, spr+(ya-spr)*q, za*q)], (o, 0, 0), *tx('wall_b'), [(za, -ya), (zb, -yb), (zb*q, -yb*q), (za*q, -ya*q)])
                m.v.face([(xa-.2, spr+(ya-spr)*q, za*q), (xa+.2, spr+(ya-spr)*q, za*q), (xa+.2, spr+(yb-spr)*q, zb*q), (xa-.2, spr+(yb-spr)*q, zb*q)], norm((0, -(ya+yb)/2+spr-.01, -(za+zb)/2)), *tx('wall_b'), [(0, ya), (.2, ya), (.2, yb), (0, yb)])
            for zz, o in ((hw, -1),):              # the tram passes a hand's breadth from the other wall
                if name[0] != 'x' and not any(a-.4 < xa < b+.4 for a, b, *_ in H['-z' if o > 0 else '+z']): box(m, (xa-.2, base, zz), (xa+.2, spr, zz+o*.17), 'wall_b', .03)
        # where a lone stop widens the tunnel, the two vaults do not meet: close what is left above them
        for s_, e in ((X0+W+.03, -1), (X1-W-.03, 1)):
            if any(name in (a, b) and abs(x-cx-(X0 if e < 0 else X1)) < .3 for a, b, x in L.NECK):
                for i in range(n):
                    (za, ya), (zb, yb) = arc[i], arc[i+1]; hi = max(ya, yb, spr+1.2); m.v.face([(s_, ya, za), (s_, yb, zb), (s_, hi, zb), (s_, hi, za)], (e, 0, 0), *tx('wall_b'), [(za/s, ya/s), (zb/s, yb/s), (zb/s, hi/s), (za/s, hi/s)])
        track(m, X0, X1, L.RAIL-cz, base); w0, w1, v = (83.1-cz, Z1-W, Z1-W-.1) if name[0] != 'x' else (Z0+W, 79.9-cz, Z0+W+.1); box(m, (X0+W, base-.02, w0), (X1-W, base+.05, w1), 'floor', .02); tube(m, [(X0+W, base+2.5, v), (X1-W, base+2.5, v)], .05, 'rust')
        for k in range(3): 
            for ua, ub in zip(us, us[1:]): tube(m, [(ua, base+2.1+k*.12, v), (ub, base+2.1+k*.12, v)], .018, 'steel', 5, .07+.02*k)
    elif rock:
        rough(m, (X0, top, Z0), (X1-X0, 0, 0), (0, 0, Z1-Z0), max(2, round((X1-X0)/.6)), max(2, round((Z1-Z0)/.6)), (0, -1, 0), .5 if min(x1-x0, z1-z0) < 4 else 1.5, 'rock', (cx, 0, cz))
    else:
        s = SCALE[cm]
        for xa, xb in zip(fx, fx[1:]):
            for za, zb in zip(fz, fz[1:]):
                if silo and silo_[0]-.01 < (xa+xb)/2 < silo_[2]+.01 and silo_[1]-.01 < (za+zb)/2 < silo_[3]+.01: continue
                c = [(xa, za), (xb, za), (xb, zb), (xa, zb)]; m.v.face([(x, top, z) for x, z in c], (0, -1, 0), *tx(cm), [((x+cx)/s, (z+cz)/s) for x, z in c], (), None, [(ao(x, X0+W, X1-W, k1), ao(z, Z0+W, Z1-W, k1)) for x, z in c])
        lx = X1-X0 > Z1-Z0; A, B, S0, S1 = (X0+W, X1-W, Z0+W, Z1-W) if lx else (Z0+W, Z1-W, X0+W, X1-W); at = (lambda u, y, v: (u, y, v)) if lx else (lambda u, y, v: (v, y, u)); sideL, sideR = (H['-z'], H['+z']) if lx else (H['-x'], H['+x'])
        hb = .16 if narrow else .32; pitch = 3.2 if narrow else 4.4; cnt = max(1, round((B-A)/pitch)); step = (B-A)/cnt
        if narrow:        # sloped haunches where wall meets ceiling
            for v, o in ((S0, 1), (S1, -1)):
                for k in range(cnt):
                    ua, ub = A+k*step, A+(k+1)*step; m.v.face([at(ua, top-.3, v), at(ub, top-.3, v), at(ub, top, v+o*.3), at(ua, top, v+o*.3)], norm((0, -1, o) if lx else (o, -1, 0)), *tx('wall_b'), [(ua/2.6, 0), (ub/2.6, 0), (ub/2.6, .16), (ua/2.6, .16)])
        if ribs:
            for k in range(cnt+1 if narrow else cnt):
                u = A+k*step if narrow else A+(k+.5)*step; ua, ub = max(A, u-.13), min(B, u+.13)
                box(m, at(ua, top-hb, S0), at(ub, top, S1), 'wall_b' if narrow or trim in ('wall_b', 'wood_d', 'steel') else trim, .025)
                for v, o, hs in ((S0, 1, sideL), (S1, -1, sideR)):
                    if not any(a-.35 < u < b+.35 for a, b, *_ in hs) and not sl: box(m, at(ua, base, v), at(ub, top-hb+.01, v+o*(.09 if narrow else .2)), 'wall_b', .02)
        # services: pipes with couplings, a cable bundle, a lamp conduit
        side = S1; o = -1
        for k in range(npipe):
            r = (.075, .05, .035, .11)[k]; v = side+o*(.16+k*.17); y = top-(.36 if narrow else .5)-(.02*k); t = ('rust', 'pipe', 'steel', 'corr_b')[k]
            tube(m, [at(A, y, v), at(B, y, v)], r, t, 8)
            for c in range(1, cnt+1): p = A+(c-.5)*step; tube(m, [at(p-.06, y, v), at(p+.06, y, v)], r*1.3, 'steel', 8); box(m, at(p+.18, y, v-.012), at(p+.21, top, v+.012), 'steel', .003)
        if npipe:
            for q in range(4):
                for c in range(cnt): tube(m, [at(A+c*step, top-(.3 if narrow else .4)-q*.03, S0+.08+q*.035), at(A+(c+1)*step, top-(.3 if narrow else .4)-q*.03, S0+.08+q*.035)], .013, 'steel' if q % 2 else 'rust', 4, .05+.03*q)
        if narrow and th != 'home':     # drain channel with grating
            v = S0+.16 if not sl else None
            if v is not None: a, b = at(A, base, v), at(B, base+.012, v+.26); box(m, a, b, 'plate', .004)
        if th == 'station':             # platform edge and vaulted ceiling panels
            ze = Z1-.62 if name not in L.LONELY else Z0+.34; box(m, (X0+W, -.02, ze), (X1-W, .015, ze+.28), 'yellow', .004)
            for k in range(7): u = X0+4+k*(X1-X0-8)/6; box(m, (u-.17, top-.55, Z0+W), (u+.17, top, Z1-W), 'steel', .03)
    # ---- ramps: tread strips and a handrail that follows the floor
    if sl and not rock and th != 'tunnel':
        lx = sl[0] == 'x'; o = cx if lx else cz; u0, u1 = sl[1]-o, sl[2]-o; S0, S1 = (Z0+W, Z1-W) if lx else (X0+W, X1-W); g = (lambda u: fl(u, 0)) if lx else (lambda u: fl(0, u)); at = (lambda u, y, v: (u, y, v)) if lx else (lambda u, y, v: (v, y, u))
        n = int((u1-u0)/.6)
        for k in range(n+1): u = u0+(u1-u0)*k/max(1, n); box(m, at(u-.03, g(u)-.03, S0+.3), at(u+.03, g(u)+.014, S1-.3), 'yellow' if k in (0, n) else 'plate', .004)
        for v, d, hs in ((S0, 1, H['-z' if lx else '-x']), (S1, -1, H['+z' if lx else '+x'])):
            p = u0
            for ha, hb, *_ in sorted(hs)+[(u1, u1)]:
                q = min(ha-.25, u1) if ha < u1 else u1
                if q-p > .8:
                    tube(m, [at(p, g(p)+.95, v+d*.07), at(q, g(q)+.95, v+d*.07)], .024, 'steel', 8); c = max(1, round((q-p)/1.8))
                    for k in range(c): u = p+(k+.5)*(q-p)/c; tube(m, [at(u, g(u)+.95, v+d*.07), at(u, g(u)+.9, v)], .012, 'steel', 5)
                p = max(p, hb+.25)
    # ---- wear: stains, blood, writing
    if th != 'car':
        area_ = (X1-X0)*(Z1-Z0); dens = 14 if room == L.LAB else 30 if room in (L.HALL, L.MED) else 50
        if th != 'rock' and th != 'tunnel':
            for _ in range(max(1, int(area_/dens))):
                x, z = R.uniform(X0+.9, X1-.9), R.uniform(Z0+.9, Z1-.9)
                if in_pit(x, z, 1): continue
                if abs(fl(x+.6, z)-fl(x-.6, z))+abs(fl(x, z+.6)-fl(x, z-.6)) > .01: continue
                decal(m, (x, fl(x, z)+.004, z), (0, 1, 0), R.uniform(.7, 1.9), 0, R.uniform(0, 6))
        for side, holes in H.items():
            alongx = side[1] == 'z'; sg = 1 if side[0] == '-' else -1; inner = {'-x': X0, '+x': X1, '-z': Z0, '+z': Z1}[side]+sg*W; lo, hi = (X0+1.2, X1-1.2) if alongx else (Z0+1.2, Z1-1.2)
            if rock or hi-lo < 1: continue
            for _ in range(max(1, int((hi-lo)/6))):
                u = R.uniform(lo, hi); sz = R.choice((1.6, 2.2, 1.9)); cell = R.choice((1, 1, 1, 0)); y = min(base+3, top)-sz/2-.02 if cell == 1 else base+R.uniform(.7, 1.4)
                if any(a-sz/2-.2 < u < b+sz/2+.2 for a, b, *_ in holes): continue
                decal(m, (u, y, inner) if alongx else (inner, y, u), (0, 0, sg) if alongx else (sg, 0, 0), sz, cell)
        if name in ('c1', 'home2', 'school', 'c12'):
            decal(m, (X0+W, base+1.5, (Z0+Z1)/2+1.8 if name != 'school' else 3.4), (1, 0, 0), 1.5, 3)
    return m


def track(m, X0, X1, z, base):
    for dz in (-.72, .72): box(m, (X0, base+.1, z+dz-.035), (X1, base+.2, z+dz+.035), 'rust', .012); box(m, (X0, base+.06, z+dz-.07), (X1, base+.1, z+dz+.07), 'steel', .005)
    x = X0+.4
    while x < X1-.2: box(m, (x-.12, base-.03, z-1.15), (x+.12, base+.07, z+1.15), 'wood_d', .015); x += .8


def car(m, lx, lz, h, parked):
    """tram car: origin floor centre, a doorway in the middle of both long sides. A parked one bridges the gap to the platforms."""
    X, Z = lx/2, lz/2; body = 'corr'
    m.hull((-X, -.18, -Z), (X, 0, Z), PEN_METAL); box(m, (-X, -.16, -Z+.02), (X, 0, Z), 'diamond', .01); box(m, (-X+.3, -.55, -Z+.35), (X-.3, -.16, Z-.35), 'plate', .03)
    m.r.face([(-X, 0, -Z), (X, 0, -Z), (X, 0, Z), (-X, 0, Z)], (0, 1, 0), r'dz\surfaces\data\roadway\metal_thick_int.tga', '', [(0, 0), (1, 0), (1, 1), (0, 1)])
    for x in (-X+1.6, X-1.6):
        for dx in (-.55, .55):
            for zz in (-.77, .67): cyl(m, (x+dx, -.62, zz), .34, .1, 'z', 'rust', 16)
    def wall(z, o, gap):
        segs = [(-X, -.72), (.72, X)] if gap else [(-X, X)]
        for a, b in segs:
            box(m, (a, 0, z), (b, .95, z+o*.08), body, .01, hull=True); box(m, (a, 1.95, z), (b, h-.1, z+o*.08), body, .01, hull=True); n = max(1, round((b-a)/1.6)); w = (b-a)/n
            for k in range(n+1): box(m, (max(a, a+k*w-.06), .95, z), (min(b, a+k*w+.06), 1.95, z+o*.08), 'steel', .008)
            m.v.box((a, .95, z+o*.03), (b, 1.95, z+o*.05), *GLASS); m.hull((a, .95, z), (b, 1.95, z+o*.08), PEN_METAL, view=False, fire=False)
            box(m, (a, .9, z-o*.012), (b, 1.0, z+o*.1), 'steel', .01)
        if gap: box(m, (-.72, 2.1, z), (.72, h-.1, z+o*.08), body, .01, hull=True); box(m, (-.8, 0, z-o*.01), (-.7, 2.12, z+o*.1), 'yellow', .01); box(m, (.7, 0, z-o*.01), (.8, 2.12, z+o*.1), 'yellow', .01)
    wall(-Z, 1, True); wall(Z, -1, True)
    if parked:
        for a, b in ((-Z-.25, -Z), (Z, Z+.35)): box(m, (-.7, -.03, a), (.7, 0, b), 'diamond', .004, hull=True); m.r.face([(-.7, 0, a), (.7, 0, a), (.7, 0, b), (-.7, 0, b)], (0, 1, 0), r'dz\surfaces\data\roadway\metal_thick_int.tga', '', [(0, 0), (1, 0), (1, 1), (0, 1)])
    for x, o in ((-X, 1), (X, -1)):
        box(m, (x, 0, -Z), (x+o*.1, 1.0, Z), 'plate', .02, hull=True); box(m, (x, 2.0, -Z), (x+o*.1, h-.1, Z), 'plate', .02, hull=True); m.v.box((x+o*.04, 1, -Z+.1), (x+o*.06, 2, Z-.1), *GLASS); m.hull((x, 1, -Z), (x+o*.1, 2, Z), PEN_METAL, view=False, fire=False)
        for z in (-Z, Z-.12, -.06): box(m, (x, 1, z), (x+o*.1, 2, z+.12), 'plate', .01)
        for z in (-.8, .6): cyl(m, (x-o*.05, .5, z+.1), .12, o*.06, 'x', 'steel', 12)
    m.hull((-X, h-.1, -Z), (X, h, Z), PEN_METAL); box(m, (-X, h-.1, -Z), (X, h, Z), 'metal', .03); box(m, (-X+.4, h, -Z+.5), (X-.4, h+.18, Z-.5), 'metal', .05)
    for s0, s1 in ((-X+.3, -2.1), (2.1, X-.3)): box(m, (s0, .42, Z-.6), (s1, .5, Z-.1), 'wood', .02, hull=True); box(m, (s0, .5, Z-.16), (s1, .95, Z-.1), 'wood', .015); box(m, (s0+.1, 0, Z-.5), (s0+.2, .42, Z-.2), 'steel'); box(m, (s1-.2, 0, Z-.5), (s1-.1, .42, Z-.2), 'steel')
    for x in (-3.4, -1.3, 1.3, 3.4): cyl(m, (x, 0, .1), .022, h-.1, 'y', 'yellow', 8)
    for z in (-.45, .55): cyl(m, (-X+.2, h-.42, z), .018, lx-.4, 'x', 'steel', 8)
    decal(m, (-2.2, .01, .1), (0, 1, 0), 1.6, 0, 1); decal(m, (3.2, .01, -.3), (0, 1, 0), 1.1, 0, 2.2)
    return m
