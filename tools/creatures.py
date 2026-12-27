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
        for a, b, r in spikes: shrink(m, [tuple(a[i]+(b[i]-a[i])*k/6+(.02*math.sin(k/6*math.pi) if i == 1 else 0) for i in range(3)) for k in range(7)], r*1.25, r*.12, 'bone', 7)
    return f


def brute_head(m, t='hide', sels=()):         # sunk between the shoulders, all jaw
    H = lambda c, r, seed, q=.1: ball(m, c, r, t, seed, q, 20, 14, sels)
    H((0, .15, .03), (.115, .115, .135), 3, .08); H((0, .035, .095), (.135, .08, .11), 9, .1); H((0, -.05, -.02), (.21, .13, .17), 6)
    for x in (-1, 1):
        H((x*.05, .178, .145), (.055, .02, .03), 4); ball(m, (x*.046, .143, .15), (.024, .014, .016), 'void', 1, .02); H((x*.11, .06, .06), (.045, .06, .07), 7)
        shrink(m, [(x*.07, .02, .19), (x*.082, .06, .215), (x*.078, .1, .225), (x*.07, .13, .22)], .015, .003, 'bone', 7)
    ball(m, (0, .062, .185), (.075, .026, .026), 'void', 2, .04); ball(m, (0, .115, .165), (.022, .016, .014), 'void', 3, .04)
    for k in range(8): x = (k-3.5)*.018; z = .208-abs(k-3.5)*.005; shrink(m, [(x, .088, z), (x, .072, z+.004), (x, .054, z+.004)], .008, .002, 'bone', 5); shrink(m, [(x+.008, .034, z), (x+.008, .05, z+.003), (x+.008, .07, z+.002)], .008, .002, 'bone', 5)


def brute_fist(m):
    ball(m, (0, .06, 0), (.12, .11, .095), 'hide', 8, .16, 14, 10)
    for k in range(4): x = (k-1.5)*.052; tube(m, [(x, .12, .0), (x*1.1, .19, .025), (x*1.1, .2, .085)], .03, 'hide', 8); ball(m, (x*1.1, .19, .02), .035, 'hide', 4+k); shrink(m, [(x*1.1, .2, .09), (x*1.1, .19, .12), (x*1.1, .165, .145)], .014, .003, 'bone', 6)
    tube(m, [(.09, .05, .02), (.13, .11, .05), (.1, .15, .095)], .03, 'hide', 8)


def brute_foot(m):         # +Y runs to the toes, +Z is up
    ball(m, (0, .03, -.02), (.095, .15, .062), 'hide', 5, .12, 14, 10)
    for k in range(4): x = (k-1.5)*.048; ball(m, (x, .165-abs(k-1)*.012, -.045), (.028, .05, .028), 'hide', 6+k)


# ---- the Growth: whatever was in lab B, and everybody it has met. All of its flesh is 'glow', it burns from inside when it roars
def F(m, c, r, seed, q=.2, n=20, k=14): ball(m, c, r, 'flesh', seed, q, n, k, ('glow',))
def swallowed(m, c, r, up=.3):      # a head that has not gone under yet, mouth wide open
    x, y, z = c; ball(m, c, (r*.8, r, r*.85), 'bone', 3, .06, 14, 10); F(m, (x, y+r*.55, z-r*.45), (r*1.05, r*.8, r*.8), 5, .3, 12, 8); F(m, (x, y-r*1.25, z-r*.3), (r*1.1, r*.5, r*.9), 6, .3, 12, 8)
    for s in (-1, 1): ball(m, (x+s*r*.32, y+r*.12, z+r*.72), (r*.2, r*.22, r*.18), 'void', 1, .02)
    ball(m, (x, y-r*.55, z+r*.62), (r*.3, r*.42, r*.28), 'void', 2, .02)


