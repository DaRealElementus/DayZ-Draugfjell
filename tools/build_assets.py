#!/usr/bin/env python3
"""Generates every model, texture, sound and the layout script.  python3 build_assets.py [--fast]   (--fast: models and layout only)"""
import os, sys, multiprocessing
import layout as L, textures, sounds
from kit import shell, merge, rot, quad, tx, Model
from furniture import prop, singles
from creatures import creatures
import beasts
ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', 'DFB'))
MOD, DAT, SND, SCR = (os.path.join(ROOT, *p) for p in (['models'], ['data'], ['sounds'], ['scripts', '3_Game', 'DFB']))
MAXPTS = 21000      # MLOD points per model, a safe margin below the 16-bit limit


def furnish(name, areas, props, signs):
    """furniture of one room, split over as many models as the point limit asks for"""
    x0, z0, x1, z1 = areas[name][:4]; cx, cz = (x0+x1)/2, (z0+z1)/2; out = []; m = None; n = 0
    for kind, ar, px, pz, yaw in props:
        if ar != name: continue
        n += 1; q = prop(kind, n % 5)[0]
        if m is None or len(m.v.pts)+len(q.v.pts) > MAXPTS: m = Model(); out.append(m)
        merge(m, q, (px-cx, L.floor_y(name, px, pz), pz-cz), yaw)
    for i, ar, x, y, z, yaw in signs:
        if ar != name: continue
        if m is None: m = Model(); out.append(m)
        s = Model(); u, v = i % 2*.5, i//2*.125; s.v.box((-.95, 0, 0), (.95, .475, .03), *tx('steel'), scale=1, skip='+z'); quad(s, [(-.95, 0, .031), (.95, 0, .031), (.95, .475, .031), (-.95, .475, .031)], (0, 0, 1), 'signs', [(u+.5, v+.125), (u, v+.125), (u, v), (u+.5, v)]); merge(m, s, (x-cx, L.floor_y(name, x, z)+y, z-cz), yaw)
    return out


def area_job(a):
    name, intro = a
    if intro: q = (L.INTRO_AREAS, L.INTRO_PORTALS, L.INTRO_WINDOWS, []); pr, si = L.INTRO_PROPS, L.INTRO_SIGNS
    else: q = (L.AREAS, L.PORTALS, L.WINDOWS, L.CUTS); pr, si = L.PROPS, L.SIGNS
    out = [('Area_'+name, 'dfb_area_%s' % name, shell(name, *q))]+[('Set_%s_%d' % (name, i), 'dfb_set_%s_%d' % (name, i), m) for i, m in enumerate(furnish(name, q[0], pr, si))]; r = []
    for cls, f, m in out:
        assert len(m.v.pts) < 32000, (cls, len(m.v.pts)); m.save(os.path.join(MOD, f+'.p3d')); r.append((cls, f, [], 'area', len(m.v.pts), len(m.v.faces)))
    return r


STATIC = {}
def models():
    os.makedirs(MOD, exist_ok=True)
    for f in os.listdir(MOD): os.remove(os.path.join(MOD, f))
    with multiprocessing.Pool() as p: cfg = [c for r in p.map(area_job, [(n, 0) for n in L.AREAS]+[(n, 1) for n in L.INTRO_AREAS], chunksize=1) for c in r]
    def save(m, cls, sections=(), kind='station'): STATIC[cls.lower()] = m; f = 'dfb_'+cls.lower(); m.save(os.path.join(MOD, f+'.p3d')); cfg.append((cls, f, list(sections), kind, len(m.v.pts), len(m.v.faces)))
    singles(save); creatures(save); beasts.models(save); return cfg


