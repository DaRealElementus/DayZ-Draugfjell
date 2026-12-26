#!/usr/bin/env python3
"""Second static check: types of arguments, assignments and return values, protected members, static calls, missing 'override', names that hide a class.
python3 -I check_types.py <vanilla scripts dir> [--self]     --self runs it on the vanilla scripts, which must come out (nearly) clean"""
import os, re, sys, collections, importlib.util
_s = importlib.util.spec_from_file_location('cs', os.path.join(os.path.dirname(os.path.abspath(__file__)), 'check_scripts.py')); cs = importlib.util.module_from_spec(_s); _s.loader.exec_module(cs)
NUM = {'int', 'float', 'bool'}; PRIM = NUM | {'string', 'vector', 'typename', 'void', 'func'}; I = lambda n: (n, [])
PREC = {'||': 1, '&&': 2, '|': 3, '^': 4, '&': 5, '==': 6, '!=': 6, '<': 7, '>': 7, '<=': 7, '>=': 7, '<<': 8, '>>': 8, '+': 9, '-': 9, '*': 10, '/': 10, '%': 10}
ID = re.compile(r'[A-Za-z_]\w*$'); BUILTIN = PRIM | {'array', 'set', 'map', 'Class', 'Managed', 'auto'}


class T(cs.Check):
    def __init__(s, K, fmods): super().__init__(K, set()); s.fm = fmods; s.n = 0
    def isen(s, n): return n in s.K and s.K[n].enum
    def up(s, a, b): return any(c.name == b for c, _ in s.chain(*a))
    def base(s, ty):            # follow typedefs
        k = 0
        while ty and ty[0] in s.K and s.K[ty[0]].parent and s.K[ty[0]].parent[1] and not s.K[ty[0]].tp and k < 9 and not s.K[ty[0]].m and not s.K[ty[0]].f: ty = s.K[ty[0]].parent; k += 1
        return ty
    def ok(s, a, b):
        """can a value of type a go where b is wanted"""
        if not a or not b: return True
        a, b = s.base(a), s.base(b); x, y = a[0], b[0]
        if re.match(r'T(\d*|[A-Z]\w*)$', y) and not s.K.get(y) or {x, y} == {'array', 'vector'}: return True
        if 'Class' in (x, y) and x not in PRIM and y not in PRIM and x != '#': return True
        if 'auto' in (x, y) or 'func' in (x, y) or y in ('T', 'void') or x == 'T' or len(y) == 1 or len(x) == 1 and x != '#': return True
        if x == '#': return y in ('typename', 'Class') 
        if s.isen(x): x = 'int'
        if s.isen(y): y = 'int'
        if x == y or x in NUM and y in NUM: return True
        if x == 'null': return y not in ('int', 'float', 'vector')
        if x == 'strlit': return y in ('string', 'vector')
        if x in PRIM or y in PRIM: return y == 'bool' and x not in PRIM
        if x not in s.K or y not in s.K: return True
        return s.up(a, y) or s.up(b, x)
    def show(s, a): return a[1] and a[0] == '#' and 'enum/class '+a[1] or a[0]
    def want(s, a, b, ln, what):
        s.n += 1
        if not s.ok(a, b): s.e(ln, '%s: %s given, %s wanted' % (what, s.show(a), b[0]))
    # ---- expressions
    def pk(s, o=0): return s.t[s.i+o][0] if s.i+o < len(s.t) else ''
    def ex(s, lo=1):
        i0 = s.i; a = s.un()
        while s.pk() in PREC and PREC[s.pk()] >= lo:
            op, ln = s.t[s.i]; s.i += 1; b = s.ex(PREC[op]+1); a = s.bin(op, a, b, ln)
            # the game refuses these inside a float expression, even between two ints: "Unknown operator '%'"
            if op in '+-*/' and a and a[0] == 'float' and {q[0] for q in s.t[i0:s.i]} & {'%', '|', '<<', '>>', '^'}: s.e(ln, 'int-only operator inside a float expression')
        return a
    def bin(s, op, a, b, ln):
        if op in ('&&', '||'): return I('bool')
        if op in ('==', '!='):
            if a and b and not s.ok(a, b) and not s.ok(b, a): s.e(ln, 'compares %s with %s' % (s.show(a), s.show(b)))
            return I('bool')
        if op in ('<', '>', '<=', '>='):
            for q in (a, b):
                if q and not s.ok(q, I('float')) and q[0] not in ('string', 'strlit'): s.e(ln, '%s used with %s' % (s.show(q), op))
            return I('bool')
        if not a or not b: return None
        x, y = (('int' if s.isen(q[0]) else q[0]) for q in (a, b))
        if op == '+' and ('string' in (x, y) or 'strlit' in (x, y)):
            if x == 'vector' or y == 'vector' and x == 'strlit' and 0: return I('vector')
            if x not in ('string', 'strlit'): s.e(ln, '%s + string' % x)
            return I('string')
        if 'vector' in (x, y):
            if op in '+-' and {x, y} != {'vector'} and 'strlit' not in (x, y): s.e(ln, '%s %s %s' % (x, op, y))
            if op == '/' : s.e(ln, 'vector divided')
            if op == '*' and x == y == 'vector': return I('float') if 0 else None
            return I('vector')
        for q in (x, y):
            if q not in NUM and q not in ('T', 'auto', 'Class'): s.e(ln, '%s used with %s' % (q, op))
        if op in ('%', '|', '&', '<<', '>>', '^') and 'float' in (x, y): s.e(ln, 'float used with '+op)
        return I('float') if 'float' in (x, y) else I('int')
    def un(s):
        w, ln = s.t[s.i]
        if w == '!': s.i += 1; s.un(); return I('bool')
        if w in ('-', '~', '&'): s.i += 1; return s.un()
        if w in ('++', '--'): s.i += 1; return s.un()
        return s.post(s.prim())
    def prim(s):
        w, ln = s.t[s.i]; s.i += 1
        if w == '(':
            if s.pk() in ('int', 'float') and s.pk(1) == ')': s.i += 2; s.un(); return I(s.pk(0) and s.t[s.i-1][0]) if 0 else None
            a = s.ex(); s.eat(')'); return a
        if w == '{':
            while s.pk() != '}':
                s.ex()
                if s.pk() == ',': s.i += 1
            s.i += 1; return None
        if w[0] == '"': return I('strlit')
        if w[0].isdigit(): return I('float' if '.' in w else 'int')
        if w == '.': s.i += 1; return I('float')
        if w in ('true', 'false'): return I('bool')
        if w in ('null', 'NULL'): return I('null')
        if w == 'this': return (s.cls, [])
        if w == 'super':
            if s.pk() == '(': s.call(None, 'super'); return None
            return s.K[s.cls].parent if s.cls not in s.modded else (s.cls, [])
        if w == 'new':
            r = cs.rtype(s.t, s.i)
            if not r: raise ValueError('new')
            s.i = r[2]
            if s.pk() == '(': s.call([(p, None, m) for c, _ in s.chain(r[0]) if c.name == r[0] or 1 for p, _, m, _ in c.m.get(c.name, [])][:1] if r[0] in s.K else None, r[0])
            return r[:2]
        if w == 'thread': return s.un()
        if s.pk() == '(' :
            m = s.member((s.cls, []), w, 'm'); own = bool(m)
            if not m: m = [x[:3] for x in s.K[''].m.get(w, [])]
            if m and s.static and own and 'static' not in m[0][2] and w != s.cls: s.e(ln, 'calls %s, which is not static, from a static function' % w)
            s.call(m or None, w); return m[0][1] if m else None
        if w in s.loc: return s.loc[w]
        f = s.member((s.cls, []), w, 'f')
        if f:
            if s.static and not s.fmod(s.cls, w) & {'static', 'const'}: s.e(ln, 'uses %s, which is not static, in a static function' % w)
            return f
        if w in s.K[''].f: return s.K[''].f[w]
        if w in s.K or w in PRIM or w in ('array', 'set', 'map'):
            if s.pk() == '<':
                r = cs.rtype(s.t, s.i-1)
                if r and s.t[r[2]][0] == '.': s.i = r[2]; return ('#', r[0], r[1])
            return ('#', w, [])
        for c in s.K.values():
            if c.enum and w in c.f: return I('int')
        return None
    def eat(s, w):
        if s.pk() != w: raise ValueError('expected %s, found %s' % (w, s.pk()))
        s.i += 1
    def fmod(s, cls, n):
        for c, _ in s.chain(cls):
            if n in c.f: return s.fm.get((c.name, n), set())
        return set()
    def call(s, m, name):
        ln = s.t[s.i][1]; s.eat('('); a = []
        while s.pk() != ')':
            st = s.i; a.append((s.ex(), s.i-st, st))
            if s.pk() == ',': s.i += 1
            elif s.pk() != ')': raise ValueError('argument of %s, at %s' % (name, s.pk()))
        s.i += 1
        if not m: return
        m = [q for q in m if len(a) <= len(q[0])] or m
        if len(m) > 1 and any(all(s.ok(x[0], p[1]) for x, p in zip(a, q[0])) for q in m): return
        for k, (x, p) in enumerate(zip(a, m[0][0])): s.want(x[0], p[1], ln, '%s argument %d' % (name, k))
    def post(s, ty):
        while True:
            w = s.pk(); ln = s.t[s.i][1] if s.i < len(s.t) else 0
            if w in ('++', '--'): s.i += 1; continue
            if w == '[':
                s.i += 1; s.ex(); s.eat(']'); ty = s.base(ty) if ty else ty
                ty = ty[1][-1] if ty and ty[0] != '#' and ty[1] else I('float') if ty and ty[0] == 'vector' else I('string') if ty and ty[0] in ('string', 'strlit') else None; continue
            if w != '.': return ty
            n = s.pk(1); s.i += 2; call = s.pk() == '('; cref = ty and ty[0] == '#'
            o = (ty[1], ty[2]) if cref else ty
            if o and o[0] == 'strlit': o = I('string')
            if n == 'Cast' and call: s.call(None, n); ty = o if cref else None; continue
            if cref and s.isen(o[0]) and n in s.K[o[0]].f: ty = (o[0], []); continue
            if not o or o[0] not in s.K:
                if call: s.call(None, n)
                ty = None; continue
            if call:
                m = s.member(o, n, 'm'); s.call(m, o[0]+'.'+n)
                if m:
                    q = m[0][2]; own = next((c.name for c, _ in s.chain(*o) if n in c.m), None)
                    if q & {'private', 'protected'} and own and s.cls != own and not (s.up((s.cls, []), own) and 'private' not in q): s.e(ln, '%s.%s is protected' % (own, n))
                    if cref and not any('static' in z[2] for z in m) and o[0] not in PRIM and not s.up((s.cls, []), own): s.e(ln, '%s.%s is not static' % (o[0], n))
                ty = m[0][1] if m else None
            else:
                f = s.member(o, n, 'f')
                if f:
                    q = s.fmod(o[0], n); own = next((c.name for c, _ in s.chain(*o) if n in c.f), None)
                    if q & {'private', 'protected'} and own != s.cls and not (s.up((s.cls, []), own) and 'private' not in q): s.e(ln, '%s.%s is protected' % (own, n))
                    if cref and not q & {'static', 'const'}: s.e(ln, '%s.%s is not static' % (o[0], n))
                ty = f
    # ---- statements
    def decl(s):
        if not ID.match(s.pk()) or s.pk() in ('return', 'new', 'delete', 'thread', 'else', 'case', 'this', 'super'): return None
        r = cs.rtype(s.t, s.i)
        if r and r[2]+1 < len(s.t) and ID.match(s.t[r[2]][0]) and s.t[r[2]+1][0] in ('=', ';', ',', ':', '[', ')') and s.t[r[2]][0] not in cs.KW: return r
    def run(s, b):
        s.cls, fn, ps, s.t, f, s.ret, s.static = b; s.fn = '%s:%s.%s' % (os.path.basename(f), s.cls, fn); s.loc = {p[0]: p[1] for p in ps}; s.i = 0
        while s.i < len(s.t):
            st = s.i
            try: s.stmt()
            except (ValueError, IndexError) as x: s.e(s.t[min(s.i, len(s.t)-1)][1], 'not understood: %s' % x); return
            if s.i == st: s.i += 1
    def assign(s):
        d = s.decl()
        if d:
            s.i = d[2]
            while True:
                n = s.pk(); ty = d[:2]; ln = s.t[s.i][1]; s.i += 1
                if s.pk() == '[': s.i = cs.match(s.t, s.i, '[', ']')+1; ty = ('array', [ty])
                s.loc[n] = ty
                if s.pk() == '=':
                    s.i += 1; a = s.ex()
                    if ty[0] == 'auto': s.loc[n] = I('string') if a and a[0] == 'strlit' else a or ty
                    else: s.want(a, ty, ln, n+' =')
                if s.pk() != ',': return
                s.i += 1
        st = s.i; a = s.ex(); w, ln = s.t[s.i]
        if w in ('=', '+=', '-=', '*=', '/=', '|=', '&=', '%=', '<<=', '>>='):
            s.i += 1; b = s.ex()
            if w == '=': s.want(b, a, ln, s.t[st][0]+' =')
            elif a: s.bin(w[:-1], a, b, ln)
    def stmt(s):
        w, ln = s.t[s.i]
        if w in ('{', '}', ';', 'else', 'break', 'continue', 'do', 'default', ':'): s.i += 1; return
        if w == 'case': s.i += 1; s.ex(); return s.eat(':')
        if w == 'return':
            s.i += 1
            if s.pk() == ';': return
            a = s.ex(); s.want(a, s.ret, ln, 'return') if s.ret else None
            if s.ret and s.ret[0] == 'void' and a and a[0] != 'void': s.e(ln, 'returns a value from a void function')
            return s.eat(';')
        if w in ('if', 'while', 'switch'):
            s.i += 1; s.eat('('); s.ex(); return s.eat(')')
        if w == 'for':
            s.i += 1; s.eat('('); s.assign() if s.pk() != ';' else 0; s.eat(';'); s.ex() if s.pk() != ';' else 0; s.eat(';')
            if s.pk() != ')': s.assign()
            return s.eat(')')
        if w == 'foreach':
            s.i += 1; s.eat('('); v = []
            while s.pk() != ':':
                r = cs.rtype(s.t, s.i); v.append((s.t[r[2]][0], r[:2])); s.i = r[2]+1
                if s.pk() == ',': s.i += 1
            s.i += 1
            for n, ty in v: s.loc[n] = ty
            a = s.base(s.ex()) if 1 else None; s.eat(')')
            el = a[1][-1] if a and a[0] in ('array', 'set', 'map') and a[1] else None
            if el: s.want(el, v[-1][1], ln, 'foreach')
            if el and v[-1][1][0] == 'auto': s.loc[v[-1][0]] = el
            return
        if w == 'delete': s.i += 1; s.ex(); return
        s.assign()
        if s.pk() not in (';', '}'): raise ValueError('after a statement: '+s.pk())


