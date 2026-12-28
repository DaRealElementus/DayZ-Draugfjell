#!/usr/bin/env python3
"""Static check of the Enforce scripts against the vanilla ones. No compiler, but it knows every vanilla class, member and argument count.
python3 -I check_scripts.py <vanilla scripts dir> <types.txt with one vanilla classname per line>"""
import re, os, sys, pickle, collections
ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'DFB'))
TOK = re.compile(r'"(?:\\.|[^"\\])*"|\d+\.\d+(?:e-?\d+)?|0x[0-9a-fA-F]+|\d+|[A-Za-z_~]\w*|&&|\|\||[<>=!+\-*/|&]=|\+\+|--|<<|>>|.', re.S)
KW = set('if else for foreach while switch case break continue return new delete null NULL true false this super class extends enum typedef static const ref autoptr private protected override proto native volatile event out inout notnull void int float bool string vector auto local modded sealed thread default func typename owned external reference'.split())
MOD = set('static const ref autoptr private protected override proto native volatile event out inout notnull local owned external sealed reference'.split())


def tokens(src):
    src = re.sub(r'//[^\n]*|/\*.*?\*/', lambda m: '\n'*m.group().count('\n'), src, flags=re.S)
    out = []; line = 1; skip = [False]
    for l in src.split('\n'):
        s = l.strip()
        if s.startswith('#'):
            if s.startswith('#ifdef'): skip.append(skip[-1] or s.split()[1] in ('DEVELOPER', 'DIAG_DEVELOPER', 'PLATFORM_CONSOLE', 'ENABLE_LOGGING') or s.split()[1].startswith('FEATURE'))
            elif s.startswith('#ifndef'): skip.append(skip[-1])
            elif s.startswith('#else') and len(skip) > 1: skip[-1] = skip[-2]
            elif s.startswith('#endif') and len(skip) > 1: skip.pop()
        elif not skip[-1]: out += [(t, line) for t in TOK.findall(l) if not t.isspace()]
        line += 1
    return out


def match(t, i, a, b):
    d = 0
    for j in range(i, len(t)):
        if t[j][0] == a: d += 1
        elif t[j][0] == b:
            d -= 1
            if not d: return j
    raise SyntaxError('unbalanced %s at line %d' % (a, t[i][1]))


def rtype(t, i):
    """type starting at i -> (name, args, next index)"""
    while i < len(t) and t[i][0] in MOD: i += 1
    if i >= len(t) or not re.match(r'[A-Za-z_]\w*$', t[i][0]): return None
    n = t[i][0]; i += 1; args = []
    if i < len(t) and t[i][0] == '<':
        i += 1
        while True:
            r = rtype(t, i)
            if not r: return None
            args.append(r[:2]); i = r[2]
            if t[i][0] == ',': i += 1; continue
            if t[i][0] == '>': i += 1; break
            if t[i][0] == '>>': t[i] = ('>', t[i][1]); break
            return None
    return n, args, i


class C:
    def __init__(s, name): s.name, s.parent, s.tp, s.f, s.m, s.enum = name, None, [], {}, collections.defaultdict(list), False


def params(t):
    r = []; i = 0
    while i < len(t):
        q = rtype(t, i)
        if not q: return r
        n = t[q[2]][0] if q[2] < len(t) else '?'; j = q[2]; d = 0
        while j < len(t) and not (t[j][0] == ',' and d == 0): d += t[j][0] in '([{<'; d -= t[j][0] in ')]}>'; j += 1
        r.append((n, q[:2], any(x[0] == '=' for x in t[q[2]:j]))); i = j+1
    return r


def parse(t, K, G, bodies, fname):
    i = 0; glob = K.setdefault('', C(''))
    while i < len(t):
        w, ln = t[i]
        if w in ('class', 'enum'):
            mod = i and t[i-1][0] == 'modded'; n = t[i+1][0]; j = i+2; c = K[n] if n in K and mod else C(n); K[n] = c
            if w == 'enum': c.enum = True
            if t[j][0] == '<':
                e = match(t, j, '<', '>'); c.tp = [t[k][0] for k in range(j+1, e) if t[k][0] not in ('Class', ',')]; j = e+1
            if t[j][0] in (':', 'extends'): r = rtype(t, j+1); c.parent = r[:2] if not mod else c.parent; j = r[2]
            if t[j][0] == ';': i = j+1; continue
            e = match(t, j, '{', '}')
            if w == 'enum':
                d = True
                for k in range(j+1, e):
                    if d and re.match(r'\w', t[k][0]): c.f[t[k][0]] = ('int', []); d = False
                    if t[k][0] == ',': d = True
            else: members(t[j+1:e], c, bodies, fname)
            i = e+1; continue
        if w == 'typedef': r = rtype(t, i+1); i = next(k for k in range(r[2], len(t)) if t[k][0] == ';'); n = t[i-1][0]; c = C(n); c.parent = r[:2] if t[r[2]][0] != '[' else None; K[n] = c; continue
        if w in ('modded', ';'): i += 1; continue
        if w == '[': i = match(t, i, '[', ']')+1; continue
        e = members(t[i:], glob, bodies, fname, one=True); i += e