# ---------------------------------------------------------------- walk grid: where an infected fits, in half metres
CELL = .5
def navgrid():
    A = [a for a in L.AREAS.values()]; X0, Z0 = min(a[0] for a in A), min(a[1] for a in A); W, H = int((max(a[2] for a in A)-X0)/CELL+.99), int((max(a[3] for a in A)-Z0)/CELL+.99); g = [[0]*W for _ in range(H)]
    fl = {}
    for n, a in L.AREAS.items():
        if n in L.CARS: continue
        for j in range(int((a[1]-Z0)/CELL+.5), int((a[3]-Z0)/CELL+.5)):
            for i in range(int((a[0]-X0)/CELL+.5), int((a[2]-X0)/CELL+.5)): g[j][i] = 1; fl[(i, j)] = n
    def block(m, off, yaw, r, floor=None):
        for ps, _ in m.g.sel.values():
            P = [rot(m.g.pts[i], yaw) for i in ps]; x0, x1, z0, z1, y0, y1 = [f(p[k] for p in P)+off[k] for k in (0, 2, 1) for f in (min, max)]
            if floor is not None and y0 < floor-.35: continue        # the (sloped) floor slab itself
            for j in range(max(0, int((z0-r-Z0)/CELL)), min(H, int((z1+r-Z0)/CELL)+1)):
                for i in range(max(0, int((x0-r-X0)/CELL)), min(W, int((x1+r-X0)/CELL)+1)):
                    cx, cz = X0+(i+.5)*CELL, Z0+(j+.5)*CELL
                    if x0-r < cx < x1+r and z0-r < cz < z1+r and g[j][i]:
                        f = L.floor_y(fl[(i, j)], cx, cz)
                        if y1 > f+.35 and y0 < f+1.6: g[j][i] = 0
    for n, a in L.AREAS.items():
        if n == 'car0': continue        # far below
        block(shell(n, L.AREAS, L.PORTALS, L.WINDOWS, L.CUTS), ((a[0]+a[2])/2, 0, (a[1]+a[3])/2), 0, .27, L.FLOOR[n])
    for x0, z0, x1, z1, _, w in L.PITS.values():
        for j in range(int((z0-Z0)/CELL), int((z1-Z0)/CELL)):
            for i in range(int((x0-X0)/CELL), int((x1-X0)/CELL)):
                if not (w[0] < X0+(i+.5)*CELL < w[2] and w[1] < Z0+(j+.5)*CELL < w[3]): g[j][i] = 0
    cnt = {}
    for kind, a, x, z, yaw in L.PROPS: cnt[a] = cnt.get(a, 0)+1; block(prop(kind, cnt[a] % 5)[0], (x, L.floor_y(a, x, z), z), yaw, .27)
    for m, a, x, z, yaw, *_ in L.STATIONS:
        if m in STATIC: block(STATIC[m], (x, L.floor_y(a, x, z), z), yaw, .2)
    a, b, c, d = L.WRECK
    for j in range(int((b-Z0)/CELL), int((d-Z0)/CELL)):
        for i in range(int((a-X0)/CELL), int((c-X0)/CELL)): g[j][i] = 0
    # the platform edge is a 1.1 m drop: no walking across it
    for p in ('p1', 'p2', 'p3'):
        a = L.AREAS[p]; j = int((80-Z0)/CELL)
        for i in range(int((a[0]-X0)/CELL), int((a[2]-X0)/CELL)): g[j][i] = g[j-1][i] = 0
    return X0, Z0, W, H, g, fl


def reachable(nav):
    X0, Z0, W, H, g, fl = nav; at = lambda x, z: (int((x-X0)/CELL), int((z-Z0)/CELL)); s = at(*L.START[0][1:]); seen = {s}; st = [s]; assert g[s[1]][s[0]], 'start is blocked'
    def flood():
      while st:
        i, j = st.pop()
        for d, e in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            q = (i+d, j+e)
            if 0 <= q[0] < W and 0 <= q[1] < H and g[q[1]][q[0]] and q not in seen: seen.add(q); st.append(q)
    flood()
    for p in L.LONELY:          # on foot nobody gets there, by tram everybody
        a = L.AREAS[p]; assert not any(fl[q][0] != 't' and fl[q] == p for q in seen), 'a way round the tram to '+p
        s = next(at(x+.5, 84.6) for x in range(int(a[0])+1, int(a[2])) if g[at(x+.5, 84.6)[1]][at(x+.5, 84.6)[0]]); seen.add(s); st.append(s); flood()
    bad = [n for n in L.AREAS if n not in L.CARS and not any(fl[q] == n for q in seen)]+['start %s %s' % q[1:] for q in L.START if at(*q[1:]) not in seen]
    for m, a, x, z, yaw, k, i in L.STATIONS:
        if k == 'TRAM': continue
        f = rot((0, 0, 1.6 if m not in ('turbine', 'incinerator') else 2.1), yaw); c = at(x+f[0], z+f[2])
        if not any((c[0]+d, c[1]+e) in seen for d in (-1, 0, 1) for e in (-1, 0, 1)): bad.append('station %s %d' % (m, i))
    for a, b, x, z, ax, w, k in L.PORTALS:
        if k == 'tram': continue
        for s_ in (-.8, .8):
            c = at(x+(s_ if ax == 'x' else 0), z+(s_ if ax == 'z' else 0))
            if c not in seen: bad.append('opening %s-%s' % (a, b))
    free = sum(map(sum, g)); print('walk grid %dx%d, %d m2 free, %.1f%% of it reachable' % (W, H, free*CELL*CELL, 100*len(seen)/free)); assert not bad, bad


