"""What the sonar sees of the creatures that are built from pieces: a handful of points on the skin of every piece, written to DFB_Shapes.c.
Run it after changing creatures.py, beasts.py or sculpt.py:  python3 tools/shapes.py"""
import glob, os, struct, sys
from concurrent.futures import ProcessPoolExecutor
import numpy as np
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
GAP = {'Brute': .125, 'Growth': .13, 'Crawler': .05, 'Bone': .042}      # metres between two points


def skin(path):
    """triangles of the first LOD and their outward normals"""
    b = open(path, 'rb').read(); o = 12+12; np_, nn, nf = struct.unpack_from('<III', b, o); o += 16
    P = np.frombuffer(b, '<f4', np_*4, o).reshape(-1, 4)[:, :3].astype(float); o += np_*16
    N = -np.frombuffer(b, '<f4', nn*3, o).reshape(-1, 3).astype(float); o += nn*12; T, M = [], []
    for _ in range(nf):
        n, = struct.unpack_from('<I', b, o); v = [struct.unpack_from('<II', b, o+4+16*i) for i in range(n)]; o += 4+64+4
        o = b.index(b'\0', o)+1; o = b.index(b'\0', o)+1
        for i in range(1, n-1): T.append([v[0][0], v[i][0], v[i+1][0]]); M.append(sum(N[v[k][1]] for k in (0, i, i+1)))
    T = P[np.array(T)]; M = np.array(M); g = np.cross(T[:, 1]-T[:, 0], T[:, 2]-T[:, 0]); a = np.linalg.norm(g, axis=1); ok = a > 1e-9
    T, M, g, a = T[ok], M[ok], g[ok], a[ok]; g /= a[:, None]; g[(g*M).sum(1) < 0] *= -1
    return T, g, a/2


def blocked(o, d, T):
    """does a ray from each o along each d hit a triangle"""
    e1, e2 = T[:, 1]-T[:, 0], T[:, 2]-T[:, 0]; out = np.zeros(len(o), bool)
    for i in range(len(o)):
        p = np.cross(d[i], e2); q = (e1*p).sum(1); q = np.where(np.abs(q) < 1e-12, 1e-12, q); s = o[i]-T[:, 0]; u = (s*p).sum(1)/q; r = np.cross(s, e1); v = (r@d[i])/q; t = (e2*r).sum(1)/q
        out[i] = ((u >= 0) & (v >= 0) & (u+v <= 1) & (t > 1e-4)).any()
    return out


def shape(path):
    name = os.path.basename(path)[4:-4]; kind = next(k for k in GAP if name.startswith(k.lower())); gap = GAP[kind]; R = np.random.default_rng(5); T, N, A = skin(path)
    many = min(int(A.sum()/gap**2*8)+60, 1300); f = R.choice(len(A), many, p=A/A.sum()); u, v = R.random((2, many)); w = u+v > 1; u[w], v[w] = 1-u[w], 1-v[w]
    P = T[f, 0]+(T[f, 1]-T[f, 0])*u[:, None]+(T[f, 2]-T[f, 0])*v[:, None]; n = N[f]
    # what lies inside another part of it is never seen: some way out has to be free
    free = np.zeros(many, bool); D = R.normal(size=(9, 3)); D /= np.linalg.norm(D, axis=1)[:, None]
    for d in D:
        todo = np.where(~free)[0]
        if not len(todo): break
        q = n[todo]+d*.8; q /= np.linalg.norm(q, axis=1)[:, None]; free[todo] = ~blocked(P[todo]+n[todo]*.002, q, T)
    seen = A.sum()*free.mean(); P, n = P[free], n[free]; want = min(max(int(round(seen/gap**2)), 6), 190, len(P))
    # the farthest from all the others comes next, so that the first few already give the whole shape
    order = [int(np.argmax(np.linalg.norm(P-P.mean(0), axis=1)))]; best = np.linalg.norm(P-P[order[0]], axis=1)
    while len(order) < want: i = int(best.argmax()); order.append(i); best = np.minimum(best, np.linalg.norm(P-P[i], axis=1))
    return name, float(np.sqrt(seen/want)), P[order], n[order]


def main():
    F = sorted(sum((glob.glob(os.path.join(ROOT, 'DFB/models/dfb_%s*.p3d' % k.lower())) for k in GAP), []))
    with ProcessPoolExecutor(4) as ex: S = sorted(ex.map(shape, F, chunksize=1))
    o = ['// Made by tools/shapes.py, do not edit. Points on the skin of the creatures that are built from pieces, for the sonar.', '// In millimetres, with the way they face in hundredths. The first few of each already give the whole shape.',
         'class DFB_Shape', '{', '	float m_Gap;		// metres between two points', '	ref array<vector> m_At = new array<vector>;', '	ref array<vector> m_Face = new array<vector>;', '',
         '	protected static ref map<string, ref DFB_Shape> s_All;', '', '	protected void P(float x, float y, float z, float a, float b, float c)', '	{', '		m_At.Insert(Vector(x * 0.001, y * 0.001, z * 0.001));', '		m_Face.Insert(Vector(a * 0.01, b * 0.01, c * 0.01));', '	}', '',
         '	//! null = it has none', '	static DFB_Shape Of(string type)', '	{', '		type.ToLower();', '		if (!s_All)', '			s_All = new map<string, ref DFB_Shape>;', '		DFB_Shape known = s_All.Get(type);', '		if (known)', '			return known;', '		DFB_Shape made = new DFB_Shape();', '		switch (type)', '		{']
    for n, *_ in S: o += ['			case "dfb_%s":' % n, '				made.Do_%s();' % n, '				break;']
    o += ['			default:', '				return null;', '		}', '		s_All.Set(type, made);', '		return made;', '	}']
    for n, g, P, N in S:
        o += ['', '	protected void Do_%s()' % n, '	{', '		m_Gap = %.3f;' % g]+['		P(%s);' % ', '.join(str(int(round(q))) for q in (*(p*1000), *(m*100))) for p, m in zip(P, N)]+['	}']
    open(os.path.join(ROOT, 'DFB/scripts/4_World/DFB/DFB_Shapes.c'), 'w').write('\n'.join(o)+'\n}\n')
    for n, g, P, N in S: print(n, len(P), round(g, 3), end='; ')


if __name__ == '__main__': main()
