"""The Hulk and the Growth: their volumes, their colours and their measurements. The rig in DFB_Giants.c moves the parts.
Every part starts at its joint. Trunk parts: +Y up, +Z front, +X right. Limb parts: +Y along the limb, +Z the side it bends to
(for the foot: +Y to the toes, +Z up)."""
import math, multiprocessing, os
import numpy as np
import sculpt as S
from sculpt import E, M, C, chain, bend, A, F, SKIN, MEAT, BONE, BOIL, EYE, DARK, CLOTH, ss, fbm, noise, ridge


def scatter(prims, n, rng, r, box, mat=BOIL, sink=.35, k=.018, gap=.8, taken=None):
    """growths of random size on the surface inside a box, never two in one place; the big ones first"""
    lo, hi = A(*box[0]), A(*box[1]); T = [] if taken is None else taken; out = []; R = sorted((r[0]+(r[1]-r[0])*rng.random()**2.2 for _ in range(n)), reverse=True); base = list(prims)
    P = (lo+(hi-lo)*rng.random((9000, 3))).astype(F); D = S.field(base, P); P = P[np.abs(D) < .12]; P, N = S.settle(base, P, 3, .06); P = P[np.abs(S.field(base, P)) < .01]; ok = ((P > lo) & (P < hi)).all(1); P = P[ok]; N = S.unit(S.grad(base, P)[1]); i = 0
    for q in R:
        while i < len(P) and any(np.linalg.norm(P[i]-c) < (q+c_)*gap for c, c_ in T): i += 1
        if i >= len(P): break
        T.append((P[i], q)); s = 1+.25*rng.random(); out.append(E(tuple(P[i]-N[i]*q*sink), (q*s, q*(.85+.2*rng.random()), q), mat, k, tuple(rng.normal(size=3)))); i += 1
    return out


def face(s=1., old=False):
    """a skull with too little skin on it"""
    q = lambda *v: tuple(x*s for x in v); p = [E(q(0, .115, .035), q(.098, .108, .122), SKIN, .02*s), E(q(0, .05, .1), q(.076, .07, .075), SKIN, .03*s)]
    for d in (-1, 1): p += [M(q(d*.012, .118, .155), q(d*.085, .135, .11), .021*s, SKIN, .012*s), M(q(d*.082, .07, .1), q(d*.04, .045, .165), .02*s, SKIN, .012*s), M(q(d*.08, .05, .05), q(d*.055, -.045, .1), .02*s, MEAT, .02*s)]
    p += chain([q(-.078, .03, .03), q(-.066, -.06, .07), q(-.03, -.085, .15), q(.03, -.085, .15), q(.066, -.06, .07), q(.078, .03, .03)], .019*s, .019*s, SKIN, .015*s)       # jaw, dropped
    p += [E(q(0, -.02, .14), q(.05, .045, .07), DARK, .012*s, cut=True), E(q(0, .062, .19), q(.013, .022, .03), DARK, .006*s, cut=True)]
    for d in (-1, 1): p += [E(q(d*.041, .095, .168), q(.027, .021, .034), DARK, .01*s, cut=True), E(q(d*.04, .094, .143), .0105*s, EYE, .002)]
    for i in range(8): a = (i-3.5)*.23; x, z = math.sin(a)*.05, .108+math.cos(a)*.062; L = .024+.012*(i in (1, 6)); p += [C(q(x, .022, z), q(x*.96, .022-L, z+.002), .0072*s, .0028*s, BONE, .004), C(q(x*.92, -.07, z-.004), q(x*.9, -.07+L*.9, z-.002), .007*s, .0028*s, BONE, .004)]
    return p


def claw(P, r, tip, bone=.5):
    """a finger along P that ends in a claw"""
    n = len(P); k = max(1, int(n*(1-bone))); p = chain(P[:k+1], r, r*.8, MEAT, .03); p += [E(P[k], r*1.12, MEAT, .015)]; return p+chain(P[k:], r*.82, tip, BONE, .006)


def sized(prims, z):
    out = []
    for p in prims:
        q = S.Prim(p.kind, p.mat, p.k*z, p.cut, p.fib); q.c = p.c*z; q.R = p.R*z
        if p.kind == 'e': q.r = p.r*z; q.B = p.B
        else: q.a, q.b, q.ra, q.rb = p.a*z, p.b*z, p.ra*z, p.rb*z
        out.append(q)
    return out