# ---------------------------------------------------------------- layout -> Enforce script
def lamp_h(a, areas): return 4.4 if a == 'chapel' else (4.4 if areas[a][4] > 5.5 else areas[a][4])-.02

def emit(cfg):
    sets = {}
    for c in cfg:
        if c[0].startswith('Set_'): n = c[0][4:].rsplit('_', 1)[0]; sets[n] = sets.get(n, 0)+1
    def lay(fn, areas, portals, stations, props, lamps, beacons, start):
        o = ['\tstatic DFB_Layout %s()\n\t{\n\t\tDFB_Layout l = new DFB_Layout();' % fn]; ids = {n: i for i, n in enumerate(areas)}; top = lambda a: L.FLOOR[a]+areas[a][4]
        for n, (x0, z0, x1, z1, h, r, t) in areas.items():
            o.append('\t\tl.AddArea("%s", %g, %g, %g, %g, %g, %d, %d, %g, %d);' % (n, x0, z0, x1, z1, h, r, t, L.FLOOR[n], sets.get(n, 0)))
            if n in getattr(L, 'WET', ()): o.append('\t\tl.AddWater(%d, %g);' % (ids[n], L.WATER))
            if n in L.SLOPE: ax, s0, s1, ya, yb = L.SLOPE[n]; o.append('\t\tl.AddSlope(%d, %s, %g, %g, %g, %g);' % (ids[n], 'true' if ax == 'x' else 'false', s0, s1, ya, yb))
        for a, b, x, z, ax, w, k in portals:
            A = areas[a]; c = ((A[0]+A[2])/2-x, (A[1]+A[3])/2-z); yaw = (90 if c[0] > 0 else 270) if ax == 'x' else (0 if c[1] > 0 else 180)
            if k == 'tram': yaw = 0
            o.append('\t\tl.AddPortal(%d, %d, %g, %g, %g, %d, %g, DFB_PortalKind.%s);' % (ids[a], ids[b], x, L.floor_y(a, x, z), z, yaw, w, k.upper()))
        for m, a, x, z, yaw, k, i in stations: o.append('\t\tl.AddStation("DFB_%s", %d, %g, %g, %g, %g, DFB_StationKind.%s, %d);' % (m.capitalize(), ids[a], x, L.floor_y(a, x, z), z, yaw, k, i))
        for bl, ls in ((0, lamps), (1, beacons)):
            for a, x, z in ls: o.append('\t\tl.AddLamp(%d, %g, %g, %g, %s);' % (ids[a], x, L.FLOOR[a]+lamp_h(a, areas), z, 'true' if bl else 'false'))
        seen = {}; cnt = {}
        for kind, a, px, pz, yaw in props:
            cnt[a] = cnt.get(a, 0)+1; _, pts, q = prop(kind, cnt[a] % 5); i = seen.get((kind, a), 0); seen[(kind, a)] = i+1; y0 = L.floor_y(a, px, pz)
            if q:
                g = rot(q, yaw)
                for it, sp in L.QUEST_SPOTS.items():
                    if (kind, a, i) in sp: o.append('\t\tl.AddQuestSpot("%s", %.2f, %.2f, %.2f);' % (it, px+g[0], y0+q[1], pz+g[2])); SPOTS.append((it, kind, a, i))
            for p in pts:
                if areas[a][6]: g = rot(p, yaw); o.append('\t\tl.AddLoot(%d, %.2f, %.2f, %.2f);' % (ids[a], px+g[0], y0+p[1], pz+g[2]))
        if fn == 'Main':
            for a, x, z in L.AIR: o.append('\t\tl.AddQuestSpot("DFB_DiveTank", %.2f, %.2f, %.2f);' % (x, L.floor_y(a, x, z), z))
        for a, x, z in start: o.append('\t\tl.AddStart(%g, %g);' % (x, z))
        head, rows = o[0], o[1:]; parts = [rows[i:i+120] for i in range(0, len(rows), 120)]
        r = [head]+['\t\t%s%d(l);' % (fn, i) for i in range(len(parts))]+['\t\treturn l;\n\t}\n']
        for i, p in enumerate(parts): r += ['\tprotected static void %s%d(DFB_Layout l)\n\t{' % (fn, i), *p, '\t}\n']
        return '\n'.join(r)
    SPOTS = []; A = [a for a in L.AREAS.values()]
    s = '// GENERATED by tools/build_assets.py from tools/layout.py - do not edit by hand.\nclass DFB_LayoutData\n{\n\tstatic const int INTRO_SLOTS = %d;\n\tstatic const float INTRO_PITCH = %g;\n' % (L.INTRO_SLOTS, L.INTRO_PITCH)
    a, b, c, d, up = L.SILO['pad']; y = L.FLOOR['pad']; s += '\tstatic const float PAD_X = %g;\n\tstatic const float PAD_Z = %g;\n\tstatic const float PAD_Y = %g;\n\tstatic const float PAD_ROOF = %g;\n\tstatic const float PAD_SKY = %g;\n' % ((a+c)/2, (b+d)/2, y, y+L.AREAS['pad'][4], y+L.AREAS['pad'][4]+up)
    s += ''.join('\tstatic const float CELL_%s = %g;\n' % q for q in zip(('X', 'Z', 'YAW'), L.CELL))
    p = L.PITS['turbine']; s += ''.join('\tstatic const float PIT_%s = %g;\n' % q for q in zip(('X0', 'Z0', 'X1', 'Z1'), p)); s += '\tstatic const float PIT_Y = %g;\n' % L.FLOOR['turbine']
    s += '\tstatic const float MIN_Y = %g;\n\tstatic const float MAX_Y = %g;\n' % (min(L.FLOOR[n] for n in L.AREAS), max(L.FLOOR[n]+a[4] for n, a in L.AREAS.items()))
    s += '\tstatic const float MIN_X = %g;\n\tstatic const float MIN_Z = %g;\n\tstatic const float MAX_X = %g;\n\tstatic const float MAX_Z = %g;\n\n' % (min(a[0] for a in A), min(a[1] for a in A), max(a[2] for a in A), max(a[3] for a in A))
    s += lay('Main', L.AREAS, L.PORTALS, L.STATIONS, L.PROPS, L.LAMPS, [], L.START)+'\n'+lay('Intro', L.INTRO_AREAS, L.INTRO_PORTALS, [], [], L.INTRO_LAMPS, L.INTRO_BEACONS, [L.INTRO_START])+'}\n'
    nav = navgrid(); reachable(nav); X0, Z0, W, H, g, _ = nav
    s = s[:-2]+'\n\t//! walk grid, one hex digit per four half-metre cells, a set bit = an infected fits there\n\tstatic void Nav(DFB_Nav n)\n\t{\n\t\tn.Setup(%g, %g, %d, %d);\n' % (X0, Z0, W, H)
    rows = ['\t\tn.Row("%s");\n' % ''.join('%x' % (r[i]*8+r[i+1]*4+r[i+2]*2+r[i+3]) for i in range(0, len(r), 4)) for r in (q+[0]*(-W % 4) for q in g)]
    s += ''.join('\t\tNav%d(n);\n' % i for i in range(-(-H//60)))+'\t}\n'
    for i in range(-(-H//60)): s += '\n\tprotected static void Nav%d(DFB_Nav n)\n\t{\n%s\t}\n' % (i, ''.join(rows[i*60:i*60+60]))
    s += '}\n'
    missing = [(k, *q) for k, v in L.QUEST_SPOTS.items() for q in v if (k, *q) not in SPOTS]; assert not missing, missing
    os.makedirs(SCR, exist_ok=True); open(os.path.join(SCR, 'DFB_LayoutData.c'), 'w').write(s)


def model_cfg(cfg):
    t = '\t'; o = 'class CfgSkeletons\n{\n\tclass Default\n\t{\n\t\tisDiscrete = 1;\n\t\tskeletonInherit = "";\n\t\tskeletonBones[] = {};\n\t};\n\tclass dfb_door_skeleton: Default\n\t{\n\t\tskeletonBones[] = {"door1", ""};\n\t};\n};\nclass CfgModels\n{\n\tclass Default\n\t{\n\t\tsectionsInherit = "";\n\t\tsections[] = {};\n\t\tskeletonName = "";\n\t};\n'
    for _, f, s, k, *_ in cfg:
        o += '\tclass %s: Default\n\t{\n' % f
        if k in ('door', 'tramdoor'): o += '\t\tskeletonName = "dfb_door_skeleton";\n\t\tsections[] = {"led"};\n\t\tclass Animations\n\t\t{\n\t\t\tclass Door1\n\t\t\t{\n\t\t\t\ttype = "translation";\n\t\t\t\tselection = "door1";\n\t\t\t\tsource = "door1";\n\t\t\t\taxis = "door1_axis";\n\t\t\t\tmemory = 1;\n\t\t\t\tminValue = 0;\n\t\t\t\tmaxValue = 1;\n\t\t\t\toffset0 = 0;\n\t\t\t\toffset1 = %s;\n\t\t\t};\n\t\t};\n' % ('2.3' if k == 'door' else '1.42')
        else: o += '\t\tsections[] = {%s};\n' % ', '.join('"%s"' % x for x in s)
        o += '\t};\n'
    open(os.path.join(MOD, 'model.cfg'), 'w').write(o+'};\n')


ITEMS = {   # class: (name, description, size, weight in grams)
    'TurbineShaft': ('Turbine shaft', 'A machined steel shaft. The blades that belong on it are somewhere else.', (4, 1), 6000), 'TurbineBlades': ('Turbine blades', 'A blade wheel without a shaft.', (3, 3), 5000),
    'TurbineRotor': ('Turbine rotor', 'Shaft and blades, balanced well enough. It goes into the turbine.', (4, 3), 11000), 'IgnitionCoil': ('Ignition coil', 'Fits the diesel generator in the workshop.', (1, 2), 900),
    'CableSpool': ('Cable spool', 'Enough copper to rewire the generator in storage.', (3, 3), 4000), 'SampleVial': ('Empty sample vial', 'For drawing tissue from something that is really dead.', (1, 1), 40),
    'SampleVialFull': ('Tissue sample', 'It moves when you do not look. Separate it in a centrifuge.', (1, 1), 60), 'BioMarker': ('Biomarker cartridge', 'What the lab doors believe is one of their own.', (1, 1), 50),
    'KeycardBlank': ('Blank keycard', 'No access data, no biomarker.', (1, 1), 10), 'KeycardRaw': ('Bonded keycard', 'Carries a biomarker, still needs encoding.', (1, 1), 20), 'LabKeycard': ('Lab keycard', 'LABS - DEEP LEVEL 0.', (1, 1), 20),
    'RadioTube': ('Radio tube', 'A big transmitter valve, still good. The radio in the map room lost its own.', (1, 2), 150), 'SteelPlate': ('Steel plate', 'Heavy enough to close a hole in a wall. Bolt it down with a wrench.', (6, 5), 14000),
    'Isotope': ('Cracked isotope canister', 'It is warm. Every second you hold it is one you do not get back.', (4, 4), 9000),
    'CommandKey': ('Colonel\'s key', 'He wore it round his neck. It unlocks the command post.', (1, 1), 30),
    'Injector': ('Tracker injector', 'Military implant, one dose. Shows you your team, a map of the bunker and what moves in the dark. Take it in your hands and use it.', (1, 2), 60),
    'NightEye': ('Night Eye', 'Project Draug, dose 3. Stand still, and the dark draws itself. Stamped across the label: ONE DOSE. NEVER TWO.', (1, 2), 60),
    'FleshCore': ('Flesh core', 'Still beating. Burn it.', (3, 3), 5000),
}
CUES = ('Chime', 'Powerup', 'Powerdown', 'Alarm', 'Radio', 'Heli', 'Crash', 'Howl', 'Horde', 'Finale', 'Geiger1', 'Geiger2', 'Answer', 'Splash', 'Under', 'Regin', 'Regout', 'Heart', 'Ping', 'Sonar')     # heard everywhere, order = DFB_Cue
def config(cfg):
    o = ['// GENERATED by tools/build_assets.py - edit the template there.', 'class CfgPatches', '{', '\tclass DFB', '\t{', '\t\tunits[] = {};', '\t\tweapons[] = {};', '\t\trequiredVersion = 0.1;', '\t\trequiredAddons[] = {"DZ_Data", "DZ_Scripts", "DZ_Characters", "DZ_Characters_Zombies", "DZ_Characters_Tops", "DZ_Characters_Pants", "DZ_Characters_Gloves"};', '\t};', '};']
    o += ['class CfgVehicles', '{', '\tclass HouseNoDestruct;', '\tclass Inventory_Base;', '\tclass ZmbM_PatientSkinny;', '\tclass ZmbM_FarmerFat_Beige;', '\tclass ZmbM_Mummy;', '\tclass TacticalShirt_ColorBase;', '\tclass SlacksPants_ColorBase;', '\tclass WorkingGloves_ColorBase;']
    def cls(n, parent, body): o.extend(['\tclass %s: %s' % (n, parent), '\t{', *['\t\t'+b for b in body], '\t};'])
    for b in ('Struct', 'AreaBase', 'SetBase'): cls('DFB_'+b, 'HouseNoDestruct', ['scope = 0;', 'storageCategory = 10;'] if 0 else ['scope = 0;'])
    MDL = lambda f: 'model = "\\DFB\\models\\%s.p3d";' % f; LIT = lambda sel, t='lamp': ['hiddenSelections[] = {"%s"};' % sel, 'hiddenSelectionsTextures[] = {"DFB\\data\\dfb_%s_co.paa"};' % t, 'hiddenSelectionsMaterials[] = {"DFB\\data\\dfb_%s.rvmat"};' % t]
    names = {'Turbine': 'Turbine', 'Generator': 'Generator', **{'Zone%d' % i: 'Grid control' for i in range(1, 12)}, **{'Gridslot%d' % i: 'Grid control' for i in (1, 2, 3, 4)}, 'Console': 'Security console', 'Centrifuge': 'Centrifuge', 'Encoder': 'Card encoder', 'Reader': 'Card reader', 'Valve': 'Containment valve', 'Incinerator': 'Incinerator', 'Locker': 'NBC locker', 'Lever': 'Exit hatch', 'Trampanel': 'Tram controls', 'Tramcall': 'Tram call post', 'Hatch': 'Bunker hatch', 'Radioset': 'Radio', 'Roofswitch': 'Helipad roof', 'Vent': 'Ventilation', 'Cask': 'Lead cask', 'Maskbox': 'Emergency masks', 'Breach': 'Rupture', 'Commander': 'Command post', 'Nvgcase': 'Night vision locker', 'Divelocker': 'Dive locker', 'Compressor': 'Air compressor', 'Floodlever': 'Flood door lever'}
    for c, f, sel, k, *_ in cfg:
        if c.startswith('Area_'): cls('DFB_'+c, 'DFB_AreaBase', ['scope = 1;', MDL(f)])
        elif c.startswith('Set_'): cls('DFB_'+c, 'DFB_SetBase', ['scope = 1;', MDL(f)])
        elif k == 'piece': cls('DFB_'+c, 'HouseNoDestruct', ['scope = 1;', MDL(f)])
        elif k == 'crawl': cls('DFB_'+c, 'HouseNoDestruct', ['scope = 1;', MDL(f), 'hiddenSelections[] = {"glow", "sac"};', 'hiddenSelectionsTextures[] = {"DFB\\data\\dfb_crawl_co.paa", "DFB\\data\\dfb_sac_co.paa"};', 'hiddenSelectionsMaterials[] = {"DFB\\data\\dfb_crawl.rvmat", "DFB\\data\\dfb_sac.rvmat"};'])
        elif k == 'beast':
            t = 'DFB\\data\\dfb_'+('brute' if c.startswith('Brute') else 'growth')
            cls('DFB_'+c, 'HouseNoDestruct', ['scope = 1;', MDL(f)]+(['hiddenSelections[] = {"glow"};', 'hiddenSelectionsTextures[] = {"%s_co.paa"};' % t, 'hiddenSelectionsMaterials[] = {"%s_glow.rvmat"};' % t] if sel else []))
        elif k == 'flesh': cls('DFB_'+c, 'HouseNoDestruct', ['scope = 1;', MDL(f), *LIT('glow', 'flesh')])
        elif k in ('door', 'tramdoor'):
            snd = 'doorMetalSlideBig' if 0 else 'doorMetalSmall'
            cls('DFB_'+c, 'DFB_Struct', ['scope = 1;', 'displayName = "%s";' % ('Blast door' if k == 'door' else 'Tram door'), MDL(f), *LIT('led'), 'class Doors', '{', '\tclass Door1', '\t{', '\t\tdisplayName = "door";', '\t\tcomponent = "door1";', '\t\tsoundPos = "door1_action";', '\t\tanimPeriod = 1.2;', '\t\tinitPhase = 0;', '\t\tinitOpened = 0;', *['\t\tsound%s = "%s%s";' % (a, snd, b) for a, b in (('Open', 'Open'), ('Close', 'Close'), ('Locked', 'Rattle'), ('OpenABit', 'OpenABit'))], '\t};', '};'])
        elif c == 'DiveTank':       # rides on the back like a rifle, or in a big pack
            cls('DFB_DiveTank', 'Inventory_Base', ['scope = 2;', 'displayName = "Air tank";', 'descriptionShort = "Compressed air. Carry it on your shoulder, in your hands or in a pack, and you breathe from it under water. A compressor fills it again.";', MDL(f), 'itemSize[] = {2, 6};', 'itemBehaviour = 0;', 'weight = 6000;', 'absorbency = 0;', 'rotationFlags = 2;', 'inventorySlot[] = {"Shoulder", "Melee"};', 'stackedUnit = "percentage";', 'quantityBar = 1;', 'varQuantityInit = 100;', 'varQuantityMin = 0;', 'varQuantityMax = 100;', 'varQuantityDestroyOnMin = 0;'])
        elif c == 'Leash':          # the one thing they still listen to
            cls('DFB_Leash', 'Inventory_Base', ['scope = 2;', 'displayName = "The Leash";', 'descriptionShort = "It speaks to whatever Project Draug left in their heads. Eight charges were made for it, and nobody is left who could make more.";', MDL(f), 'itemSize[] = {5, 3};', 'weight = 3200;', 'absorbency = 0;', 'rotationFlags = 17;', 'inventorySlot[] = {"Shoulder", "Melee"};', 'stackedUnit = "pcs.";', 'quantityBar = 0;', 'varQuantityInit = 8;', 'varQuantityMin = 0;', 'varQuantityMax = 8;', 'varQuantityDestroyOnMin = 0;'])
        elif k == 'item': n, d, sz, w = ITEMS[c]; cls('DFB_'+c, 'Inventory_Base', ['scope = 2;', 'displayName = "%s";' % n, 'descriptionShort = "%s";' % d, MDL(f), 'itemSize[] = {%d, %d};' % sz, 'weight = %d;' % w, 'absorbency = 0;', 'rotationFlags = 17;'])
        else: cls('DFB_'+c, 'DFB_Struct', ['scope = 1;', *(['displayName = "%s";' % names[c]] if c in names else []), MDL(f), *(LIT(sel[0], 'board' if k == 'touch' else 'screen' if c in ('Console', 'Encoder', 'Commander') else 'lamp') if sel else [])])
    # the diving suit: tight clothes of the game itself, in black rubber
    dark = '"#(argb,8,8,3)color(0.03,0.035,0.04,1,co)"'; skin = ['hiddenSelectionsTextures[] = {%s};' % ', '.join([dark]*3)]
    for c, base, n, iso in (('WetsuitTop', 'TacticalShirt_ColorBase', 'Wetsuit jacket', .9), ('WetsuitPants', 'SlacksPants_ColorBase', 'Wetsuit trousers', .9), ('WetsuitGloves', 'WorkingGloves_ColorBase', 'Diving gloves', .8)):
        cls('DFB_'+c, base, ['scope = 2;', 'displayName = "%s";' % n, 'descriptionShort = "Black neoprene. Keeps the cold of the cave out, as long as jacket and trousers are both on.";', 'heatIsolation = %g;' % iso, 'absorbency = 0;', *skin])
    cls('DFB_ProtoZombie', 'ZmbM_PatientSkinny', ['scope = 2;', 'displayName = "Protozombie";', '// a plain survivor body: put the path of a complete survivor model here, see README "Protozombie look"', '// model = "...";'])
    cls('DFB_Hulk', 'ZmbM_Mummy', ['scope = 2;', 'displayName = "The Growth";', 'hiddenSelectionsTextures[] = {""};', 'hiddenSelectionsMaterials[] = {""};'])
    # see DFB_Mutants.c: the body underneath is hidden, or buried
    for c, base, n in (('Brute', 'ZmbM_Mummy', 'Hulk'), ('Rattler', 'ZmbM_Mummy', 'Rattler'), ('Crawler', 'ZmbM_Mummy', 'Crawler'), ('Shade', 'ZmbM_Mummy', 'Static')): cls('DFB_'+c, base, ['scope = 2;', 'displayName = "%s";' % n]+['hiddenSelectionsTextures[] = {""};', 'hiddenSelectionsMaterials[] = {""};'])
    o.append('};')
    S = {'Bang': (['bang%d' % k for k in range(1, 7)], 60, 0), 'Break': (['break'], 70, 0), 'Buzz': (['buzz'], 20, 0), 'Switch': (['switch'], 20, 0), 'Ok': (['ok'], 25, 0), 'Roar': (['roar1', 'roar2', 'roar3'], 110, 0), 'Stomp': (['stomp1', 'stomp2', 'stomp3'], 45, 0), 'Slam': (['slam'], 80, 0), 'Growl': (['growl1', 'growl2', 'growl3'], 40, 0), 'Heave': (['heave1', 'heave2'], 60, 0), 'Scream': (['scream%d' % k for k in range(1, 7)], 90, 0), 'Moans': (['moans'], 26, 1), 'Turbine': (['turbine'], 45, 1), 'Pilot': (['pilot'], 45, 0), 'Brakes': (['brakes'], 45, 0), 'Bell': (['bell'], 45, 0), 'Hum': (['hum'], 28, 1), 'Siren': (['siren'], 55, 1), 'Drone': (['drone'], 45, 1), 'Tram': (['tram'], 40, 1), 'Vent': (['vent'], 60, 1), 'Rattle': (['rattle1', 'rattle2', 'rattle3'], 24, 0), 'Chitter': (['chitter1', 'chitter2', 'chitter3'], 22, 0), 'Static': (['static1', 'static2', 'static3'], 20, 0), 'Shriek': (['shriek1', 'shriek2'], 70, 0), 'Come': (['come'], 20, 0), 'Found': (['found'], 45, 0), 'Rifle': (['rifle1', 'rifle2', 'rifle3'], 160, 0), 'Aim': (['aim'], 50, 0), 'Whizz': (['whizz1', 'whizz2'], 14, 0), 'Hitbody': (['hitbody'], 14, 0), 'Leashup': (['leashup'], 60, 0), 'Leash': (['leash'], 110, 0), 'Eyeon': (['eyeon'], 10, 0), 'Eyeoff': (['eyeoff'], 10, 0), 'Paper': (['paper'], 10, 0),
         **{'Cue'+k: ([k.lower()], 200, int(k == 'Under')) for k in CUES}}
    o += ['class CfgSoundShaders', '{']
    for n, (f, r, lp) in S.items():
        for x in f: assert os.path.exists(os.path.join(SND, 'dfb_%s.ogg' % x)), x
        o += ['\tclass DFB_%s_SoundShader' % n, '\t{', '\t\tsamples[] = {%s};' % ', '.join('{"DFB\\sounds\\dfb_%s", 1}' % x for x in f), '\t\tvolume = 1;', '\t\tfrequency = 1;', '\t\trange = %d;' % r, '\t};']
    o += ['};', 'class CfgSoundSets', '{']
    for n, (f, r, lp) in S.items(): o += ['\tclass DFB_%s_SoundSet' % n, '\t{', '\t\tsoundShaders[] = {"DFB_%s_SoundShader"};' % n, '\t\tvolumeFactor = 1;', '\t\tfrequencyFactor = 1;', '\t\tspatial = 1;', '\t\tdoppler = 0;', '\t\tloop = %d;' % lp, '\t};']
    o.append('};'); open(os.path.join(ROOT, 'config.cpp'), 'w').write('\n'.join(o)+'\n')


def build(fast=False, png=None):
    bad = L.check(); assert not bad, bad
    for d in (MOD, DAT, SND): os.makedirs(d, exist_ok=True)
    cfg = models(); model_cfg(cfg); emit(cfg)
    if not fast: textures.write(DAT, png); beasts.textures(DAT); sounds.sounds(SND)
    config(cfg)
    return cfg


if __name__ == '__main__':
    c = build('--fast' in sys.argv, next((a for a in sys.argv[1:] if a[0] != '-'), None)); print(len(c), 'models,', sum(x[5] for x in c), 'visual faces; largest', sorted(((x[4], x[0]) for x in c), reverse=True)[:5])
