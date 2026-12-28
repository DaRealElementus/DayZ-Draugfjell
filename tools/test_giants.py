"""Runs the movement out of DFB_Giants.c itself (turned into Python line by line) and compares it with tools/rig.py."""
import math, os, re, sys
import numpy as np
import rig
SRC = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'DFB', 'scripts', '4_World', 'DFB', 'DFB_Giants.c')).read()
T = r'(?:float|vector|int|bool|array<float>)'


def body(cls, name):
    s = SRC[SRC.index('class '+cls+' '):]; m = re.search(r'\n\t(?:override |protected |static )*(?:void|float|vector) %s\(([^)]*)\)\n\t\{\n(.*?)\n\t\}' % name, s, re.S); return m.group(1), m.group(2)


def expr(e):
    e = re.sub(r'"(-?[\d.]+ -?[\d.]+ -?[\d.]+)"', r'Vec("\1")', e); e = e.replace('&&', ' and ').replace('||', ' or ').replace('Math.PI2', 'TAU').replace('Math.PI', 'math.pi').replace('Math.DEG2RAD', '(math.pi/180)').replace('Math.RAD2DEG', '(180/math.pi)').replace('vector.Dot', 'np.dot').replace('vector.Distance', 'Dist').replace('.Count()', '.__len__()').replace('.Insert(', '.append(')
    e = re.sub(r'!(?!=)', ' not ', e); e = re.sub(r'\b(m_\w+)', r'self.\1', e); e = re.sub(r'\bs_(Slam|Swipe|Roar)', r'self.s_\1', e); e = re.sub(r'(?<![\w.])(Ease|Turn|Key|Learn|Play|Put|Arm|Leg|Coil|Way|LookUp|LookAtMe|Sound|Shake|Grow|IsAlive|GetPosition|GetOrientation|GetDirection)\(', r'self.\1(', e)
    return e.replace('null', 'None').replace('true', 'True').replace('false', 'False')


def function(cls, name):
    args, code = [re.sub(r'\bfrom\b', 'from_', q) for q in body(cls, name)]; a = ['self']+[re.sub(r'^\s*'+T+r'\s+', '', x).strip() for x in args.split(',') if x.strip()]; out = ['def %s(%s):' % (name, ', '.join(a))]; depth = 1; one = 0
    for l in code.split('\n'):
        l = re.sub(r'\s*//.*', '', l).strip()
        if not l: continue
        if l == '{': one = 0; depth += 1; continue
        if l == '}': depth -= 1; continue
        ind = '    '*(depth+one); one = 0
        m = re.match(r'for \(int (\w+) = (\d+); \w+ < (.+?); \w+(\+\+| \+= (\d+))\)', l)
        if m: out.append(ind+'for %s in range(%s, %s, %s):' % (m[1], m[2], expr(m[3]), m[5] or 1)); one = 1; continue
        m = re.match(r'(else if|if|else)\s*(?:\((.*)\))?$', l)
        if m: out.append(ind+{'else if': 'elif', 'if': 'if', 'else': 'else'}[m[1]]+(' '+expr(m[2]) if m[2] else '')+':'); one = 1; continue
        l = l.rstrip(';')
        if re.match(T+r' \w+$', l): out.append(ind+l.split()[1]+' = 0'); continue
        l = re.sub(r'^'+T+r' ', '', l); m = re.match(r'([\w.]+)\.Normalize\(\)$', l)
        if l.endswith('new array<float>'): l = l.replace('new array<float>', '[]')
        out.append(ind+(expr(m[1])+' = '+expr(m[1])+'.Normalized()' if m else expr(l)))
    return '\n'.join(out)


class Vector_(np.ndarray):
    def Normalized(s): return s/(math.sqrt(float(s@s))+1e-12)
    def Length(s): return math.sqrt(float(s@s))
def Vector(*a): return np.array(a, float).view(Vector_)
def Vec(s): return Vector(*map(float, s.split()))
class Math_:
    Sin, Cos, Floor, Sqrt, Acos, AbsFloat, Min, Max = math.sin, math.cos, math.floor, math.sqrt, math.acos, abs, min, max
    Clamp = staticmethod(lambda x, a, b: max(a, min(b, x))); Lerp = staticmethod(lambda a, b, t: a+(b-a)*t); DiffAngle = staticmethod(lambda a, b: (a-b+180) % 360-180)
class Base: pass


G = dict(math=math, np=np, Math=Math_, Vector=Vector, Vec=Vec, TAU=2*math.pi, Cross=lambda a, b: np.cross(a, b).view(Vector_), Dist=lambda a, b: float(np.linalg.norm(a-b)), **{k: float(v) if '.' in v else int(v) for k, v in re.findall(r'static const (?:int|float) (\w+) = (-?[\d.]+);', SRC)})
for f in ('Ease', 'Turn', 'Key', 'Learn', 'Play', 'Animate', 'Way', 'Arm', 'Leg', 'Coil', 'Grow'): exec(function('DFB_Giant', f), G); setattr(Base, f, G[f])