def human_foot(s, mat=SKIN):
    q = lambda *v: tuple(x*s for x in v); p = [E(q(0, -.035, -.085), q(.048, .055, .042), mat), C(q(0, .0, .02), q(0, -.01, -.07), .047*s, .05*s, mat), M(q(0, -.0, -.03), q(0, .15, -.09), .058*s, mat, .035, .75), E(q(.0, .11, -.1), q(.068, .075, .028), mat, .03)]
    for i in range(5): x = (i-2)*.027; L = .2-.012*abs(i-1)-.006*i; p += [C(q(x, .13, -.102), q(x*1.1, L, -.11), .0175*s, .015*s, mat, .012*s), E(q(x*1.1, L+.006, -.1), q(.0095, .009, .006), BONE, .003)]
    return p


def hulk():
    g = np.random.default_rng(5); P = {}
    ch = [E((0, .0, .0), (.25, .26, .2)), E((0, .34, 0), (.37, .36, .27)), E((.05, .62, -.17), (.45, .3, .31)), E((.40, .56, -.06), (.3, .29, .28)), E((-.33, .5, -.08), (.21, .22, .22)), E((0, .55, .16), (.2, .17, .2))]
    for d in (-1, 1): ch += [M((d*.05, .44, .23), (d*.4, .52, .1), .125, SKIN, .03, .8), M((d*.34, .5, -.12), (d*.16, .0, -.08), .13, SKIN, .03), M((d*.09, .26, .23), (d*.09, -.16, .17), .075, SKIN, .025, .7), M((d*.22, .22, .13), (d*.17, -.16, .08), .075, SKIN, .025)]
    ch += [E((0, .2, .33), (.075, .27, .12), DARK, .03, (0, 1, .12), True)]
    for i in range(6):          # the ribs have grown out through the skin and close over the hole
        y = .45-i*.095; w = .33-.018*i
        for d in (-1, 1): j = g.uniform(-.012, .012); ch += chain(bend((d*w, y+.06, .1), (d*(w*.72), y+.03+j, .33), (d*.035, y-.05+j, .335-.012*i), 8), .036, .007, SKIN if i % 2 else BONE, .035)
    T = []; ch += scatter(ch, 30, g, (.05, .17), ((-.6, .42, -.55), (.75, 1.0, .12)), taken=T); ch += scatter(ch, 60, g, (.02, .05), ((-.62, .38, -.55), (.78, 1.0, .2)), taken=T, gap=.85); ch += scatter(ch, 170, g, (.008, .02), ((-.62, .34, -.55), (.78, 1.0, .24)), taken=T, gap=.9, k=.008)
    P['Chest'] = (ch, .023)
    for d in (-1, 1): ch += [M((d*.3, .48-.0*i, .16), (d*.36, .1, .02), .05, SKIN, .012) for i in (0,)]+[M((d*(.36-.02*i), .3-.09*i, -.03), (d*(.2-.01*i), .2-.09*i, .2), .04, SKIN, .012) for i in range(3)]
    P['Pelvis'] = ([E((0, 0, 0), (.23, .17, .18), CLOTH), E((0, .13, 0), (.22, .14, .17)), M((0, .1, .12), (0, -.14, .1), .1, CLOTH, .05)]+[E((d*.11, -.05, -.08), (.13, .14, .13), CLOTH) for d in (-1, 1)], .024)
    P['Head'] = (face(1.3)+[C((0, -.12, -.12), (0, .06, -.01), .125, .1, MEAT, .05)]+[M((d*.09, -.16, -.06), (d*.08, .06, .02), .035, MEAT, .02) for d in (-1, 1)], .0115)
    # the arm that kept growing, .62 and .6 m
    up = [E((0, .0, 0), (.21, .22, .22)), C((0, 0, 0), (0, .62, 0), .15, .1), M((.02, .08, .08), (.0, .6, .07), .115, SKIN, .02), M((-.07, .06, -.03), (-.04, .58, -.05), .11, SKIN, .02), M((.09, .04, -.07), (.04, .56, -.05), .11, SKIN, .02)]
    T = []; up += scatter(up, 12, g, (.035, .09), ((-.3, -.25, -.3), (.3, .3, .3)), taken=T)+scatter(up, 60, g, (.009, .025), ((-.3, -.25, -.3), (.3, .36, .3)), taken=T, gap=.9, k=.01); P['ArmR'] = (up, .021)
    P['ForeR'] = ([E((0, 0, 0), (.12, .12, .125)), C((0, 0, 0), (0, .6, 0), .115, .085), M((.05, .0, .05), (.03, .46, .04), .115, SKIN, .02), M((-.07, .02, .03), (-.04, .5, .03), .11, SKIN, .02), M((.0, .02, -.07), (.0, .55, -.04), .1, SKIN, .02), *chain(bend((0, .04, -.1), (0, -.06, -.22), (0, -.2, -.25)), .055, .008, BONE), *chain(bend((.02, .2, -.12), (.02, .16, -.22), (.02, .06, -.27)), .04, .006, BONE)], .021)
    ha = [E((0, 0, 0), (.1, .09, .09)), E((0, .13, 0), (.155, .16, .085)), M((-.09, .02, .03), (-.1, .24, .02), .06, SKIN, .02), M((.09, .02, .03), (.1, .24, .02), .06, SKIN, .02), M((0, .02, -.05), (0, .26, -.04), .05, SKIN, .02)]
    for x, L in ((-.13, .9), (-.02, 1.05), (.1, .95)): ha += claw(bend((x, .22, 0), (x*1.5, .52*L, -.03), (x*1.35, .74*L, .24), 9), .056, .005, .55)
    ha += claw(bend((.12, .06, .04), (.32, .2, .08), (.25, .46, .26), 8), .055, .005, .5); P['HandR'] = (ha, .016)
    # and the one that did not, .33 and .3 m
    P['ArmL'] = ([E((0, 0, 0), (.12, .13, .12)), C((0, 0, 0), (0, .33, 0), .075, .055), M((0, .04, .035), (0, .3, .03), .058, SKIN, .015), M((0, .03, -.04), (0, .3, -.03), .058, SKIN, .015)], .018)
    P['ForeL'] = ([C((0, 0, 0), (0, .3, 0), .055, .038), M((.02, 0, .015), (.01, .2, .01), .048, SKIN, .015), M((-.025, .0, -.01), (-.01, .22, 0), .045, SKIN, .015), E((0, -.01, -.03), .042, SKIN)], .015)
    P['HandL'] = ([E((0, .05, 0), (.045, .06, .024)), C((0, -.02, 0), (0, .04, 0), .036, .036)]+sum([claw(bend((x, .09, 0), (x*1.5, .17, .0), (x*1.4, .21*L, .06), 7), .013, .003, .3) for x, L in ((-.033, .92), (-.011, 1.), (.011, 1.), (.033, .9))], [])+claw(bend((.035, .03, .01), (.08, .07, .02), (.075, .13, .045), 6), .014, .003, .3), .0105)
    # legs, .56 and .54 m
    P['Thigh'] = ([E((0, 0, 0), (.15, .15, .16), CLOTH), C((0, 0, 0), (0, .56, 0), .15, .09), M((.06, .03, .07), (.03, .54, .05), .105, SKIN, .02), M((-.06, .03, .07), (-.03, .55, .05), .105, SKIN, .02), M((.0, .02, -.08), (0, .52, -.05), .11, SKIN, .02), E((0, .56, .035), (.075, .085, .07))], .022)
    P['Shin'] = ([E((0, 0, 0), (.09, .09, .09)), C((0, 0, 0), (0, .54, 0), .085, .056), M((.035, .02, -.055), (.02, .36, -.03), .08, SKIN, .02), M((-.035, .02, -.055), (-.02, .34, -.03), .08, SKIN, .02), M((0, .02, .04), (0, .46, .02), .055, SKIN, .02)], .02)
    P['Foot'] = (human_foot(1.35), .0145)
    return P