def growth_back(m):
    for i, (c, r) in enumerate((((0, .5, -.38), (.6, .68, .48)), ((-.46, .72, -.24), (.4, .48, .38)), ((.48, .34, -.16), (.44, .4, .38)), ((.12, 1.02, -.32), (.36, .34, .34)), ((0, .05, -.05), (.46, .32, .28)), ((-.62, .22, -.12), (.26, .26, .26)))): F(m, c, r, 21+i*4, .26, 24, 16)
    swallowed(m, (-.42, 1.0, .1), .125); swallowed(m, (.55, .62, .2), .12); swallowed(m, (.14, 1.18, .0), .11); swallowed(m, (-.72, .42, .1), .1)
    for a, b, c, r in (((-.3, 1.0, -.6), (-.55, 1.5, -.75), (-.9, 1.62, -.5), .07), ((.25, 1.1, -.55), (.45, 1.65, -.8), (.8, 1.72, -.7), .075), ((.55, .5, -.45), (1.0, .8, -.75), (1.2, 1.2, -.7), .06), ((-.65, .5, -.4), (-1.05, .6, -.7), (-1.2, .95, -.8), .055)):
        shrink(m, [tuple((1-k/8)**2*a[i]+2*k/8*(1-k/8)*b[i]+(k/8)**2*c[i] for i in range(3)) for k in range(9)], r, .008, 'flesh', 8)
    for a, b in (((-.12, .9, -.7), (-.2, 1.1, -1.0)), ((.2, .6, -.78), (.28, .75, -1.1)), ((-.35, .4, -.72), (-.5, .5, -1.0))): shrink(m, [tuple(a[i]+(b[i]-a[i])*k/5 for i in range(3)) for k in range(6)], .045, .005, 'bone', 7)


def growth_maw(m):          # the chest has opened, top to bottom
    F(m, (0, .08, -.02), (.44, .44, .34), 3, .16, 24, 18); F(m, (-.3, -.14, .04), (.24, .22, .24), 8); F(m, (.32, .28, .02), (.22, .24, .24), 9)
    ball(m, (0, .1, .3), (.12, .36, .06), 'void', 2, .03, 14, 12)
    for s in (-1, 1):
        for k in range(6): F(m, (s*(.09+.055*math.sin((k+.5)/6*math.pi)), -.23+k*.13, .32), (.06, .085, .07), 4+k, .15, 12, 8)
        for k in range(9): y = -.21+k*.078; w = .055+.06*math.sin((k+.7)/9.4*math.pi); shrink(m, [(s*(w+.03), y, .36), (s*(w-.02), y-.01, .4), (s*(w-.075), y-.03, .4)], .016, .003, 'bone', 6)


def growth_lash(m):         # no arm any more on this side
    F(m, (0, .1, 0), (.12, .18, .12), 7, .2, 14, 10)
    for j, (dx, dz, L) in enumerate(((.1, .06, 1.0), (-.1, .1, .85), (.02, -.1, .95), (-.05, .16, .7), (.16, -.04, .65))):
        shrink(m, [(dx*(.4+2.2*k/10), .12+L*k/10*(1-.25*(k/10)**2), dz*(.4+1.4*k/10)+.09*math.sin(k*.9+j*1.7)*k/10) for k in range(11)], .06, .006, 'flesh', 8)


def growth_foot(m):         # +Y runs to the toes, +Z is up
    F(m, (0, .03, .0), (.16, .19, .1), 5, .15, 16, 10)
    for k in range(7): a = k/7*6.283+.3; c, s = math.cos(a), math.sin(a); shrink(m, [(c*.1, .03+s*.12, .02), (c*.22, .03+s*.24, -.05), (c*.33, .03+s*.35, -.085)], .05, .012, 'flesh', 7)


def flesh(parts, spikes=(), strands=0):
    def f(m):
        for i, (c, r) in enumerate(parts): F(m, c, r, 31+i*5, .22)
        for a, b, r in spikes: shrink(m, [tuple(a[i]+(b[i]-a[i])*k/5 for i in range(3)) for k in range(6)], r, r*.12, 'bone', 7)
        for k in range(strands): a = k/strands*6.283; r = parts[0][1][0]; tube(m, [(math.cos(a+y*4)*r*.95, y*.42, math.sin(a+y*4)*r*.95) for y in (0, .25, .5, .75, 1)], .022, 'flesh', 6)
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


