"""Minimal MLOD (.p3d) writer. Format checked against Bohemia's Test_Building sample.
Axes: X right, Y up, Z forward (metres)."""
import struct, math

LOD_GEO, LOD_MEM, LOD_ROAD, LOD_VIEW, LOD_FIRE = 1e13, 1e15, 3e15, 6e15, 7e15
PEN_CONCRETE = r'dz\data\data\penetration\bricks.rvmat'
PEN_METAL = r'dz\data\data\penetration\metalplate.rvmat'
ROAD_TEX = r'dz\surfaces\data\roadway\concrete_int.tga'


def sub(a, b): return (a[0]-b[0], a[1]-b[1], a[2]-b[2])
def cross(a, b): return (a[1]*b[2]-a[2]*b[1], a[2]*b[0]-a[0]*b[2], a[0]*b[1]-a[1]*b[0])
def dot(a, b): return a[0]*b[0]+a[1]*b[1]+a[2]*b[2]
def norm(a):
    l = math.sqrt(dot(a, a)) or 1.0
    return (a[0]/l, a[1]/l, a[2]/l)


class Lod:
    def __init__(self, res):
        self.res, self.pts, self.nor, self.faces = res, [], [], []
        self.sel, self.props, self.mass = {}, [], 0.0
        self.ncomp = 0

    def face(self, pts, out, tex='', mat='', uv=None, sels=(), normals=None, uv2=None):
        """pts: 3/4 corners in order round the face; wound so the normal points along `out`."""
        n = norm(cross(sub(pts[1], pts[0]), sub(pts[2], pts[0])))
        uv = uv or [(0, 0)]*len(pts)
        normals = normals or [None]*len(pts); uv2 = uv2 or [(.5, .5)]*len(pts)
        if dot(n, out) < 0:
            pts, uv, normals, uv2 = pts[::-1], uv[::-1], normals[::-1], uv2[::-1]
            n = tuple(-c for c in n)
        idx = []
        for p, t, nn in zip(pts, uv, normals):
            self.pts.append(p); self.nor.append(nn or n)
            idx.append((len(self.pts)-1, len(self.nor)-1, t[0], t[1]))
        self.faces.append((idx, tex, mat, uv2))
        fi = len(self.faces)-1
        for s in sels:
            a = self.sel.setdefault(s, (set(), set()))
            a[0].update(i[0] for i in idx); a[1].add(fi)

    def box(self, a, b, tex='', mat='', scale=2.0, sels=(), skip=''):
        x0, x1 = sorted((a[0], b[0])); y0, y1 = sorted((a[1], b[1])); z0, z1 = sorted((a[2], b[2]))
        s = scale
        F = {
            '-x': ([(x0, y0, z0), (x0, y0, z1), (x0, y1, z1), (x0, y1, z0)], (-1, 0, 0), lambda p: (p[2]/s, -p[1]/s)),
            '+x': ([(x1, y0, z0), (x1, y0, z1), (x1, y1, z1), (x1, y1, z0)], (1, 0, 0), lambda p: (p[2]/s, -p[1]/s)),
            '-y': ([(x0, y0, z0), (x1, y0, z0), (x1, y0, z1), (x0, y0, z1)], (0, -1, 0), lambda p: (p[0]/s, p[2]/s)),
            '+y': ([(x0, y1, z0), (x1, y1, z0), (x1, y1, z1), (x0, y1, z1)], (0, 1, 0), lambda p: (p[0]/s, p[2]/s)),
            '-z': ([(x0, y0, z0), (x1, y0, z0), (x1, y1, z0), (x0, y1, z0)], (0, 0, -1), lambda p: (p[0]/s, -p[1]/s)),
            '+z': ([(x0, y0, z1), (x1, y0, z1), (x1, y1, z1), (x0, y1, z1)], (0, 0, 1), lambda p: (p[0]/s, -p[1]/s)),
        }
        for k, (p, o, f) in F.items():
            if k in skip.split(','):
                continue
            uv = [(1, 1), (0, 1), (0, 0), (1, 0)] if scale == 0 else None
            if scale != 0: uv = [f(q) for q in p]
            self.face(p, o, tex, mat, uv, sels)

    def comp_box(self, a, b, mat='', sels=(), top=None):
        """Closed convex 8-vertex component, as the geometry LODs need."""
        self.ncomp += 1
        base = len(self.pts)
        x0, x1 = sorted((a[0], b[0])); y0, y1 = sorted((a[1], b[1])); z0, z1 = sorted((a[2], b[2]))
        P = [(x, y, z) for x in (x0, x1) for y in (y0, y1) for z in (z0, z1)]
        if top: P = [(x, top(x, z) if y == y1 else y, z) for x, y, z in P]          # sloped top, for ramps
        self.pts += P
        name = 'Component%02d' % self.ncomp
        for q, o in (((0, 1, 3, 2), (-1, 0, 0)), ((4, 5, 7, 6), (1, 0, 0)), ((0, 1, 5, 4), (0, -1, 0)),
                     ((2, 3, 7, 6), (0, 1, 0)), ((0, 2, 6, 4), (0, 0, -1)), ((1, 3, 7, 5), (0, 0, 1))):
            q = list(q)
            if dot(cross(sub(P[q[1]], P[q[0]]), sub(P[q[2]], P[q[0]])), o) < 0: q.reverse()
            self.nor.append(o); n = len(self.nor)-1
            self.faces.append(([(base+i, n, 0, 0) for i in q], '', mat, None))
            for s in (name,)+tuple(sels):
                t = self.sel.setdefault(s, (set(), set()))
                t[0].update(base+i for i in q); t[1].add(len(self.faces)-1)

    def cyl(self, c, r, h, axis='y', tex='', mat='', n=16, sels=(), r2=None):
        """Cylinder starting at c and extending h along axis."""
        r2 = r if r2 is None else r2
        def P(ang, t, rr):
            u, v = math.cos(ang)*rr, math.sin(ang)*rr
            return {'y': (c[0]+u, c[1]+t, c[2]+v), 'x': (c[0]+t, c[1]+u, c[2]+v), 'z': (c[0]+u, c[1]+v, c[2]+t)}[axis]
        def N(ang):
            u, v = math.cos(ang), math.sin(ang)
            return {'y': (u, 0, v), 'x': (0, u, v), 'z': (u, v, 0)}[axis]
        ax = {'y': (0, 1, 0), 'x': (1, 0, 0), 'z': (0, 0, 1)}[axis]
        for i in range(n):
            a, b = 2*math.pi*i/n, 2*math.pi*(i+1)/n
            self.face([P(a, 0, r), P(b, 0, r), P(b, h, r2), P(a, h, r2)], N((a+b)/2), tex, mat,
                      [(i/n*3, h), ((i+1)/n*3, h), ((i+1)/n*3, 0), (i/n*3, 0)], sels, [N(a), N(b), N(b), N(a)])
            for t, rr, s in ((0, r, -1), (h, r2, 1)):
                m = {'y': (c[0], c[1]+t, c[2]), 'x': (c[0]+t, c[1], c[2]), 'z': (c[0], c[1], c[2]+t)}[axis]
                if rr > 1e-4:
                    self.face([m, P(a, t, rr), P(b, t, rr)], tuple(s*k for k in ax), tex, mat, [(.5, .5), (.5+.5*math.cos(a), .5+.5*math.sin(a)), (.5+.5*math.cos(b), .5+.5*math.sin(b))], sels)

    def blob(self, c, r, tex, mat, seed=0, n=14, m=9, rough=.28, sels=()):
        """Lumpy closed ellipsoid; r = (rx, ry, rz)."""
        def R(t, p):
            q = 0
            for k in range(1, 5):
                q += math.sin(k*2*t+seed*1.7*k)*math.cos(k*p+seed*2.3+k)/k
            return 1+rough*q*math.sin(t)
        def P(i, j):
            t, p = math.pi*i/m, 2*math.pi*(j % n)/n
            k = R(t, p)
            return (c[0]+r[0]*k*math.sin(t)*math.cos(p), c[1]+r[1]*k*math.cos(t), c[2]+r[2]*k*math.sin(t)*math.sin(p))
        def N(i, j):
            t, p = math.pi*i/m, 2*math.pi*(j % n)/n
            return norm((math.sin(t)*math.cos(p)/r[0], math.cos(t)/r[1], math.sin(t)*math.sin(p)/r[2]))
        for i in range(m):
            for j in range(n):
                q = [(i, j), (i, j+1), (i+1, j+1), (i+1, j)]
                if i == 0: q = [(0, 0), (1, j+1), (1, j)]
                elif i == m-1: q = [(i, j), (i, j+1), (m, 0)]
                self.face([P(*k) for k in q], N(i+.5, j+.5), tex, mat, [(b/n*2, a/m*2) for a, b in q], sels, [N(*k) for k in q])

    def point(self, name, p):
        self.pts.append(p)
        self.sel.setdefault(name, (set(), set()))[0].add(len(self.pts)-1)

    def dump(self):
        # DayZ wants the corners the other way round, and the stored normals pointing INTO the solid (measured on Bohemia's samples, all LODs).
        # Everything above works with outward normals, the turn happens only here.
        nor = [(-n[0], -n[1], -n[2]) for n in self.nor]; faces = [(f[0][::-1], f[1], f[2], f[3][::-1] if f[3] else f[3]) for f in self.faces]
        o = [struct.pack('<4sIIIIII', b'P3DM', 28, 256, len(self.pts), len(self.nor), len(self.faces), 0)]
        o += [struct.pack('<fffI', *p, 0) for p in self.pts]
        o += [struct.pack('<fff', *n) for n in nor]
        nv = 0
        for idx, t, m, _ in faces:
            o.append(struct.pack('<I', len(idx))); nv += len(idx)
            for q in range(4):
                o.append(struct.pack('<IIff', *(idx[q] if q < len(idx) else (0, 0, 0, 0))))
            o.append(struct.pack('<I', 0)+t.encode()+b'\0'+m.encode()+b'\0')
        o.append(b'TAGG')
        def tag(n, b): o.append(b'\1'+n.encode()+b'\0'+struct.pack('<I', len(b))+b)
        tag('#SharpEdges#', b'')
        for n, (ps, fs) in self.sel.items():
            b = bytearray(len(self.pts)+len(self.faces))
            for i in ps: b[i] = 1
            for i in fs: b[len(self.pts)+i] = 1
            tag(n, bytes(b))
        for k, v in self.props:
            tag('#Property#', k.encode().ljust(64, b'\0')+v.encode().ljust(64, b'\0'))
        if self.mass:
            tag('#Mass#', struct.pack('<%df' % len(self.pts), *([self.mass/len(self.pts)]*len(self.pts))))
        tag('#UVSet#', struct.pack('<I', 0)+b''.join(struct.pack('<ff', i[2], i[3]) for idx, _, _, _ in faces for i in idx))
        if self.res < 1e12:
            tag('#UVSet#', struct.pack('<I', 1)+b''.join(struct.pack('<ff', *t) for f in faces for t in f[3]))
        tag('#EndOfFile#', b'')
        o.append(struct.pack('<f', self.res))
        return b''.join(o)