def growth():
    g = np.random.default_rng(12); P = {}; Q = MEAT
    ch = [E((0, .02, 0), (.3, .32, .24), Q), E((0, .42, 0), (.46, .44, .34), Q), E((.12, .78, -.2), (.52, .36, .38), Q), E((.52, .74, -.02), (.4, .38, .36), Q), E((-.42, .62, -.06), (.27, .27, .26), Q), E((-.1, .7, .16), (.26, .2, .22), Q)]
    for d in (-1, 1): ch += [M((d*.09, .52, .3), (d*.5, .66, .12), .16, Q, .03, .75), M((d*.42, .6, -.16), (d*.2, .0, -.1), .17, Q, .03), M((d*.13, .3, .3), (d*.12, -.2, .2), .09, Q, .02, .7), M((d*.3, .28, .16), (d*.22, -.18, .1), .1, Q, .02), M((d*.12, .84, .02), (d*.46, .74, -.05), .13, Q, .03)]
    # ropes of flesh across it
    for a, b, c, r in (((.62, .55, .3), (.3, .32, .5), (-.12, .14, .3), .045), ((.7, .92, .12), (.3, 1.02, .22), (-.12, .86, .2), .05), ((.5, .5, .34), (.2, .55, .5), (-.2, .62, .34), .04), ((-.42, .4, .22), (-.3, .16, .36), (.05, -.05, .28), .04), ((.72, .62, -.2), (.5, .3, -.36), (.1, .1, -.26), .06), ((-.5, .66, -.2), (-.2, .4, -.46), (.12, .3, -.34), .055)): ch += chain(bend(a, b, c, 7), r, r*.6, Q, .03)
    # the mouth it opened in its own chest
    ch += [E((-.03, .22, .4), (.085, .3, .17), DARK, .03, (.1, 1, .1), True)]
    for i in range(9):
        y = -.03+i*.062; w = .05+.055*math.sin((i+.6)/9*math.pi)
        for d in (-1, 1): x = -.05+(y-.22)*.1+.03; ch += chain(bend((x+d*(w+.05), y, .345), (x+d*(w+.035), y, .43), (x+d*max(0, w-.055), y-.03, .425), 5), .019, .003, BONE, .012)
    # the eye
    ch += [E((.6, .74, .27), .205, MEAT, .03), E((.63, .73, .44), .15, DARK, .05, cut=True), E((.605, .735, .3), .158, EYE, .012)]+[M((.44, .83, .39), (.76, .87, .36), .055, MEAT, .03), M((.45, .62, .4), (.74, .59, .4), .045, MEAT, .03), M((.43, .8, .37), (.43, .64, .37), .045, MEAT, .03), M((.79, .85, .3), (.8, .62, .32), .045, MEAT, .03)]
    T = [(A(.61, .74, .3), .26)]; ch += scatter(ch, 15, g, (.03, .1), ((-.65, .3, -.6), (.95, 1.15, .2)), taken=T, gap=1.1, sink=.5, k=.04); ch += scatter(ch, 90, g, (.01, .028), ((-.65, .1, -.6), (.95, 1.15, .35)), taken=T, gap=.95, k=.01)
    # bones that wanted out
    for a, b, c, r in (((.5, 1.0, -.1), (.54, 1.16, -.16), (.5, 1.24, -.32), .075), ((.3, 1.05, -.2), (.3, 1.18, -.3), (.2, 1.2, -.46), .06), ((.72, .95, -.12), (.84, 1.05, -.2), (.86, 1.1, -.36), .06), ((.1, 1.02, -.3), (.05, 1.15, -.42), (-.08, 1.2, -.58), .042), ((-.5, .82, -.12), (-.62, .98, -.2), (-.62, 1.12, -.34), .04), ((-.36, .84, -.2), (-.4, .98, -.34), (-.36, 1.05, -.5), .035)): ch += [E(a, r*1.7, Q, .05)]+chain(bend(a, b, c, 7), r, .007, BONE, .02)
    P['Chest'] = (ch, .027)
    P['Pelvis'] = ([E((0, 0, 0), (.28, .21, .22), CLOTH), E((0, .16, 0), (.27, .17, .21), Q), M((0, .12, .15), (0, -.18, .12), .12, CLOTH, .05)]+[E((d*.13, -.06, -.1), (.16, .17, .16), CLOTH) for d in (-1, 1)], .028)
    P['Head'] = (face(1.35)+[C((0, -.16, -.14), (0, .06, -.01), .16, .11, Q, .05)]+[M((d*.1, -.2, -.05), (d*.085, .05, .03), .04, Q, .02) for d in (-1, 1)]+[E((.09, .19, -.02), (.09, .08, .1), Q, .03), E((.11, .11, .05), (.045, .05, .05), BOIL, .015)], .0125)
    up = [E((0, 0, 0), (.27, .28, .28), Q), C((0, 0, 0), (0, .72, 0), .19, .14, Q), M((.03, .08, .1), (0, .7, .09), .14, Q, .02), M((-.09, .06, -.03), (-.05, .68, -.05), .14, Q, .02), M((.11, .04, -.09), (.05, .66, -.06), .14, Q, .02), *chain(bend((.2, .1, .1), (.12, .4, .26), (-.1, .66, .12)), .045, .03, Q, .02), *chain(bend((-.18, .1, -.1), (-.2, .4, .06), (.0, .7, .15)), .04, .03, Q, .02)]
    T = []; up += scatter(up, 7, g, (.04, .085), ((-.4, -.2, -.4), (.4, .55, .4)), taken=T, gap=1.1); P['ArmR'] = (up, .026)
    P['ForeR'] = ([E((0, 0, 0), (.16, .16, .165), Q), C((0, 0, 0), (0, .68, 0), .15, .13, Q), M((.07, .0, .06), (.05, .56, .05), .15, Q, .02), M((-.1, .02, .04), (-.06, .62, .04), .145, Q, .02), M((0, .02, -.09), (.0, .66, -.05), .135, Q, .02), *chain(bend((.15, .05, .1), (.02, .3, .26), (-.14, .6, .1)), .04, .03, Q, .02), *chain(bend((0, .06, -.14), (0, -.1, -.32), (0, -.3, -.34)), .07, .008, BONE), *chain(bend((.03, .26, -.16), (.03, .2, -.32), (.03, .04, -.38)), .055, .007, BONE), *chain(bend((-.02, .44, -.14), (-.02, .4, -.26), (-.02, .28, -.32)), .04, .006, BONE)], .026)
    ha = [E((0, 0, 0), (.15, .13, .13), Q), E((0, .17, 0), (.22, .21, .12), Q)]+[M((x, .0, .02), (x*1.25, .32, .02), .075, Q, .02) for x in (-.14, 0, .14)]
    for x, L in ((-.19, .88), (-.065, 1.), (.07, 1.05), (.19, .92)): ha += claw(bend((x, .28, 0), (x*1.8, .8*L, -.14), (x*1.2, 1.22*L, .36), 12), .066, .004, .72)
    ha += claw(bend((.17, .06, .06), (.44, .22, .1), (.34, .56, .32), 10), .066, .005, .62); P['HandR'] = (ha, .02)
    P['ArmL'] = ([E((0, 0, 0), (.18, .19, .18), Q), C((0, 0, 0), (0, .5, 0), .12, .09, Q), M((0, .06, .06), (0, .47, .05), .1, Q, .02), M((.04, .04, -.06), (.02, .46, -.05), .095, Q, .02), M((-.05, .04, -.05), (-.02, .46, -.04), .09, Q, .02)], .023)
    P['ForeL'] = ([E((0, 0, 0), (.095, .1, .1), Q), C((0, 0, 0), (0, .46, 0), .09, .06, Q), M((.035, 0, .03), (.02, .34, .02), .08, Q, .02), M((-.04, .0, -.01), (-.02, .36, .0), .078, Q, .02), M((.0, .0, -.04), (.0, .4, -.02), .07, Q, .02)], .02)
    P['HandL'] = ([E((0, .07, 0), (.075, .09, .045), Q), C((0, -.03, 0), (0, .05, 0), .058, .058, Q)]+sum([claw(bend((x, .13, 0), (x*1.6, .27, -.02), (x*1.4, .36*L, .11), 8), .025, .004, .5) for x, L in ((-.055, .9), (-.018, 1.), (.02, 1.), (.057, .88))], [])+claw(bend((.055, .04, .02), (.13, .1, .03), (.12, .22, .09), 7), .025, .004, .5), .0135)
    P['Thigh'] = ([E((0, 0, 0), (.19, .19, .2), CLOTH), C((0, 0, 0), (0, .68, 0), .18, .115, Q), M((.07, .04, .09), (.035, .66, .06), .13, Q, .02), M((-.08, .04, .08), (-.035, .67, .06), .13, Q, .02), M((0, .02, -.1), (0, .63, -.06), .135, Q, .02), E((0, .68, .045), (.09, .1, .085), Q)], .027)
    P['Shin'] = ([E((0, 0, 0), (.115, .115, .115), Q), C((0, 0, 0), (0, .64, 0), .105, .07, Q), M((.045, .02, -.07), (.025, .44, -.04), .1, Q, .02), M((-.045, .02, -.07), (-.025, .42, -.04), .1, Q, .02), M((0, .02, .05), (0, .56, .025), .068, Q, .02), *chain(bend((0, .1, .1), (0, .0, .2), (0, -.1, .2)), .04, .006, BONE)], .025)
    P['Foot'] = (human_foot(1.7, MEAT), .018)
    # one joint of the things on its back, .34 m; four in a row, each smaller
    P['Coil'] = ([C((0, 0, 0), (0, .34, 0), .06, .048, Q), *[E((0, y, .0), (.062-.004*i, .03, .062-.004*i), Q, .015) for i, y in enumerate((.05, .13, .21, .29))], *[E((.0, y, .055), (.016, .02, .012), BOIL, .006) for y in (.09, .17, .25)]], .018)
    P['Sting'] = ([C((0, 0, 0), (0, .16, 0), .06, .05, Q), *chain(bend((0, .12, 0), (0, .34, -.02), (0, .5, .14), 8), .042, .004, BONE)], .016)
    for i, z in enumerate((1.15, .92, .736)): P['Coil%d' % (i+1)] = (sized(P['Coil'][0], z), .018*z)       # the game is not asked to scale anything
    P['Sting'] = (sized(P['Sting'][0], .589), .0105); del P['Coil']
    return P