def main(van, self_):
    K = {}; bod = []; fm = {}; vf = cs.files(van); cs_members = cs.members
    def members(t, c, bodies, fname, one=False):       # like the original, and remembers the modifiers of fields
        r = cs_members(t, c, bodies, fname, one); d = 0; st = 0
        for i, (w, _) in enumerate(t[:r] if one else t):
            d += w in '([{'; d -= w in ')]}'
            if d == 0 and w == '}': st = i+1
            if d == 0 and w in ('=', ';', ',') and i and ID.match(t[i-1][0]):
                h = {q[0] for q in t[st:i]}
                if '(' not in h or w == '=': fm.setdefault((c.name, t[i-1][0]), h & {'private', 'protected', 'static', 'const'})
            if d == 0 and w == ';': st = i+1
        return r
    cs.members = members
    for f in vf: cs.parse(cs.tokens(open(f, encoding='latin1').read()), K, None, bod, f)
    vn = set(K); vb = len(bod); own = []; toks = {}
    modded = set()
    for f in (vf if self_ else cs.files(cs.ROOT)):
        t = cs.tokens(open(f, encoding='latin1').read()); toks[f] = t; modded |= {t[i+2][0] for i in range(len(t)-2) if t[i][0] == 'modded'}
        if not self_:
            for i in range(len(t)-1):
                if t[i][0] in ('class', 'enum') and t[i-1][0] != 'modded' and t[i+1][0] in vn: print('class name taken by the game:', t[i+1][0])
            cs.parse(t, K, None, own, f)
    c = T(K, fm); c.modded = modded; todo = bod if self_ else own
    for b in todo: c.run(b)
    enums = {n for n, k in K.items() if k.enum}; low = {n.lower(): n for n in K}
    for b in todo:
        c.fn = '%s:%s.%s' % (os.path.basename(b[4]), b[0], b[1]); ln = b[3][0][1]
        if b[1] in K and b[1] != b[0]: c.e(ln, 'function has the name of a class or enum')
        for n in c_names(b):
            if n in K: c.e(ln, 'variable %s has the name of a class or enum' % n)
        if b[0] and b[1] != b[0] and b[1][0] != '~':
            par = K[b[0]].parent if b[0] not in modded else None; q = c.member(par, b[1], 'm') if par else None
            me = [m for m in K[b[0]].m[b[1]] if len(m[0]) == len(b[2])]
            if q and me and 'override' not in me[0][2] and 'static' not in me[0][2] and 'private' not in q[0][2] and any(len(x[0]) == len(b[2]) for x in q): c.e(ln, 'replaces a function of its parent without "override"')
            if q and me and 'override' in me[0][2]:
                x = next((x for x in q if len(x[0]) == len(b[2])), None)
                if x:
                    if x[1][0] != b[5][0]: c.e(ln, 'returns %s, the original returns %s' % (b[5][0], x[1][0]))
                    for p, o in zip(b[2], x[0]):
                        if p[1][0] != o[1][0]: c.e(ln, 'parameter %s is %s, in the original %s' % (p[0], p[1][0], o[1][0]))
    for n, k in ([] if self_ else K.items()):
        if n not in vn or n in modded:
            for f in k.f:
                if f in K and not k.enum and f not in BUILTIN and f[0] not in '0123456789' and k.f[f][0] != f and (n, f) in fm: print('field %s.%s has the name of a class or enum' % (n, f))
                if k.parent and not k.enum and c.member(k.parent, f, 'f') and n not in modded: print('field %s.%s exists in the parent already' % (n, f))
    e = sorted(set(c.err)); print(len(todo), 'functions,', c.n, 'values compared,', len(e), 'findings')
    if self_:
        g = collections.Counter(re.sub(r'\w+\.\w+|argument \d+|^\S+', '_', x.split(': ', 1)[1])[:70] for x in e); print(g.most_common(25)); print('\n'.join(e[::max(1, len(e)//25)]))
    else: print('\n'.join(e))
    return bool(e)


def c_names(b):
    t = b[3]; o = {p[0] for p in b[2]}
    for i in range(1, len(t)-1):
        if t[i-1][0] in ('{', '}', ';', '(', ')') and ID.match(t[i][0]) and t[i][0] not in ('return', 'new', 'delete', 'else', 'case', 'thread'):
            r = cs.rtype(t, i)
            if r and r[2]+1 < len(t) and ID.match(t[r[2]][0]) and t[r[2]+1][0] in ('=', ';', ',', ':'): o.add(t[r[2]][0])
    return o


if __name__ == '__main__': sys.exit(main(sys.argv[1], '--self' in sys.argv))
