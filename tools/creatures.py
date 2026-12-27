"""Bodies of the three mutants, in loose pieces that DFB_Mutants.c hangs on the bones of a hidden infected (or, for the
crawler, moves along the walls). Every piece starts at the bone it belongs to: +Y runs along the bone, +Z is the front."""
import math
from p3d import Model
from kit import box, cyl, tube, tx


def shrink(m, pts, r0, r1, t, n=7):
    """a tube that gets thinner, in one stretch per pair of points"""
    k = len(pts)-1
    for i in range(k): tube(m, [pts[i], pts[i+1]], r0+(r1-r0)*(i+.5)/k, t, n)


def ball(m, c, r, t, seed=1, rough=.1, n=10, k=7, sels=()): m.v.blob(c, r if isinstance(r, tuple) else (r, r, r), *tx(t), seed=seed, n=n, m=k, rough=rough, sels=sels)
def long_bone(m, L, r, a, b):       # a shaft with two knuckles at each end
    tube(m, [(0, .01, 0), (r*.35, L*.3, r*.5), (r*.35, L*.65, r*.5), (0, L-.01, 0)], r, 'bone', 8)
    for y, q in ((0, a), (L, b)): [ball(m, (x*q*.55, y, 0), q, 'bone', 3+int(x)) for x in (-1, 1)]


def skull(m):
    ball(m, (0, .125, -.012), (.074, .082, .094), 'bone', 2, .03, 18, 12); ball(m, (0, .06, .05), (.054, .05, .042), 'bone', 5, .06, 14, 9)
    for x in (-1, 1):
        ball(m, (x*.031, .087, .073), (.021, .019, .021), 'void', 1, .02); tube(m, [(x*.05, .068, .066), (x*.069, .07, .035), (x*.071, .075, .0)], .008, 'bone', 6)       # eye sockets, cheekbones
        ball(m, (x*.031, .11, .074), (.026, .008, .014), 'bone', 4, .05); tube(m, [(x*.062, .055, .0), (x*.056, .005, .02), (x*.03, -.012, .075), (0, -.014, .083)], .0105, 'bone', 6)     # brows, jaw
    ball(m, (0, .052, .088), (.011, .017, .01), 'void', 1, .02)
    for y0, y1, z in ((.012, .029, .088), (-.008, .008, .083)):
        for k in range(8): a = (k-3.5)*.2; x = math.sin(a)*.043; zz = z-(1-math.cos(a))*.055; box(m, (x-.0036, y0, zz-.006), (x+.0036, y1, zz+.004), 'bone', .001)
    for k in range(3): cyl(m, (0, -.05+k*.022, -.02), .017, .016, 'y', 'bone', 8)


def ribs(m):        # 42 cm from the first lumbar vertebra to the neck
    for k in range(13):
        y = .01+k*.032; cyl(m, (0, y, -.055), .017, .024, 'y', 'bone', 8, .02); cyl(m, (0, y+.008, -.07), .006, -.032, 'z', 'bone', 5, .002)
    for k in range(9):
        y = .36-k*.036; w = .075+.06*math.sin((k+1.5)/9*2.3); d = .085+.015*math.sin(k/8*3); fall = .035+.004*k; end = 1 if k < 7 else .62
        for s in (-1, 1):
            P = []
            for i in range(9): a = i/8*math.pi*.93*end; P.append((s*(.012+w*math.sin(a)), y-fall*math.sin(a*.5)*1.4+(.02 if i > 6 and k > 3 else 0), -.055+d*(1-math.cos(a))*.86))
            tube(m, P, .0072, 'bone', 6)
    box(m, (-.018, .13, .088), (.018, .33, .1), 'bone', .005); box(m, (-.03, .3, .083), (.03, .345, .098), 'bone', .006)
    for s in (-1, 1):
        tube(m, [(s*.02, .345, .085), (s*.09, .375, .06), (s*.165, .385, .0)], .0085, 'bone', 7); ball(m, (s*.095, .3, -.088), (.045, .068, .009), 'bone', 7, .1, 12, 8); tube(m, [(s*.06, .335, -.095), (s*.16, .375, -.03)], .008, 'bone', 6)