class Look:
    def __init__(s, kind, part): s.kind, s.part = kind, part; s.over = s.cover if kind == 'Growth' or part in ('Thigh', 'Pelvis') else None

    def cover(s, P, W):         # what is left of its trousers
        P = P/ZOOM[s.kind]
        if s.kind == 'Growth' and s.part not in ('HandR', 'Coil1', 'Coil2', 'Coil3', 'Sting'):       # skin that has not torn yet
            big = s.part in ('ArmR', 'ForeR'); t = (ss(fbm(P/.2+60, 3)*.8+fbm(P/.03+4, 2)*.2+(.05 if s.part in ('ArmL', 'ForeL', 'HandL', 'Shin', 'Foot') else -.07 if big else 0), .485, .53)*W[:, MEAT]); W = W.copy(); W[:, MEAT] -= t; W[:, SKIN] += t
        if s.part not in ('Thigh', 'Pelvis'): return W
        edge = {'Thigh': .27 if s.kind == 'Brute' else .5, 'Pelvis': -.08}[s.part]; y = P[:, 1] if s.part == 'Thigh' else -P[:, 1]; a = np.arctan2(P[:, 0], P[:, 2]); on = ss(edge+(.13 if s.part == 'Thigh' else .04)*(np.sin(a*3+1)*.4+(fbm(P/.05, 2)-.5)*2.4)-y, 0, .006)[:, None]
        W = W*(1-on); W[:, CLOTH] += on[:, 0]; return W

    def colour(s, P, W, h, vein, ao, near, pr):
        P = P/ZOOM[s.kind]; big, mid, fine = fbm(P/.33+3, 2), fbm(P/.09+8, 3), noise(P/.007); mix = lambda a, b, t: np.array(a, F)*(1-t[:, None])+np.array(b, F)*t[:, None]; hulk = s.kind == 'Brute'; cav = ss(h, .001, .009)
        skin = mix((84, 78, 68), (152, 136, 114), ss(mid, .25, .75)); sore = ss(big*.6+mid*.4, .42, .7)*.75; skin = skin*(1-sore[:, None])+mix((96, 44, 40), (128, 82, 68), fine)*sore[:, None]; rot = ss(fbm(P/.2+50, 3), .52, .75)*.6; skin = skin*(1-rot[:, None])+np.array((58, 60, 46), F)*rot[:, None]; skin = skin*(.8+.25*cav+.1*fine)[:, None]; skin = skin*(1-.35*vein[:, None])+np.array((62, 58, 74), F)*.35*vein[:, None]
        meat = mix((44, 10, 14), (126, 44, 42), cav*.65+.35*mid); pale = ss(fbm(P/.26+77, 3), .47, .66)*.75; meat = meat*(1-pale[:, None])+mix((92, 40, 52), (172, 112, 104), cav*.6+.4*mid)*pale[:, None]; bruise = ss(fbm(P/.17+90, 2), .55, .75)*.6; meat = meat*(1-bruise[:, None])+np.array((48, 18, 34), F)*bruise[:, None]; fat = ss(ridge(P/.12+4, 2), .72, .9)*ss(mid, .35, .7)*(.65 if not hulk else .3); meat = meat*(1-fat[:, None])+np.array((196, 158, 132), F)*fat[:, None]; meat = meat*(1-.35*vein[:, None])+np.array((58, 14, 40), F)*.35*vein[:, None]
        if hulk: meat = meat*.75+np.array((96, 72, 62), F)*.25
        bone = mix((112, 92, 62), (214, 200, 166), ss(mid, .2, .75)); bone = bone*(.82+.18*fine[:, None])
        boil = mix((186, 150, 106), (204, 170, 128), mid)*.86 if hulk else mix((128, 74, 56), (186, 140, 92), mid); red = np.clip(ss(fbm(P/.05+2, 3), .42, .8)*.7+ss(ridge(P/.05+3, 2), .8, .95)*.4, 0, .85); boil = boil*(1-red[:, None])+np.array((140, 48, 40), F)*red[:, None]
        cloth = mix((36, 38, 42), (66, 66, 66), mid); stain = ss(big, .45, .7)*.7; cloth = cloth*(1-stain[:, None])+np.array((52, 18, 14), F)*stain[:, None]
        dark = mix((14, 2, 3), (52, 8, 8), mid); eye = np.zeros((len(P), 3), F)+A(176, 160, 116)
        if s.part == 'Chest' and not hulk:      # iris, slit and blood vessels
            c = A(.61, .742, .315); d = S.unit(P-c); look = S.unit(A(.1, -.05, 1)); u = np.arccos(np.clip(d@look, -1, 1)); side = np.abs(d[:, 0]-look[0]*(d@look)); a = np.arctan2(d[:, 1], d[:, 0]); white = mix((196, 172, 112), (126, 58, 40), ss(u, .5, 1.05)); v = ss(ridge(P/.045+fbm(P/.05, 2)[:, None]*1.2, 3), .72, .9)*ss(u, .45, .8); white = white*(1-v[:, None]*.8)+np.array((130, 16, 10), F)*v[:, None]*.8
            ir = mix((255, 150, 20), (150, 26, 4), ss(u, .1, .5)); ir = ir*(.75+.5*noise(np.stack([a*9, u*2, u*0], 1))[:, None]); t = ss(u, .46, .52)[:, None]; eye = ir*(1-t)+white*t; slit = ss(u+.1*(noise(P/.02)-.5), .15, .2)[:, None]; eye = eye*slit+4*(1-slit)
        L = {SKIN: skin, MEAT: meat, BONE: bone, BOIL: boil, EYE: eye, DARK: dark, CLOTH: cloth}; c = sum(W[:, k:k+1]*v for k, v in L.items()); blood = (ss(fbm(P/.14+31, 3)*.75+fbm(P/.02, 2)*.25, .5, .72)*(.75 if not hulk else .5)*(1-W[:, EYE])*(1-.6*W[:, BOIL]))
        c = c*(1-blood[:, None])+np.array((64, 6, 6), F)*blood[:, None]; glow = W[:, EYE:EYE+1]; c = c*((.3+.7*ao**1.3)[:, None]*(1-glow)+glow)
        wet = np.clip(.22*W[:, SKIN]+.5*W[:, MEAT]+.35*W[:, BONE]+.8*W[:, BOIL]+1*W[:, EYE]+.7*W[:, DARK]+.05*W[:, CLOTH]+.4*blood+.12*(mid-.5), 0, 1); return np.clip(c*1.08, 0, 255), wet