def giant(cls):
    class X(Base): pass
    exec(function(cls, 'Measure'), G); X.Measure = G['Measure']; x = X(); x.s_Slam = None; x.m_Coils = 0; x.m_Big = 1; x.m_Up = Vector(0, 1, 0); x.m_Look = Vector(0, 0, 1); x.dead = False; x.parts = {}; x.noise = []
    for k in ('m_Speed', 'm_Yaw', 'm_Phase', 'm_Low', 'm_RoarFor', 'm_DeadFor', 'm_Age', 'm_SwingSeen'): setattr(x, k, 0)
    x.m_SwingFor = -1; x.m_Landed = x.m_Fallen = False; x.IsAlive = lambda: not x.dead; x.GetPosition = lambda: Vector(0, 0, 0); x.GetOrientation = lambda: Vector(0, 0, 0); x.LookUp = x.LookAtMe = lambda dt: None; x.Sound = lambda n, w: x.noise.append(n); x.Shake = lambda *a: None
    def put(i, joint, along, front): x.parts[i] = rig.frame(joint, along, front)
    x.Put = put; x.Measure(); return x


NAMES = ['Pelvis', 'Chest', 'Head', 'ArmR', 'ForeR', 'HandR', 'ArmL', 'ForeL', 'HandL', 'ThighR', 'ShinR', 'FootR', 'ThighL', 'ShinL', 'FootL']
def compare(cls, R, what, **k):
    x = giant(cls); dt = 1e-6; x.m_Phase = k.get('phase', 0); x.m_Speed = k.get('speed', 0); x.m_Age = k.get('age', 0); x.m_Low = k.get('low', 0); x.m_RoarFor = k.get('roar', 0)
    if 'swing' in k: x.m_SwingFor = k['st']; x.m_SwingSeen = 2 if k['swing'] == 1 else 1
    if "dead" in k: x.m_At = Vector(0, 0, 0); x.m_Fr, x.m_Ri = Vector(0, 0, 1), Vector(1, 0, 0); x.dead = True; x.m_DeadFor = k['dead']
    x.Animate(dt); P = rig.pose(R, **k); names = []; seen = {}
    for n, _ in P: names.append(n+('R' if seen.setdefault(n, 0) == 0 else 'L') if n in ('Thigh', 'Shin', 'Foot') else n); seen[n] = seen.get(n, 0)+1
    worst = 0
    for i in range(len(P)):
        B, o = P[names.index(NAMES[i])][1] if i < 15 else P[i][1]; b, q = x.parts[i]; e = max(np.abs(o-q).max(), np.abs(B-b).max()); worst = max(worst, e)
        if e > .02: print('   ', cls, what, k, i, NAMES[i] if i < 15 else 'coil', round(float(e), 3))
    return worst


if __name__ == '__main__':
    bad = 0
    for cls, R in (('DFB_Brute', rig.BRUTE), ('DFB_Hulk', rig.GROWTH)):
        for what, L in (('stand', [dict(age=a) for a in (0, 1.3, 7)]), ('walk', [dict(phase=p/7, speed=s, age=p) for p in range(8) for s in (.4, 1.2, 2.8)]), ('low', [dict(phase=.3, speed=1, low=.4)]), ('swing', [dict(swing=k, st=t, age=1) for k in (1, 2) for t in (.2, .7, .95, 1.1, 1.3, 1.7)]), ('roar', [dict(roar=t, age=2) for t in (.3, .8, 1.5, 2.8)]), ('dead', [dict(dead=t) for t in (.1, .5, .8, 1.2, 2)])):
            w = max(compare(cls, R, what, **k) for k in L); bad += w > .02; print(cls, what, len(L), 'poses, worst difference', round(float(w), 4))
        # a planted foot must not slide: walk on the spot and look at it against the moving floor
        x = giant(cls); dt = 1/60; slide = []; low = 9; last = None; away = 0
        for i in range(600):
            v = 2.6 if i > 200 else 1.2; x.m_Speed = v; x.GetPosition = lambda a=away: Vector(0, 0, a); x.Animate(dt); f = x.parts[11][1]; ph = x.m_Phase % 1; low = min(low, f[1])
            if last is not None and .05 < ph < .3: slide.append(abs(f[2]-last[2]))
            last = f; away += v*dt
        print(cls, 'planted foot moves', round(max(slide)*1000, 1), 'mm a frame at most; ankle never below', round(float(low), 3), '; steps heard', x.noise.count('DFB_Stomp_SoundSet'))
    sys.exit(int(bad))