def pelvis(m):      # 20 cm up to the ribs
    ball(m, (0, .0, -.05), (.042, .06, .022), 'bone', 6, .1)
    for k in range(6): cyl(m, (0, .05+k*.032, -.05), .019, .024, 'y', 'bone', 8, .022)
    for s in (-1, 1):
        P = [(s*.03, .035, -.06), (s*.075, .075, -.045), (s*.12, .07, .0), (s*.125, .03, .035), (s*.095, -.02, .045), (s*.05, -.05, .06), (s*.01, -.045, .065)]
        tube(m, P, .013, 'bone', 7); ball(m, (s*.085, .03, -.015), (.04, .045, .014), 'bone', 8, .1); ball(m, (s*.085, -.03, .01), .024, 'bone', 3); tube(m, [(s*.085, -.035, .0), (s*.06, -.085, .005), (s*.02, -.055, .055)], .009, 'bone', 6)


def hand(m):
    for k in range(4):
        x = (k-1.5)*.018; L = (.062, .07, .066, .052)[k]; tube(m, [(x*.6, .01, 0), (x, .07, .0)], .0058, 'bone', 5); tube(m, [(x, .076, .0), (x*1.15, .076+L*.5, .008), (x*1.15, .076+L, .028)], .0048, 'bone', 5); ball(m, (x, .073, 0), .0075, 'bone')
    tube(m, [(.015, .015, .0), (.045, .05, .012), (.052, .085, .022)], .006, 'bone', 5); ball(m, (0, .005, 0), (.022, .016, .012), 'bone', 4, .15)


def foot(m):        # +Y runs to the toes, +Z is up
    ball(m, (0, -.03, -.045), (.022, .035, .024), 'bone', 5); ball(m, (0, .02, -.025), (.024, .035, .02), 'bone', 6)
    for k in range(5): x = (k-2)*.014; tube(m, [(x*.6, .03, -.025), (x, .1, -.045), (x*1.2, .165-abs(k-1)*.008, -.058)], .0068, 'bone', 5)


def lump(parts, t, spikes=()):
    def f(m):
        for i, (c, r, q) in enumerate(parts): ball(m, c, r, t, 11+i*3, q, 18, 12)
        for a, b, r in spikes: shrink(m, [a, tuple((a[i]+b[i])/2 for i in range(3)), b], r, r*.25, 'bone', 7)
    return f


def crawler_body(m):        # +Z is the head, +Y away from the wall
    s = ('glow',)
    def B(c, r, seed, q=.12, n=18, k=12): ball(m, c, r, 'crawl', seed, q, n, k, s)
    B((0, 0, .08), (.13, .095, .2), 3); B((0, -.005, -.13), (.085, .07, .14), 5); B((0, .03, -.36), (.15, .125, .2), 8, .2); B((0, .01, .29), (.05, .045, .09), 4)
    B((0, .03, .42), (.066, .062, .105), 6, .06); B((0, -.02, .45), (.045, .022, .08), 7, .06)
    for k in range(8): z = .24-k*.1; y = .085-.02*abs(k-2)*.4+(.05 if k > 4 else 0); shrink(m, [(0, y-.02, z), (0, y+.035, z-.03), (0, y+.06, z-.075)], .014, .003, 'bone', 6)
    for x in (-1, 1):
        for z, y in ((.485, .052), (.455, .075), (.42, .088)): m.v.blob((x*.034, y, z), (.0095,)*3, *tx('sac'), seed=1, n=8, m=6, rough=0, sels=('sac',))
        shrink(m, [(x*.03, .0, .5), (x*.045, -.01, .56), (x*.012, -.02, .6)], .01, .003, 'bone', 6)
        for k, (z, y, r) in enumerate(((-.3, .115, .036), (-.39, .125, .042), (-.47, .09, .03), (.02, .075, .02), (.13, .07, .018))): m.v.blob((x*(.05+.012*(k % 2)), y, z), (r, r*.8, r), *tx('sac'), seed=2, n=10, m=7, rough=.08, sels=('sac',))