SHAPES = {'Brute': hulk, 'Growth': growth}
ZOOM = {'Brute': 1.12, 'Growth': 1.15}      # also in DFB_Giants.c (Grow)
_done = {}


def _mesh(j): return S.mesh(*j)


def build(kind, n=2048, png=None):
    """meshes with texture coordinates, and the three pictures"""
    if kind in _done: return _done[kind]
    z = ZOOM[kind]; parts = {k: (sized(q, z), h*(1 if len(q) > 60 else z)) for k, (q, h) in SHAPES[kind]().items()}; names = list(parts)
    with multiprocessing.Pool(4) as pool:
        meshes = pool.map(_mesh, [parts[k] for k in names], chunksize=1); C_ = [S.charts(*m) for m in meshes]; sizes = []; org = []
        boost = lambda k: 1.7 if k == 'Head' else 1.
        for k, (P, N, Q), cs in zip(names, meshes, C_):
            for f, T, B in cs: v = P[Q[f]].reshape(-1, 3)*boost(k); u = np.stack([v@T, v@B], 1); org.append(u.min(0)); sizes.append(tuple(u.max(0)-u.min(0)))
        scale, at = S.pack(sizes, n, 3); jobs = []; out = {}; i = 0; frames = []
        for k, (P, N, Q), cs in zip(names, meshes, C_):
            fs = []; ax = []; uvq = np.zeros((len(Q), 4, 2), F)
            for f, T, B in cs: v = P[Q[f]]*boost(k); uv = (np.stack([v@T, v@B], -1)-org[i])*scale+np.array(at[i]); uvq[f] = uv; fs.append((Q[f], uv)); ax.append((T, B)); i += 1
            jobs.append((parts[k][0], P, N, fs, scale, n, Look(kind, k))); _, W, _ = zip(*[(0, w, 0) for w in [glow_of(parts[k][0], P, kind == 'Growth')]]); out[k] = (P, N, Q, uvq/n, W[0][Q].mean(1) > .5); frames.append(ax)
        order = sorted(range(len(jobs)), key=lambda q: -len(jobs[q][1])); done = pool.map(S.bake, [jobs[q] for q in order], chunksize=1)
    col = np.zeros((n, n, 3), F); nm = np.zeros((n, n, 3), F); nm[...] = (128, 128, 255); raw = np.zeros((n, n, 3), F); wet = np.zeros((n, n), F); full = np.zeros((n, n), bool)
    for q, (y, x, t, (c, no, w)) in zip(order, done):
        P, N, Q = meshes[q]; Tn = np.stack([a[0] for a in frames[q]])[t]; Bn = np.stack([a[1] for a in frames[q]])[t]; base = smooth(P, N, Q, out[names[q]][3]*n, n)[y, x]; Tt = S.unit(Tn-(Tn*base).sum(1, keepdims=True)*base); Bt = S.unit(Bn-(Bn*base).sum(1, keepdims=True)*base-(Bn*Tt).sum(1, keepdims=True)*Tt)
        v = np.stack([(no*Tt).sum(1), (no*Bt).sum(1), np.maximum((no*base).sum(1), .15)], 1); v = S.unit(v); nm[y, x] = v*127+128; raw[y, x] = no; col[y, x] = c; wet[y, x] = w; full[y, x] = True
    for _ in range(6):          # carry the borders outwards, or the seams show
        g = ~full
        for dy, dx in ((0, 1), (0, -1), (1, 0), (-1, 0)):
            s = np.roll(full, (dy, dx), (0, 1)) & g
            for a in (col, nm, wet): a[s] = np.roll(a, (dy, dx), (0, 1))[s]
            full = full | s; g = ~full
    col[~full] = col[full].mean(0); _done[kind] = (out, col, nm, wet, scale, raw); return _done[kind]