PIECES = {'GrowthBack': growth_back, 'GrowthMaw': growth_maw, 'GrowthFace': lambda m: brute_head(m, 'flesh', ('glow',)), 'GrowthLash': growth_lash, 'GrowthFoot': growth_foot,
          'GrowthArm': flesh((((0, .13, 0), (.23, .3, .22)), ((.06, -.02, .04), (.2, .2, .2)))), 'GrowthFore': flesh((((0, .12, 0), (.2, .26, .2)),), (((.1, .1, -.14), (.18, .0, -.34), .03),)),
          'GrowthClub': flesh((((0, .12, 0), (.27, .27, .25)), ((.08, .28, .05), (.2, .17, .2))), (((0, .3, .1), (.02, .62, .22), .045), ((.18, .28, 0), (.42, .5, .02), .04), ((-.16, .25, .05), (-.36, .48, .12), .04), ((.05, .15, .2), (.08, .2, .45), .035), ((.08, .3, -.12), (.12, .58, -.26), .035))),
          'GrowthThigh': flesh((((0, .18, 0), (.2, .32, .21)), ((.05, .02, -.04), (.2, .2, .2))), (), 4), 'GrowthShin': flesh((((0, .16, 0), (.15, .24, .16)), ((0, .36, .01), (.13, .14, .14))), (), 4),
          'BoneSkull': skull, 'BoneRibs': ribs, 'BonePelvis': pelvis, 'BoneHand': hand, 'BoneFoot': foot,
          'BoneArm': lambda m: long_bone(m, .28, .0125, .021, .019), 'BoneThigh': lambda m: long_bone(m, .42, .0165, .026, .026),
          'BoneFore': lambda m: (tube(m, [(-.012, 0, 0), (-.018, .13, 0), (-.012, .26, 0)], .009, 'bone', 7), tube(m, [(.012, .01, 0), (.022, .13, 0), (.012, .26, 0)], .0085, 'bone', 7), ball(m, (0, 0, 0), (.022, .016, .016), 'bone'), ball(m, (0, .26, 0), (.02, .012, .012), 'bone')),
          'BoneShin': lambda m: (tube(m, [(-.006, 0, 0), (-.008, .2, .008), (-.004, .42, 0)], .0145, 'bone', 8), tube(m, [(.026, .02, -.012), (.03, .2, -.014), (.022, .42, -.004)], .0068, 'bone', 6), ball(m, (0, 0, 0), (.032, .02, .024), 'bone'), ball(m, (0, .42, 0), (.027, .016, .02), 'bone'), ball(m, (0, .0, .034), (.018, .021, .01), 'bone')),
          'BruteHump': lump((((0, .4, -.33), (.4, .43, .31), .2), ((0, .02, -.02), (.37, .3, .25), .16), ((-.4, .13, -.05), (.25, .24, .23), .2), ((.41, .15, -.05), (.26, .25, .23), .2), ((.2, .56, -.3), (.2, .19, .2), .22)), 'hide', [((-.12, .72, -.4), (-.18, .95, -.55), .032), ((.1, .74, -.38), (.17, 1.0, -.48), .035), ((.3, .6, -.3), (.47, .8, -.36), .028), ((-.33, .5, -.3), (-.52, .7, -.38), .028), ((0, .45, -.6), (.02, .55, -.82), .03), ((-.55, .28, -.06), (-.72, .42, -.08), .024), ((.56, .3, -.06), (.74, .46, -.1), .026)]),
          'BruteGut': lump((((0, .04, .03), (.27, .27, .24), .16), ((0, .26, .03), (.31, .2, .22), .14)), 'hide'), 'BruteArm': lump((((0, .13, 0), (.165, .24, .17), .2),), 'hide'),
          'BruteFore': lump((((0, .1, 0), (.15, .19, .15), .16), ((0, .22, .01), (.13, .12, .13), .24)), 'hide', [((-.02, .12, -.12), (-.03, .02, -.24), .02)]),
          'BruteThigh': lump((((0, .17, 0), (.19, .3, .2), .15),), 'hide'), 'BruteShin': lump((((0, .13, -.02), (.135, .2, .15), .16), ((0, .34, 0), (.1, .14, .11), .16)), 'hide'),
          'BruteFist': brute_fist, 'BruteFoot': brute_foot, 'BruteHead': brute_head, 'CrawlerBody': crawler_body, 'CrawlerLimb': crawler_limb}


def creatures(save):
    for n, f in PIECES.items(): m = Model(); f(m); save(m, n, ['glow', 'sac'] if n.startswith('Crawler') else ['glow'] if n.startswith('Growth') else [], 'crawl' if n.startswith('Crawler') else 'flesh' if n.startswith('Growth') else 'piece')