def crawler_limb(m):        # shoulder at the origin, reaches out along +X
    s = ('glow',); T = ('crawl',)
    ball(m, (.01, 0, 0), .05, 'crawl', 4, .1, 10, 7, s); shrink(m, [(0, 0, 0), (.17, .15, 0), (.33, .2, 0)], .036, .026, 'crawl', 8); ball(m, (.335, .2, 0), .033, 'crawl', 5, .1, 10, 7, s)
    shrink(m, [(.335, .2, 0), (.45, .0, 0), (.55, -.22, 0)], .025, .015, 'crawl', 8)
    for a in (-.8, -.25, .3, .85): shrink(m, [(.55, -.21, 0), (.55+.06*math.cos(a), -.255, .07*math.sin(a)), (.55+.1*math.cos(a), -.295, .115*math.sin(a))], .011, .003, 'bone', 6)


PIECES = {'BoneSkull': skull, 'BoneRibs': ribs, 'BonePelvis': pelvis, 'BoneHand': hand, 'BoneFoot': foot,
          'BoneArm': lambda m: long_bone(m, .28, .0125, .021, .019), 'BoneThigh': lambda m: long_bone(m, .42, .0165, .026, .026),
          'BoneFore': lambda m: (tube(m, [(-.012, 0, 0), (-.018, .13, 0), (-.012, .26, 0)], .009, 'bone', 7), tube(m, [(.012, .01, 0), (.022, .13, 0), (.012, .26, 0)], .0085, 'bone', 7), ball(m, (0, 0, 0), (.022, .016, .016), 'bone'), ball(m, (0, .26, 0), (.02, .012, .012), 'bone')),
          'BoneShin': lambda m: (tube(m, [(-.006, 0, 0), (-.008, .2, .008), (-.004, .42, 0)], .0145, 'bone', 8), tube(m, [(.026, .02, -.012), (.03, .2, -.014), (.022, .42, -.004)], .0068, 'bone', 6), ball(m, (0, 0, 0), (.032, .02, .024), 'bone'), ball(m, (0, .42, 0), (.027, .016, .02), 'bone'), ball(m, (0, .0, .034), (.018, .021, .01), 'bone')),
          'BruteHump': lump((((0, .03, -.12), (.3, .2, .19), .22), ((-.24, .02, -.04), (.17, .16, .15), .2), ((.24, .04, -.04), (.18, .17, .15), .2)), 'hide', [((-.08, .16, -.2), (-.1, .3, -.3), .022), ((.07, .17, -.22), (.12, .33, -.3), .024), ((.2, .12, -.14), (.28, .27, -.2), .019), ((-.24, .1, -.12), (-.35, .24, -.16), .019), ((0, .02, -.29), (.01, .1, -.42), .02)]),
          'BruteGut': lump((((0, .08, .05), (.27, .27, .24), .16), ((0, .3, .06), (.27, .16, .19), .14)), 'hide'), 'BruteArm': lump((((0, .13, 0), (.115, .2, .12), .2),), 'hide'),
          'BruteFore': lump((((0, .11, 0), (.1, .17, .1), .16), ((0, .33, .02), (.1, .115, .095), .24)), 'hide', [((.03, .4, .05), (.04, .49, .09), .012), ((-.03, .4, .05), (-.05, .48, .09), .012)]),
          'BruteThigh': lump((((0, .17, 0), (.14, .27, .15), .15),), 'hide'), 'CrawlerBody': crawler_body, 'CrawlerLimb': crawler_limb}


def creatures(save):
    for n, f in PIECES.items(): m = Model(); f(m); save(m, n, ['glow', 'sac'] if n.startswith('Crawler') else [], 'crawl' if n.startswith('Crawler') else 'piece')