def smooth(P, N, Q, uv, n):
    o = np.zeros((n, n, 3), F); m = np.zeros((n, n), bool); S.raster(np.concatenate([uv[:, [0, 1, 2]], uv[:, [0, 2, 3]]]), N[np.concatenate([Q[:, [0, 1, 2]], Q[:, [0, 2, 3]]])], n, o, m); return S.unit(o)


def glow_of(prims, P, boils):
    w = np.zeros(len(P), F)
    for o in S.cells(P, .2): ids = S.near_prims(prims, P[o], .06); _, W, _ = S.field([prims[i] for i in ids], P[o], True); w[o] = W[:, EYE]+W[:, BOIL]*boils
    return w


# ---------------------------------------------------------------- into the mod
GLOW = {'Brute': ('0.3,0.26,0.12,1', None), 'Growth': ('0.5,0.3,0.1,1', '3.2,1.1,0.2,1')}       # eyes and growths: always, and while it roars


def cached(kind):
    """the finished shape and pictures, kept as long as the recipe is the same"""
    import hashlib, pickle
    here = os.path.dirname(os.path.abspath(__file__)); key = hashlib.md5(b''.join(open(os.path.join(here, f), 'rb').read() for f in ('beasts.py', 'sculpt.py'))).hexdigest()[:12]; d = os.path.join(here, '.texcache'); os.makedirs(d, exist_ok=True); f = os.path.join(d, 'beast_%s_%s.pkl' % (kind, key))
    if not os.path.exists(f): pickle.dump(build(kind), open(f, 'wb'), protocol=4)
    return pickle.load(open(f, 'rb'))