def members(t, c, bodies, fname, one=False):
    i = 0
    while i < len(t):
        if t[i][0] in (';', '['): i = i+1 if t[i][0] == ';' else match(t, i, '[', ']')+1; continue
        st = i; r = rtype(t, i)
        if not r: i += 1; continue
        i = r[2]; n = t[i][0] if i < len(t) else ''
        if n == '~': n += t[i+1][0]; i += 1
        i += 1
        if i < len(t) and t[i][0] == '(':
            e = match(t, i, '(', ')'); ps = params(t[i+1:e]); mods = {x[0] for x in t[st:i]}; i = e+1; c.m[n].append((ps, r[:2], mods, fname))
            if i < len(t) and t[i][0] == '{': e = match(t, i, '{', '}'); bodies.append((c.name, n, ps, t[i:e+1], fname, r[:2], 'static' in mods)); i = e+1
            elif i < len(t) and t[i][0] == ';': i += 1
        else:
            c.f[n] = r[:2]; d = 0
            while i < len(t) and not (t[i][0] == ';' and d == 0):
                d += t[i][0] in '([{'; d -= t[i][0] in ')]}'
                if t[i][0] == ',' and d == 0: c.f[t[i+1][0]] = r[:2]
                i += 1
            i += 1
        if one: return i
    return i