class Model:
    """Visual + collision built together: `solid` adds a box to every LOD that needs it."""
    def __init__(self, house=True, mass=1000.0):
        self.v, self.g, self.w, self.f, self.m = Lod(1.0), Lod(LOD_GEO), Lod(LOD_VIEW), Lod(LOD_FIRE), Lod(LOD_MEM)
        self.r = Lod(LOD_ROAD)
        self.g.mass = mass
        self.g.props = [('autocenter', '0')]+([('class', 'house'), ('map', 'building')] if house else [])

    def solid(self, a, b, tex, mat, scale=2.0, pen=PEN_CONCRETE, sels=(), skip='', view=True):
        self.v.box(a, b, tex, mat, scale, sels, skip); self.hull(a, b, pen, sels, view)

    def hull(self, a, b, pen=PEN_CONCRETE, sels=(), view=True, top=None, fire=True, solid=True):
        """fire=False: stops people but not bullets (railings, bars). solid=False: the other way round."""
        if solid: self.g.comp_box(a, b, '', sels, top)
        if fire: self.f.comp_box(a, b, pen, sels, top)
        if not (fire and solid): return
        if view: self.w.comp_box(a, b, '', sels, top)

    def road(self, x0, z0, x1, z1, y=0.0):
        self.r.face([(x0, y, z0), (x1, y, z0), (x1, y, z1), (x0, y, z1)], (0, 1, 0), ROAD_TEX, '', [(x0, z0), (x1, z0), (x1, z1), (x0, z1)])

    def save(self, path):
        if not self.g.pts:      # the game moves a model onto its own middle unless the geometry LOD says autocenter=0, so every model needs one
            x, y, z = self.v.pts[0][:3]; self.g.comp_box((x-.005, y-.005, z-.005), (x+.005, y+.005, z+.005), '', (), None)
        L = [l for l in (self.v, self.g, self.m, self.r, self.w, self.f) if l.pts]
        open(path, 'wb').write(struct.pack('<4sII', b'MLOD', 257, len(L))+b''.join(l.dump() for l in L))