def models(save):
    from p3d import Model
    for kind in SHAPES:
        co = 'DFB\\data\\dfb_%s' % kind.lower()
        for name, (P, N, Q, uv, glow) in cached(kind)[0].items():
            m = Model(); v = m.v; P_, N_ = P.astype(float), N.astype(float); v.pts = [tuple(p) for p in P_.tolist()]; v.nor = [tuple(q) for q in N_.tolist()]; fs = set()
            for i, q in enumerate(Q.tolist()):
                d = (0, 1, 2), (0, 2, 3)
                if np.sum((P_[q[0]]-P_[q[2]])**2) > np.sum((P_[q[1]]-P_[q[3]])**2): d = (0, 1, 3), (1, 2, 3)
                for t in d:
                    a, b, c = (q[k] for k in t); n = np.cross(P_[b]-P_[a], P_[c]-P_[a])
                    if n@n < 1e-14: continue
                    if n@(N_[a]+N_[b]+N_[c]) < 0: t = t[::-1]
                    if glow[i]: fs.add(len(v.faces))
                    v.faces.append(([(q[k], q[k], float(uv[i, k, 0]), float(uv[i, k, 1])) for k in t], co+'_co.paa', co+('_glow.rvmat' if glow[i] else '.rvmat'), [(.5, .5)]*3))
            if fs: v.sel['glow'] = ({k[0] for f in fs for k in v.faces[f][0]}, fs)
            save(m, kind+name, ['glow'] if fs else [], 'beast')


def textures(out):
    import textures as T
    for kind in SHAPES:
        _, col, nm, wet, *_ = cached(kind); k = kind.lower(); p = lambda n: os.path.join(out, 'dfb_%s%s' % (k, n)); n = col.shape[0]
        T.paa(col, p('_co.paa')); st = np.zeros((n, n, 4), np.float32); st[..., 1] = nm[..., 1]; st[..., 2] = nm[..., 2]; st[..., 3] = 255-nm[..., 0]; T.paa(st, p('_nohq.paa'), swizzle=(5, 4, 2, 3))
        w = T.small(wet*255, 1024); q = np.full((1024, 1024, 3), 255, np.float32); q[..., 1] = 30+w*.8; q[..., 2] = 60+w*.7; T.paa(q, p('_smdi.paa')); T.rvmat(p('.rvmat'), k, spec=.8, power=140)
        for tail, e in zip(('_glow', '_hot'), GLOW[kind]):
            if e: T.rvmat(p(tail+'.rvmat'), k, emis=e, spec=1, power=200)


if __name__ == '__main__': textures(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'DFB', 'data'))