class Check:
    def __init__(s, K, items): s.K, s.items, s.err = K, items, []
    def chain(s, name, args=()):
        n = 0
        while name and name in s.K and n < 60:
            c = s.K[name]; yield c, dict(zip(c.tp, args)); n += 1
            if c.parent: sub = dict(zip(c.tp, args)); name, args = c.parent[0], [sub.get(a[0], a) for a in c.parent[1]]
            else: name = 'Managed' if name not in ('Managed', 'Class') and 'Managed' in s.K else 'Class' if name != 'Class' else None; args = ()
    def member(s, ty, n, kind):
        for c, sub in s.chain(*ty):
            d = c.f if kind == 'f' else c.m
            if n in d:
                if kind == 'f': r = d[n]; return s.sub(r, sub)
                return [(p, s.sub(r, sub), m) for p, r, m, _ in d[n]]
    def sub(s, r, sub):
        if r[0] in sub: return sub[r[0]]
        return (r[0], [s.sub(a, sub) for a in r[1]])
    def body(s, b):
        cls, fn, ps, t, fname, ret, static = b; s.fn = '%s:%s.%s' % (os.path.basename(fname), cls, fn); s.cls = cls; loc = {p[0]: p[1] for p in ps}; s.loc = loc; s.t = t
        i = 0; declared = {p[0]: 0 for p in ps}
        while i < len(t):
            w, ln = t[i]
            if w == '?': s.e(ln, 'ternary')
            if w == '"' : s.e(ln, 'open string')
            pre = t[i-1][0] if i else ''
            if re.match(r'[A-Za-z_]\w*$', w) and w not in KW-{'int', 'float', 'bool', 'string', 'vector', 'auto', 'typename'} and pre in ('{', '}', ';', '(', ',', ')', ':', 'else', 'ref', 'const', 'autoptr', 'local') and not (pre == ')' and 0):
                r = rtype(t, i)
                if r and r[2] < len(t)-1 and re.match(r'[A-Za-z_]\w*$', t[r[2]][0]) and t[r[2]][0] not in KW and t[r[2]+1][0] in ('=', ';', ',', ':', '['):
                    n = t[r[2]][0]
                    if n in declared: s.e(ln, 'local %s declared twice (line %s)' % (n, declared[n]))
                    declared[n] = ln; loc[n] = r[:2]
                    if r[0] not in s.K and r[0] not in ('int', 'float', 'bool', 'string', 'vector', 'auto', 'typename', 'func', 'void'): s.e(ln, 'unknown type '+r[0])
                    i = r[2]+1; continue
            i += 1
        i = 0
        while i < len(t):
            if re.match(r'[A-Za-z_"(]', t[i][0]) and (i == 0 or t[i-1][0] != '.'): 
                if t[i][0] in KW and t[i][0] not in ('this', 'super', 'new', 'string', 'vector', 'int', 'float'): i += 1; continue
                if i+1 < len(t) and t[i][0] in loc and re.match(r'[=;:]', t[i+1][0]): i += 1; continue
                s.expr(i)
            i += 1
        for w, ln in t:
            if w[0] == '"': s.literal(w[1:-1], ln)
    def e(s, ln, m): s.err.append('%s line %d: %s' % (s.fn, ln, m))
    def literal(s, v, ln):
        if re.match(r'DFB_\w+$', v):
            if v.endswith('_SoundSet'): ok = v in s.items
            else: ok = v in s.items or v[-1] == '_'
            if not ok: s.e(ln, 'class %s has no config' % v)
        elif re.match(r'(Zmb|Mag_|Ammo|[A-Z][a-z]+[A-Z0-9_])\w+$', v) and v not in s.items: s.warn.add(v)
    warn = set()
    def expr(s, i):
        """walks a.b(c).d and checks every step"""
        t = s.t; w, ln = t[i]; ty = None; j = i+1
        if w == '(' : return
        if w == 'this': ty = (s.cls, [])
        elif w == 'super':
            if t[j][0] == '.':
                p = s.K[s.cls].parent; ty = p if s.cls not in s.modded else (s.cls, [])
            else: return
        elif w == 'new':
            r = rtype(t, j)
            if r and r[0] not in s.K: s.e(ln, 'new of unknown '+r[0])
            return
        elif w[0] == '"': ty = ('string', [])
        elif t[j][0] == '(':
            m = s.member((s.cls, []), w, 'm') or [x[:3] for x in s.K[''].m.get(w, [])]
            if not m:
                if w not in s.K: s.e(ln, 'unknown function '+w)
                return
            e = s.args(j, m, w); ty = m[0][1]; j = e+1
        elif w in s.loc: ty = s.loc[w]
        elif s.member((s.cls, []), w, 'f'): ty = s.member((s.cls, []), w, 'f')
        elif w in s.K['' ].f: ty = s.K[''].f[w]
        elif t[j][0] in ('.', '<') and (w in s.K or w in ('string', 'vector', 'int', 'float')):
            r = rtype(t, i) if t[j][0] == '<' else (w, [], j)
            if not r or t[r[2]][0] != '.': return
            j = r[2]; ty = r[:2]
            if s.K.get(w) and s.K[w].enum:
                if t[j+1][0] not in s.K[w].f and not s.member(ty, t[j+1][0], 'f'): s.e(ln, 'enum %s has no %s' % (w, t[j+1][0]))
                return
            if t[j+1][0] == 'Cast': ty = ('Class', []); e = match(t, j+2, '(', ')'); ty = r[:2]; j = e+1
        elif w in s.K or w in KW or w in ('ref',): return
        else:
            if not w.startswith('ObjIntersect') and not any(w in c.f for c in s.K.values() if c.enum): s.e(ln, 'unknown name '+w)
            return
        while j < len(t):
            if t[j][0] == '[':
                e = match(t, j, '[', ']'); ty = ty[1][-1] if ty and ty[1] else ('float', []) if ty and ty[0] == 'vector' else None; j = e+1; continue
            if t[j][0] != '.': break
            n = t[j+1][0]; call = t[j+2][0] == '('
            if not ty or ty[0] in ('auto', 'Class', 'func') : return
            if ty[0] in ('int', 'float', 'bool', 'string', 'vector', 'typename') and ty[0] not in s.K: return
            if call:
                m = s.member(ty, n, 'm')
                if not m:
                    if n == 'Cast': m = [([('x', ('Class', []), False)], ty, ())]
                    else: s.e(ln, '%s has no method %s' % (ty[0], n)); return
                e = s.args(j+2, m, ty[0]+'.'+n); ty = m[0][1]; j = e+1
            else:
                f = s.member(ty, n, 'f')
                if not f and s.member(ty, n, 'm'): return      # function reference
                if not f: s.e(ln, '%s has no member %s' % (ty[0], n)); return
                ty = f; j += 2
    def args(s, j, m, name):
        t = s.t; e = match(t, j, '(', ')'); n = 0; d = 0
        if e > j+1:
            n = 1
            for k in range(j+1, e):
                w = t[k][0]; d += w in '([{'; d -= w in ')]}'
                if w == ',' and d == 0: n += 1
        if not any(sum(not p[2] for p in ps) <= n <= len(ps) for ps, _, _ in m) and 'CallLater' not in name: s.e(t[j][1], '%s takes %s arguments, got %d' % (name, '/'.join(str(len(ps)) for ps, _, _ in m), n))
        return e


def files(d): return sorted(os.path.join(r, f) for r, _, fs in os.walk(d) for f in fs if f.endswith('.c'))


def reserved(d):        # names that the compiler takes for a keyword, e.g. a variable called local
    out = []
    for f in files(d):
        for n, l in enumerate(open(f, encoding='utf8').read().split('\n'), 1):
            l = re.sub(r'"(?:\\.|[^"\\])*"', '""', l).split('//')[0]
            for m in re.finditer(r'\b(?:int|float|bool|string|vector|auto|[A-Z]\w*(?:<[^;(){}]*?>)?)\s+(\w+)\s*(?=[=;,)\[:])', l):
                if m.group(1).lower() in KW: out.append('%s line %d: "%s" is a reserved word' % (os.path.basename(f), n, m.group(1)))
    return out


def main(van, typ):
    K = {}; skipped = []
    for f in files(van):
        try: parse(tokens(open(f, encoding='latin1').read()), K, None, [], f)
        except Exception as x: skipped.append((os.path.basename(f), repr(x)[:80]))
    own = []; vn = set(K); fs = files(ROOT)
    T = {f: tokens(open(f).read()) for f in fs}
    for f, t in T.items(): parse(t, K, None, own, f)
    for b in own: pass
    cfg = open(os.path.join(ROOT, 'config.cpp')).read() if os.path.exists(os.path.join(ROOT, 'config.cpp')) else ''
    items = set(open(typ).read().split()) | set(re.findall(r'class (\w+)', cfg)); c = Check(K, items); c.modded = {t[i+2][0] for t in T.values() for i in range(len(t)-2) if t[i][0] == 'modded'}
    # overrides
    for f, t in T.items():
        cur = None
        for i in range(len(t)):
            if t[i][0] == 'class': cur = t[i+1][0]
            if t[i][0] == 'override' and cur:
                j = i
                while t[j][0] != '(': j += 1
                n = t[j-1][0]; ps = params(t[j+1:match(t, j, '(', ')')]); start = (cur, []) if cur in vn else K[cur].parent
                hits = [q for cc, _ in c.chain(*start) for q in cc.m.get(n, []) if not (cur in vn and q[3].startswith(ROOT))]
                if not hits: c.err.append('%s line %d: %s.%s overrides nothing' % (os.path.basename(f), t[i][1], cur, n))
                elif not any(len(h[0]) == len(ps) for h in hits): c.err.append('%s line %d: %s.%s parameter count differs from the original' % (os.path.basename(f), t[i][1], cur, n))
    for cc in c.modded:
        if any('proto' in q[2] for ms in K[cc].m.values() for q in ms): c.err.append('%s has native functions: the engine does not let it be modded' % cc)
    # Class.Cast and the like: a function of our own must not hide them. (Animate of the giants is known to compile)
    for name, k in K.items():
        for n, ms in k.m.items():
            for ps, r, mods, fname in ms:
                if not fname.startswith(ROOT) or 'override' in mods or n.strip('~') == name: continue
                for cc, _ in c.chain(name):
                    if n != 'Animate' and any(not q[3].startswith(ROOT) for q in cc.m.get(n, [])): c.err.append('%s: %s.%s hides the one of %s' % (os.path.basename(fname), name, n, cc.name)); break
    for b in own: c.body(b)
    sc = re.findall(r'soundSets?\s*=?|"(DFB_\w+)"', cfg)
    print(len(own), 'functions checked against', len(K), 'classes;', len(skipped), 'vanilla files skipped', skipped[:5]); c.err += reserved(ROOT); print('\n'.join(sorted(set(c.err))) or 'no problems'); print('class-like strings not in types.txt:', sorted(c.warn))
    return bool(c.err)
if __name__ == '__main__': sys.exit(main(*sys.argv[1:3]))
