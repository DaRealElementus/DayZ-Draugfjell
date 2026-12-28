"""Furniture and set dressing. Origin = floor centre, front = +Z. Each piece returns (model, loot points, quest-item point)."""
import math, random
from kit import *
from layout import BOARD, SLOTS, on_board, zone
P = PEN_METAL
KINDS = {}
def piece(f): KINDS[f.__name__] = f; return f
def legs(m, w, d, h, t='steel', r=.025):
    for x in (-w/2+.05, w/2-.05):
        for z in (-d/2+.05, d/2-.05): box(m, (x-r, 0, z-r), (x+r, h, z+r), t, .006)
def jars(m, R, x0, x1, y, z, n):
    for _ in range(n):
        x, h, r = R.uniform(x0, x1), R.uniform(.1, .24), R.uniform(.035, .07)
        if R.random() < .55: cyl(m, (x, y, z+R.uniform(-.1, .1)), r, h, 'y', R.choice(('rust', 'pipe', 'metal', 'yellow')), 8)
        else: box(m, (x-r*1.4, y, z-r*1.3), (x+r*1.4, y+h*.8, z+r*1.3), R.choice(('crate', 'canvas', 'wood', 'wood_p')), .008)
def mattress(m, x0, x1, y, z0, z1, bl, R):
    box(m, (x0, y, z0), (x1, y+.13, z1), 'canvas', .05); box(m, (x0-.02, y+.10, z0+.02+R.uniform(0, .5)), (x1+.03, y+.17, z1-.62), bl, .03); box(m, (x0+.12, y+.13, z1-.5), (x1-.12, y+.24, z1-.12), 'canvas', .05)
BL = ('blanket', 'blanket_r', 'blanket_b', 'canvas')

@piece
def bunk(m, R):
    for y in (.38, 1.32):
        box(m, (-.46, y, -.98), (.46, y+.05, .98), 'steel', .01, hull=True); mattress(m, -.42, .42, y+.05, -.94, .94, R.choice(BL), R)
    for x in (-.46, .42):
        for z in (-1, .96): box(m, (x, 0, z), (x+.04, 1.78, z+.04), 'steel', .006)
    for z in (-.98, .98):
        for y in (.7, 1.66): tube(m, [(-.44, y, z), (.44, y, z)], .014, 'steel')
    for k in range(4): tube(m, [(-.5, .3+k*.3, .5), (-.5, .3+k*.3, .85)], .012, 'steel')
    m.hull((-.46, 0, -1), (.46, .38, 1), P); return [(0, .62, -.3)], (0, .62, -.4)
@piece
def bed(m, R):
    box(m, (-.45, .3, -.98), (.45, .36, .98), 'steel', .01); mattress(m, -.42, .42, .36, -.94, .94, R.choice(BL), R); m.hull((-.45, 0, -.98), (.45, .5, .98), P)
    for x in (-.45, .41):
        for z, h in ((-1, .75), (.96, .95)): box(m, (x, 0, z), (x+.04, h, z+.04), 'steel', .006)
    for z, h in ((-.98, .73), (.98, .93)):
        tube(m, [(-.43, h, z), (.43, h, z)], .018, 'steel')
        for k in range(5): tube(m, [(-.3+k*.15, .4, z), (-.3+k*.15, h, z)], .008, 'steel', 5)
    return [(.1, .6, -.4)], (0, .6, -.3)
@piece
def shelf(m, R):
    for x in (-1.05, 1.0):
        for z in (-.25, .2): box(m, (x, 0, z), (x+.05, 1.98, z+.05), 'steel', .008)
    for y in (.12, .75, 1.4): box(m, (-1.05, y, -.25), (1.05, y+.035, .25), 'metal', .01, hull=True); jars(m, R, -.95, .95, y+.035, -.08, 7)
    for z in (-.23,): tube(m, [(-1.03, .2, z), (1.03, 1.9, z)], .008, 'steel', 4); tube(m, [(1.03, .2, z), (-1.03, 1.9, z)], .008, 'steel', 4)
    m.hull((-1.05, 0, -.25), (-1.0, 1.95, .25), P, fire=False); m.hull((1.0, 0, -.25), (1.05, 1.95, .25), P, fire=False)
    return [(x, y+.05, .12) for y in (.12, .75, 1.4) for x in (-.6, .6)], (0, .80, .12)
@piece
def table(m, R):
    box(m, (-1, .76, -.4), (1, .815, .4), 'wood', .015, hull=True); legs(m, 2, .8, .76, 'wood_d', .04); box(m, (-.94, .64, -.34), (.94, .76, -.31), 'wood_d'); box(m, (-.94, .64, .31), (.94, .76, .34), 'wood_d')
    m.hull((-.98, 0, -.38), (.98, .76, .38), PW, fire=False); jars(m, R, -.9, .9, .815, -.22, 4); return [(-.6, .84, .1), (.65, .84, .1)], (0, .84, .1)
@piece
def smalltable(m, R):
    box(m, (-.4, .68, -.35), (.4, .72, .35), 'wood_p', .012, hull=True); legs(m, .8, .7, .68, 'wood_d', .03); m.hull((-.38, 0, -.33), (.38, .68, .33), PW, fire=False); jars(m, R, -.3, .3, .72, -.18, 2); cyl(m, (.2, .72, .1), .03, .06, 'y', 'canvas', 8); return [(-.1, .74, .1)], (0, .74, .1)
@piece
def stool(m, R): cyl(m, (0, .42, 0), .18, .04, 'y', 'wood', 14); legs(m, .32, .32, .42, 'wood_d', .018); m.hull((-.16, 0, -.16), (.16, .46, .16), PW); return [], None
@piece
def crate(m, R):
    box(m, (-.6, 0, -.4), (.6, .6, .4), 'crate', .02, hull=True)
    for x in (-.48, .42): box(m, (x, -.0, -.415), (x+.06, .615, .415), 'steel', .008)
    box(m, (-.62, .5, -.42), (.62, .55, .42), 'metal', .008); box(m, (-.09, .42, .4), (.09, .53, .43), 'steel')
    for x in (-.62, .6): tube(m, [(x, .3, -.12), (x, .3, .12)], .014, 'steel')
    return [(-.2, .64, 0)], (.3, .64, 0)
@piece
def barrel(m, R):
    t = R.choice(('rust', 'metal', 'crate', 'yellow')); cyl(m, (0, 0, 0), .29, .88, 'y', t, 18)
    for y in (0, .28, .58, .86): cyl(m, (0, y, 0), .3, .025, 'y', 'rust' if t != 'rust' else 'steel', 18)
    cyl(m, (.14, .88, .05), .035, .02, 'y', 'steel', 8); m.hull((-.25, 0, -.25), (.25, .89, .25), P); return [], None
@piece
def stove(m, R):
    cyl(m, (0, .18, 0), .3, .62, 'y', 'rust', 16); cyl(m, (0, .8, 0), .33, .035, 'y', 'steel', 16); cyl(m, (0, .14, 0), .33, .04, 'y', 'steel', 16); legs(m, .5, .5, .16, 'steel', .02)
    box(m, (-.13, .3, .27), (.13, .52, .33), 'steel', .01); tube(m, [(0, .83, -.18), (0, 2.1, -.18), (0, 2.35, -.34), (0, 3.6, -.34)], .06, 'rust', 8); cyl(m, (.06, .835, .06), .11, .13, 'y', 'pipe', 12); m.hull((-.3, 0, -.3), (.3, .85, .3), P); return [], None
@piece
def lockers(m, R):
    for i in range(3):
        x = -.6+i*.4; box(m, (x, .06, -.24), (x+.39, 1.86, .22), 'metal', .012); op = R.random() < .3
        if not op: box(m, (x+.02, .1, .22), (x+.37, 1.82, .24), 'metal', .006)
        for k in range(4): box(m, (x+.1, 1.5+k*.05, .24), (x+.29, 1.515+k*.05, .25), 'steel', .002)
        box(m, (x+.31, .95, .24), (x+.335, 1.07, .27), 'steel', .004)
    m.hull((-.6, 0, -.24), (.6, 1.86, .24), P); return [(0, 1.9, 0)], (0, 1.9, 0)
@piece
def laundry(m, R):
    a, b = (-2.2, 2.05, 0), (2.2, 2.05, 0); tube(m, [a, b], .008, 'canvas', 4, .1); x = -1.8
    while x < 1.6: w = R.uniform(.4, .8); cloth(m, x, x+w, 1.98, R.uniform(.9, 1.35), 0, R.choice(BL), R.random()*9, .03); x += w+R.uniform(.05, .3)
    return [], None
@piece
def rug(m, R): box(m, (-.95, 0, -.65), (.95, .012, .65), 'blanket_r', .004); box(m, (-.8, .012, -.5), (.8, .015, .5), 'blanket_b', .001); return [], None
@piece
def curtain(m, R): tube(m, [(-.8, 2.2, 0), (.8, 2.2, 0)], .012, 'steel'); cloth(m, -.75, -.3, 2.18, .1, 0, 'blanket', 1, .05); return [], None
@piece
def bench(m, R): box(m, (-.9, .42, -.18), (.9, .47, .18), 'wood', .015); [box(m, (x-.04, 0, -.16), (x+.04, .42, .16), 'wood_d') for x in (-.7, .7)]; m.hull((-.9, 0, -.18), (.9, .47, .18), PW, fire=False); m.hull((-.9, .42, -.18), (.9, .47, .18), PW, solid=False); return [], None
@piece
def sandbags(m, R):
    for j in range(4):
        for i in range(5-(j % 2)):
            x = -1+(i+(j % 2)*.5)*.45; m.v.blob((x+.12, .1+j*.17, R.uniform(-.03, .03)), (.27, .115, .19), *tx('canvas'), seed=i+j*7, n=9, m=5, rough=.08)
    m.hull((-1.1, 0, -.18), (1.1, .74, .18)); return [], None
@piece
def watertank(m, R):
    cyl(m, (0, .5, 0), .85, 1.7, 'y', 'metal', 24); cyl(m, (0, 2.2, 0), .85, .22, 'y', 'metal', 24, .25)
    for y in (.55, 1.3, 2.1): cyl(m, (0, y, 0), .875, .06, 'y', 'steel', 24)
    legs(m, 1.3, 1.3, .55, 'plate', .06); tube(m, [(0, .75, .85), (0, .75, 1.02), (0, .6, 1.06)], .03, 'rust'); m.hull((-.7, 0, -.7), (.7, 2.3, .7), P, fire=False); round_hull(m, .85, .5, 2.3, solid=False); return [], None
@piece
def shack(m, R):
    """a dwelling knocked together from sheet metal and planks, open front with a curtain"""
    X, Z, H = 2.6, 1.9, 2.6
    for a, b in (((-X, 0, -Z), (X, H, -Z+.05)), ((-X, 0, -Z), (-X+.05, H, Z)), ((X-.05, 0, -Z), (X, H, Z))): box(m, a, b, 'corr', .005, hull=True)
    box(m, (-X, 0, Z-.05), (-.9, H, Z), 'wood', .005, hull=True, pen=PW); box(m, (.6, 0, Z-.05), (X, 1.0, Z), 'corr_b', .005, hull=True); box(m, (.6, 1.9, Z-.05), (X, H, Z), 'wood_p', .005, hull=True, pen=PW); box(m, (-.9, 2.15, Z-.05), (.6, H, Z), 'wood', .005)
    for x in (-X, -.95, .6, X-.09): box(m, (x, 0, Z-.09), (x+.09, H+.1, Z+.04), 'wood_d', .01)
    for i in range(5):
        x = -X-.15+i*1.1; t = R.choice(('corr', 'corr_b', 'plate')); y = R.uniform(0, .05); box(m, (x, H+.06+y, -Z-.15), (x+1.18, H+.1+y, Z+.5), t, .004)
    m.hull((-X, H, -Z), (X, H+.12, Z+.5), P); cloth(m, -.85, -.1, 2.13, .08, Z+.02, 'blanket', 3, .05); mattress(m, -2.4, -1.5, .3, -1.7, .3, R.choice(BL), R); box(m, (-2.42, 0, -1.72), (-1.48, .3, .32), 'wood_d'); m.hull((-2.42, 0, -1.72), (-1.48, .5, .32), PW)
    box(m, (.9, .75, .9), (2.4, .8, 1.75), 'wood', hull=True, pen=PW); jars(m, R, 1, 2.3, .8, 1.35, 5); box(m, (1, 0, 1.0), (1.06, .75, 1.06), 'wood_d'); box(m, (2.3, 0, 1), (2.36, .75, 1.06), 'wood_d'); box(m, (-.6, 0, -1), (1.2, .012, .6), 'blanket_r', .003)
    decal(m, (1.8, 1.2, Z+.005), (0, 0, 1), 1.0, 1); return [(-1.95, .62, -.8), (1.6, .83, 1.1), (.3, .05, -.6)], (1.3, .83, 1.1)
@piece
def loft(m, R):
    """two dwellings on top of each other"""
    lo, sp = shack(m, R); q = Model(); shack(q, R); merge(m, q, (.15, 2.75, -.2), 2)
    for x in (2.05, 2.5): tube(m, [(x, 0, 2.75), (x-.02, 3.5, 2.05)], .03, 'wood_d', 6)
    for k in range(8): y = .3+k*.4; z = 2.75-.7*y/3.5; tube(m, [(2.05, y, z), (2.5, y, z)], .02, 'wood', 5)
    for x in (-2.45, 0, 2.6): box(m, (x-.06, 0, 2.2), (x+.06, 2.7, 2.32), 'wood_d', .01, hull=True, pen=PW)
    for k in range(8): box(m, (-2.6+k*.67, 2.7, 1.9), (-1.96+k*.67, 2.75, 2.75), R.choice(('wood', 'wood_p')), .006)
    return lo, sp
@piece
def screen(m, R):
    [box(m, (x-.03, 0, -.03), (x+.03, 1.95, .03), 'wood_d', .006) for x in (-1.1, 1.1)]
    if R.random() < .5: [box(m, (-1.1+k*.22, .12, -.015), (-.89+k*.22, 1.8+R.uniform(-.08, .1), .015), R.choice(('wood', 'wood_p', 'wood')), .004) for k in range(10)]
    else: tube(m, [(-1.1, 1.9, 0), (1.1, 1.9, 0)], .012, 'steel', 5); cloth(m, -1.05, 1.05, 1.88, .1, 0, R.choice(BL), R.random()*9, .03)
    m.hull((-1.1, 0, -.03), (1.1, 1.9, .03), PW); return [], None
@piece
def stall(m, R):
    box(m, (-1.1, .8, -.45), (1.1, .85, .45), 'wood', hull=True, pen=PW); box(m, (-1.1, 0, .38), (1.1, .8, .42), 'corr_b', .005); m.hull((-1.1, 0, -.4), (1.1, .8, .42), PW, fire=False); m.hull((-1.1, 0, .38), (1.1, .8, .42), PW, solid=False)
    for x in (-1.08, 1.02):
        for z, h in ((-.44, 2.1), (.4, 2.35)): box(m, (x, 0, z), (x+.05, h, z+.05), 'wood_d', .008)
    for sg in (1, -1): m.v.face([(-1.25, 2.4, .75), (1.25, 2.4, .75), (1.25, 2.1, -.5), (-1.25, 2.1, -.5)], (0, sg, 0), *tx('blanket_r'), [(0, 0), (4, 0), (4, 2), (0, 2)])
    jars(m, R, -1, 1, .85, 0, 8); return [(-.6, .88, .2), (.6, .88, .2)], (0, .88, .2)
@piece
def hearthfire(m, R):
    for k in range(14): a = k*math.pi/7; m.v.blob((math.cos(a)*.95, .16, math.sin(a)*.95), (.24, .2, .2), *tx('rock'), seed=k, n=8, m=5, rough=.15)
    for k in range(7): a = k*.9; tube(m, [(math.cos(a)*.6, .1, math.sin(a)*.6), (math.cos(a+2.6)*.3, .3+k*.02, math.sin(a+2.6)*.3)], .05, 'wood_d', 7)
    cyl(m, (0, 0, 0), .85, .04, 'y', 'soil', 18); decal(m, (0, .05, 0), (0, 1, 0), 3.2, 2); m.hull((-.8, 0, -.8), (.8, .3, .8)); return [(1.4, .05, .4)], None
@piece
def lightline(m, R):
    for k in range(6):
        x = -12+k*4; tube(m, [(x, 4.6, 0), (x+4, 4.6, 0)], .012, 'steel', 4, .45)
        for q in (.25, .5, .75): y = 4.6-.45*4*q*(1-q); cyl(m, (x+4*q, y-.2, 0), .012, .2, 'y', 'steel', 5); m.v.blob((x+4*q, y-.25, 0), (.05, .07, .05), *tx('canvas'), n=8, m=5, rough=0)
    return [], None
@piece
def mess(m, R):
    box(m, (-1.5, .74, -.4), (1.5, .79, .4), 'wood_p', .012, hull=True, pen=PW); [box(m, (x-.04, 0, -.3), (x+.04, .74, .3), 'steel') for x in (-1.2, 1.2)]; m.hull((-1.4, 0, -.3), (1.4, .74, .3), PW, fire=False)
    for z in (-.72, .72): box(m, (-1.5, .42, z-.15), (1.5, .46, z+.15), 'wood', .012); [box(m, (x-.03, 0, z-.12), (x+.03, .42, z+.12), 'steel') for x in (-1.2, 1.2)]; m.hull((-1.5, 0, z-.15), (1.5, .46, z+.15), PW, fire=False); m.hull((-1.5, .42, z-.15), (1.5, .46, z+.15), PW, solid=False)
    for _ in range(5): x, z = R.uniform(-1.3, 1.3), R.choice((-.2, .2)); cyl(m, (x, .79, z), .1, .015, 'y', 'pipe', 12, .12); cyl(m, (x+.2, .79, z), .035, .08, 'y', 'pipe', 8)
    return [(.4, .82, 0)], (-.5, .82, 0)
@piece
def counter(m, R): box(m, (-1.6, 0, -.35), (1.6, .88, .3), 'steel', .01, hull=True); box(m, (-1.65, .88, -.4), (1.65, .93, .38), 'metal', .012); jars(m, R, -1.4, 1.4, .93, -.15, 9); [box(m, (-1.55+k*.78, .1, .3), (-.82+k*.78, .8, .32), 'metal', .006) for k in range(4)]; return [(-1, .96, .15), (1, .96, .15)], (0, .96, .15)
@piece
def sinkrow(m, R):
    box(m, (-1.8, .72, -.3), (1.8, .78, .25), 'steel', .01, hull=True)
    for k in range(4):
        x = -1.35+k*.9; cyl(m, (x, .6, 0), .19, .18, 'y', 'pipe', 14, .24); tube(m, [(x, 1.25, -.28), (x, 1.05, -.24), (x, 1.03, -.08)], .016, 'steel'); tube(m, [(x, .6, 0), (x, .3, 0), (x, .25, -.28)], .025, 'rust'); quad(m, [(x-.22, 1.35, -.27), (x+.22, 1.35, -.27), (x+.22, 1.9, -.27), (x-.22, 1.9, -.27)], (0, 0, 1), GLASS, [(0, 0)]*4); box(m, (x-.24, 1.33, -.3), (x+.24, 1.92, -.275), 'steel')
    tube(m, [(-1.8, 1.25, -.28), (1.8, 1.25, -.28)], .02, 'rust'); m.hull((-1.8, .3, -.3), (1.8, .72, .2), P); return [(0, .82, .1)], None
@piece
def stalls(m, R):
    for k in range(4): box(m, (-1.8+k*1.2-.02, .15, -.6), (-1.8+k*1.2+.02, 2.0, .8), 'wood_p', hull=True, pen=PW)
    for k in range(3): x = -1.2+k*1.2; cyl(m, (x, 0, -.2), .15, .4, 'y', 'pipe', 14, .21); box(m, (x-.2, .4, -.6), (x+.2, .8, -.42), 'pipe', .02); m.hull((x-.2, 0, -.6), (x+.2, .42, .05), P)
    box(m, (-1.75, .2, .76), (-.65, 1.95, .8), 'wood_p', hull=True, pen=PW); return [], None
@piece
def shower(m, R): tube(m, [(0, 0, -.45), (0, 2.15, -.45), (0, 2.25, -.2)], .02, 'rust'); cyl(m, (0, 2.16, -.2), .09, .06, 'y', 'steel', 12, .03); box(m, (-.5, 0, -.5), (.5, .06, .45), 'tile_w', .02); cloth(m, -.5, .1, 1.95, .2, .45, 'canvas', 2); tube(m, [(-.5, 1.97, .45), (.5, 1.97, .45)], .012, 'steel'); return [], None
@piece
def desk(m, R): box(m, (-.55, .66, -.25), (.55, .7, .25), 'wood', hull=True, pen=PW); legs(m, 1.1, .5, .66, 'steel', .018); box(m, (-.5, .36, -.62), (.5, .4, -.34), 'wood', .01); box(m, (-.5, .4, -.66), (.5, .8, -.63), 'wood', .008); legs(m, .9, .1, .3, 'steel'); m.hull((-.5, 0, -.66), (.5, .42, -.34), PW); return [(0, .73, 0)] if R.random() < .4 else [], (0, .73, 0)
@piece
def blackboard(m, R): box(m, (-1.6, .8, -.04), (1.6, 2.2, .0), 'steel', .01); box(m, (-1.66, .74, -.05), (1.66, .8, .06), 'wood'); box(m, (-1.66, 2.2, -.05), (1.66, 2.26, .02), 'wood'); decal(m, (-.7, 1.5, .001), (0, 0, 1), 1.25, 3); decal(m, (.8, 1.45, .001), (0, 0, 1), 1.0, 3); return [], None
@piece
def pew(m, R): box(m, (-1.4, .42, -.2), (1.4, .46, .2), 'wood', .012); box(m, (-1.4, .46, -.24), (1.4, .95, -.2), 'wood', .012); [box(m, (x-.03, 0, -.24), (x+.03, .95, .2), 'wood_d', .012) for x in (-1.38, 1.38)]; m.hull((-1.4, 0, -.24), (1.4, .46, .2), PW); m.hull((-1.4, .46, -.24), (1.4, .95, -.2), PW); return [(0, .49, 0)] if R.random() < .4 else [], None
@piece
def altar(m, R):
    box(m, (-1.1, 0, -.4), (1.1, .9, .4), 'wall_b', .03, hull=True); box(m, (-1.2, .9, -.48), (1.2, .98, .48), 'wood', .015); cloth(m, -.5, .5, .985, .35, .5, 'blanket_r', 1, .01)
    for _ in range(14): x, z = R.uniform(-1.1, 1.1), R.uniform(-.4, .0); cyl(m, (x, .98, z), .025, R.uniform(.04, .2), 'y', 'canvas', 7)
    tube(m, [(0, .98, -.35), (0, 2.6, -.35)], .035, 'rust'); tube(m, [(-.45, 2.1, -.35), (.45, 2.1, -.35)], .035, 'rust'); decal(m, (0, 2.0, -.44), (0, 0, 1), 2.4, 2); return [(.6, 1.01, .25)], (-.5, 1.01, .25)
def round_hull(m, r, y0, y1, **k):
    for a in (1, .8, .5): b = math.sqrt(1-a*a) or .35; m.hull((-r*a, y0, -r*b), (r*a, y1, r*b), P, **k)
def ring(m, R, r, y, t, n=24, k=10): tube(m, [(R*math.cos(i*2*math.pi/n), y, R*math.sin(i*2*math.pi/n)) for i in range(n+1)], r, t, k)
def bolts(m, R, y, n, h=.1): [cyl(m, (R*math.cos(i*2*math.pi/n), y, R*math.sin(i*2*math.pi/n)), .035, h, 'y', 'rust', 6) for i in range(n)]
@piece
def sparerunner(m, R):
    """a second blade wheel, taken out and never put back"""
    for z in (-.8, .8): box(m, (-1.3, 0, z-.12), (1.3, .24, z+.12), 'wood_d', .02)
    cyl(m, (0, .24, 0), 1.15, .1, 'y', 'rust', 28); cyl(m, (0, .34, 0), .42, .75, 'y', 'steel', 20, .28); cyl(m, (0, 1.09, 0), .12, .5, 'y', 'rust', 12)
    for k in range(11): q = Model(); box(q, (.3, .3, -.03), (1.12, .95, .03), 'metal', .01); merge(m, q, (0, 0, 0), k*360/11)
    m.hull((-1.1, 0, -.95), (1.1, .4, .95), P); round_hull(m, .95, .4, .98); return [(1.6, .05, .4)], None
@piece
def turbinepit(m, R):
    """fence, walkway and beams of the turbine pit; origin = middle of the hole at floor height"""
    E, w = 4.0, 1.0; T = 1.1                               # half the hole, half the walkway, height of the rail
    def rail(a, b):
        n = max(1, round(math.dist(a, b)/1.3)); at = lambda k, y: (a[0]+(b[0]-a[0])*k/n, y, a[1]+(b[1]-a[1])*k/n)
        for k in range(n+1): x, _, z = at(k, 0); box(m, (x-.03, -.08, z-.03), (x+.03, T, z+.03), 'yellow', .008); box(m, (x-.08, 0, z-.08), (x+.08, .02, z+.08), 'steel', .004)
        for y, r, t in ((T, .03, 'yellow'), (.58, .022, 'yellow')): tube(m, [at(0, y), at(n, y)], r, t, 8)
        lo, hi = (min(a[0], b[0])-.02, min(a[1], b[1])-.02), (max(a[0], b[0])+.02, max(a[1], b[1])+.02); box(m, (lo[0], 0, lo[1]), (hi[0], .12, hi[1]), 'hazard', .004)
        m.hull((lo[0]-.02, -.1, lo[1]-.02), (hi[0]+.02, 2.3, hi[1]+.02), P, fire=False)       # too high to climb over, bullets pass
    o = E+.1
    for a, b in (((-o, -o), (o, -o)), ((-o, -o), (-o, o)), ((o, -o), (o, o)), ((-o, o), (-w, o)), ((w, o), (o, o)), ((-w, 1.15), (-w, o)), ((w, 1.15), (w, o))): rail(a, b)
    # walkway: bar grating on two girders
    for x in (-w, w-.08): box(m, (x, -.3, .9), (x+.08, -.03, E), 'steel', .008)
    for k in range(int((E-.9)/.07)): z = .92+k*.07; box(m, (-w, -.04, z), (w, 0, z+.022), 'plate', .003)
    for x in (-.66, -.33, 0, .33, .66): box(m, (x-.01, -.05, .9), (x+.01, -.006, E), 'steel', .003)
    box(m, (-w, -.01, E-.12), (w, .012, E+.04), 'hazard', .004); m.hull((-w, -.3, .9), (w, 0, E), P)
    m.r.face([(-w, 0, .6), (w, 0, .6), (w, 0, E+.05), (-w, 0, E+.05)], (0, 1, 0), r'dz\surfaces\data\roadway\metal_thick_int.tga', '', [(0, 0), (1, 0), (1, 1), (0, 1)])
    # the head rests on two beams from wall to wall
    for z in (-.95, .7): box(m, (-E, -.62, z), (E, -.22, z+.25), 'steel', .02, hull=True)
    # water comes in through the wall and leaves through the floor
    tube(m, [(-E, -4.6, 2.35), (0, -4.6, 2.35)], .62, 'rust', 18); [cyl(m, (x, -4.6, 2.35), .74, .1, 'x', 'steel', 24) for x in (-E, -2.9, -1.7)]; m.hull((-E, -5.2, 1.75), (0, -4, 2.95), P)
    for x, t in ((3.6, 'pipe'), (3.3, 'rust')): tube(m, [(x, -6.5, -3.8), (x, -.4, -3.8), (x, -.4, -.6), (1.2, -.4, -.6)], .08, t, 8)
    for k in range(9): box(m, (E-.09, -6+k*.62, -2.2), (E-.04, -5.95+k*.62, -1.7), 'steel', .004)
    ring(m, 2.55, .03, -2.9, 'yellow', 24, 6); return [], None
def turbine_body(m):
    """upright water turbine: generator head at floor height, open shaft, spiral casing deep in the pit; origin = floor height"""
    cyl(m, (0, -.22, 0), 1.2, .22, 'y', 'steel', 32); cyl(m, (0, 0, 0), .95, 1.15, 'y', 'metal', 32); cyl(m, (0, 1.15, 0), .95, .3, 'y', 'steel', 32, .5); cyl(m, (0, 1.45, 0), .2, .22, 'y', 'yellow', 16); bolts(m, 1.08, 0, 16, .06)
    for k in range(20): a = k*2*math.pi/20; q = Model(); box(q, (.93, .15, -.03), (1.03, 1.0, .03), 'plate', .008); merge(m, q, (0, 0, 0), k*18)
    cyl(m, (0, -2.5, 0), .2, 2.3, 'y', 'pipe', 20); cyl(m, (0, -1.5, 0), .42, .28, 'y', 'steel', 24); bolts(m, .34, -1.56, 10, .42)
    for k in range(4): a = math.pi/4+k*math.pi/2; tube(m, [(1.0*math.cos(a), -.25, 1.0*math.sin(a)), (1.55*math.cos(a), -2.5, 1.55*math.sin(a))], .09, 'steel', 8)
    cyl(m, (0, -2.75, 0), 1.85, .25, 'y', 'steel', 36); bolts(m, 1.72, -2.5, 24, .07); cyl(m, (0, -3.7, 0), 1.6, .95, 'y', 'metal', 36); cyl(m, (0, -4.0, 0), 1.85, .2, 'y', 'steel', 36)
    n = 26                                                   # the snail shell gets thinner on its way round
    for i in range(n):
        a, b = (k/n*2*math.pi*.94+math.pi/2 for k in (i, i+1)); r = .72-.4*i/n; tube(m, [(1.75*math.cos(a), -4.6, 1.75*math.sin(a)), (1.75*math.cos(b), -4.6, 1.75*math.sin(b))], r, 'metal', 14)
        if i % 4 == 0: q = Model(); cyl(q, (0, 0, -.04), r+.08, .08, 'z', 'steel', 18); merge(m, q, (1.75*math.cos(a), -4.6, 1.75*math.sin(a)), -math.degrees(a))
    cyl(m, (0, -6.5, 0), 1.35, 1.6, 'y', 'metal', 32, 1.0)
    round_hull(m, .98, -.22, 1.2); round_hull(m, .6, 1.2, 1.5); m.hull((-.2, -2.5, -.2), (.2, -.22, .2), P); round_hull(m, 1.7, -4, -2.5); round_hull(m, 2.2, -5.2, -4); round_hull(m, 1.2, -6.5, -5.2)
@piece
def ductrun(m, R):
    box(m, (-10, 5.6, -.45), (10, 6.4, .45), 'corr_b', .03)
    for x in range(-9, 10, 3): box(m, (x-.05, 5.55, -.5), (x+.05, 6.45, .5), 'steel', .01); tube(m, [(x, 6.4, 0), (x, 8, 0)], .015, 'steel', 4)
    return [], None
@piece
def helipad(m, R):
    """painted landing circle"""
    n = 48; T = tx('yellow')
    for k in range(n):
        a, b = k*2*math.pi/n, (k+1)*2*math.pi/n; q = [(r*math.cos(w), .012, r*math.sin(w)) for r, w in ((5.0, a), (5.0, b), (5.4, b), (5.4, a))]; m.v.face(q, (0, 1, 0), *T, [(p[0], p[2]) for p in q])
    for a, b in (((-1.5, -2), (-.9, 2)), ((.9, -2), (1.5, 2)), ((-.9, -.3), (.9, .3))): q = [(a[0], .012, a[1]), (b[0], .012, a[1]), (b[0], .012, b[1]), (a[0], .012, b[1])]; m.v.face(q, (0, 1, 0), *T, [(p[0], p[2]) for p in q])
    return [], None
@piece
def lift(m, R):
    """the old goods lift in the shaft: lattice mast, dead cabin half way up, slack cables"""
    H = 15.9; c = [(-1.6, -1.6), (1.6, -1.6), (1.6, 1.6), (-1.6, 1.6)]
    for x, z in c: box(m, (x-.1, 0, z-.1), (x+.1, H, z+.1), 'rust', .015)
    for k in range(6):
        y = .2+k*2.6
        for i in range(4):
            (ax, az), (bx, bz) = c[i], c[(i+1) % 4]; tube(m, [(ax, y+2.4, az), (bx, y+2.4, bz)], .05, 'steel', 6)
            if k or i != 2: tube(m, [(ax, y, az), (bx, y+2.4, bz)], .035, 'steel', 5)
    box(m, (-1.4, 6.1, -1.4), (1.4, 6.25, 1.4), 'plate', .02); box(m, (-1.4, 8.6, -1.4), (1.4, 8.7, 1.4), 'corr_b', .02)
    for x in (-1.38, 1.34): box(m, (x, 6.25, -1.4), (x+.04, 7.3, 1.4), 'corr', .01)
    for x, z in ((-1.35, -1.35), (1.35, -1.35), (1.35, 1.35), (-1.35, 1.35)): box(m, (x-.04, 6.25, z-.04), (x+.04, 8.6, z+.04), 'steel', .008)
    for x in (-.3, .3): tube(m, [(x, 8.7, 0), (x, H, 0)], .02, 'steel', 5)
    tube(m, [(-.8, 6.1, .4), (-.8, .5, .4)], .02, 'steel', 5); m.hull((-1.7, 0, -1.7), (1.7, H, 1.7), P, fire=False)
    for x, z in c: m.hull((x-.1, 0, z-.1), (x+.1, H, z+.1), P, solid=False)
    m.hull((-1.4, 6.1, -1.4), (1.4, 7.3, 1.4), P, solid=False); m.hull((-1.4, 8.6, -1.4), (1.4, 8.7, 1.4), P, solid=False); return [], None
@piece
def gantry(m, R):
    for x in (-8, 8): [box(m, (x-.1, 0, z-.1), (x+.1, 4.2, z+.1), 'yellow', .02, hull=True) for z in (-.6, .6)]
    for z in (-.6, .6): box(m, (-8.2, 4.2, z-.1), (8.2, 4.5, z+.1), 'yellow', .02)
    box(m, (1, 4.5, -.7), (2.2, 4.9, .7), 'plate', .03); tube(m, [(1.6, 4.5, 0), (1.6, 2.6, 0)], .015, 'steel', 5); m.v.blob((1.6, 2.5, 0), (.1, .16, .06), *tx('yellow'), n=10, m=6, rough=0); return [], None
@piece
def lathe(m, R): box(m, (-1.2, 0, -.35), (1.2, .75, .35), 'metal', .03, hull=True); box(m, (-1.2, .75, -.25), (-.6, 1.25, .25), 'metal', .03); cyl(m, (-.6, 1.02, 0), .14, .15, 'x', 'steel', 16); box(m, (.6, .75, -.16), (1.0, 1.1, .16), 'metal', .02); cyl(m, (-.45, 1.02, 0), .04, 1.05, 'x', 'steel', 10); box(m, (-.1, .75, -.2), (.25, .95, .3), 'steel', .015); m.hull((-1.2, .75, -.25), (1, 1.25, .25), P); return [(0, .98, .1)], None
@piece
def pump(m, R):
    box(m, (-1, 0, -.5), (1, .16, .5), 'wall_b', .02); cyl(m, (-.8, .6, 0), .34, .9, 'x', 'metal', 18); cyl(m, (.25, .6, 0), .42, .3, 'x', 'steel', 20); cyl(m, (.1, .6, 0), .1, .3, 'x', 'steel', 10); tube(m, [(.4, .9, 0), (.4, 2.5, 0), (.4, 2.5, -1.4)], .13, 'rust', 10); tube(m, [(.55, .6, 0), (1.3, .6, 0), (1.3, .1, 0)], .13, 'rust', 10); cyl(m, (.4, 1.5, .1), .16, .03, 'z', 'yellow', 14); m.hull((-.9, 0, -.45), (.7, 1.05, .45), P); return [], None
@piece
def switchgear(m, R):
    box(m, (-1.2, 0, -.4), (1.2, 2.1, .3), 'metal', .02, hull=True)
    for k in range(3):
        x = -1.15+k*.78; box(m, (x, .1, .3), (x+.74, 2.0, .325), 'metal', .008); [cyl(m, (x+.2+q*.32, 1.6, .325), .09, .02, 'z', 'canvas', 14) for q in (0, 1)]; [cyl(m, (x+.15+q*.2, 1.25, .325), .025, .025, 'z', ('rust', 'yellow', 'crate')[q], 8) for q in range(3)]; box(m, (x+.62, .9, .325), (x+.66, 1.1, .36), 'steel', .004)
    for k in range(5): tube(m, [(-1+k*.4, 2.1, -.1), (-1+k*.4, 4, -.1)], .035, 'steel', 6)
    quad(m, [(-.3, .35, .34), (.3, .35, .34), (.3, .75, .34), (-.3, .75, .34)], (0, 0, 1), 'danger', [(1, 1), (0, 1), (0, .2), (1, .2)]); return [], None
@piece
def cage(m, R):
    for x in (-1.4, 1.4): m.hull((x-.03, 0, -1), (x+.03, 2.2, 1), P, fire=False)
    m.hull((-1.4, 0, -1), (1.4, 2.2, -.95), P, fire=False)
    for i in range(15): x = -1.4+i*.2; [tube(m, [(x, 0, z), (x, 2.2, z)], .012, 'steel', 5) for z in ((-1, 1) if not 5 < i < 10 else (-1,))]
    for i in range(1, 10): [tube(m, [(x, 0, -1+i*.2), (x, 2.2, -1+i*.2)], .012, 'steel', 5) for x in (-1.4, 1.4)]
    for y in (.05, 2.2): [tube(m, q, .025, 'plate', 6) for q in ([(-1.4, y, -1), (1.4, y, -1)], [(-1.4, y, 1), (1.4, y, 1)], [(-1.4, y, -1), (-1.4, y, 1)], [(1.4, y, -1), (1.4, y, 1)])]
    decal(m, (0, .01, 0), (0, 1, 0), 2, 0, 1); return [(.5, .05, -.3)], None
@piece
def operating(m, R): box(m, (-.4, .82, -1), (.4, .92, 1), 'canvas', .04, hull=True); cyl(m, (0, 0, 0), .09, .82, 'y', 'steel', 12); cyl(m, (0, 0, 0), .35, .06, 'y', 'steel', 16); decal(m, (0, .925, .1), (0, 1, 0), .78, 0); tube(m, [(.7, 0, -.8), (.7, 2.2, -.8), (.2, 2.3, -.2)], .025, 'steel'); cyl(m, (.05, 2.12, 0), .3, .1, 'y', 'pipe', 18, .12); m.hull((-.2, 0, -.2), (.2, .82, .2), P); return [(.1, .95, -.5)], None
@piece
def gunrack(m, R):
    box(m, (-1.1, 0, -.25), (1.1, .3, .25), 'metal', .015); box(m, (-1.1, .3, -.25), (1.1, 1.9, -.2), 'wood_d', .01); [box(m, (x-.03, 0, -.25), (x+.03, 1.95, .15), 'steel') for x in (-1.1, 1.1)]
    for y in (.65, 1.25): box(m, (-1.1, y, -.2), (1.1, y+.05, .02), 'wood', .01)
    for k in range(10): x = -.95+k*.21; box(m, (x-.02, 1.3, -.02), (x+.02, 1.34, .06), 'steel', .003)
    box(m, (-1.1, .3, -.2), (1.1, .33, .25), 'canvas', .01); m.hull((-1.1, 0, -.25), (1.1, .33, .25), P); m.hull((-1.1, .3, -.25), (1.1, 1.95, -.18), P); return [(-.7, .36, .05), (0, .36, .05), (.7, .36, .05)], None
@piece
def maptable(m, R): box(m, (-1.8, .8, -1.1), (1.8, .88, 1.1), 'wood', .02, hull=True, pen=PW); legs(m, 3.4, 2, .8, 'wood_d', .06); box(m, (-1.6, .88, -.9), (1.6, .885, .9), 'canvas', .001); decal(m, (.4, .886, .2), (0, 1, 0), 1.2, 1, 1); jars(m, R, -1.5, 1.5, .885, .7, 6); m.hull((-1.7, 0, -1), (1.7, .8, 1), PW, fire=False); return [(-1, .9, 0), (1, .9, -.3), (0, .9, .4)], (0, .9, 0)
@piece
def radio(m, R): box(m, (-1.3, 0, -.4), (1.3, .75, .3), 'wood_d', .015, hull=True, pen=PW); [box(m, (-1.1+k*.75, .75, -.3), (-.42+k*.75, 1.25, .1), 'crate', .015) for k in range(3)]; [cyl(m, (-1.0+k*.25, 1.0+(k % 2)*.12, .1), .035, .03, 'z', 'steel', 10) for k in range(8)]; m.hull((-1.1, .75, -.3), (1.1, 1.25, .1), P); tube(m, [(1.1, 1.25, -.2), (1.2, 2.6, -.3)], .008, 'steel', 4); return [(-.9, .78, .2)], None
@piece
def kiosk(m, R): box(m, (-1.1, 0, -.9), (1.1, 1.0, .7), 'wood_p', .015, hull=True, pen=PW); [box(m, (x-.05, 1, z-.05), (x+.05, 2.4, z+.05), 'wood_d') for x in (-1.05, 1.05) for z in (-.85, .65)]; box(m, (-1.3, 2.4, -1), (1.3, 2.5, 1.0), 'wood', .02, hull=True, pen=PW); m.v.box((-1, 1, .64), (1, 2.4, .66), *GLASS); box(m, (-1.15, 1, -.92), (1.15, 1.05, .85), 'wood'); return [(0, 1.08, .75)], None
@piece
def column(m, R): box(m, (-.28, 0, -.28), (.28, 5.3, .28), 'wall_b', .05, hull=True, pen=PEN_CONCRETE); box(m, (-.31, .1, -.31), (.31, 2.2, .31), 'metro', .04); box(m, (-.33, 0, -.33), (.33, .12, .33), 'steel', .02); box(m, (-.33, 2.2, -.33), (.33, 2.27, .33), 'steel', .01); return [], None
@piece
def collapse(m, R):
    for _ in range(34): x, z = R.uniform(-2.7, 2.7), R.uniform(-3, 2.6); s = R.uniform(.3, 1.0); m.v.blob((x, max(0, (2.8-z)*.42*R.random()), z), (s, s*.75, s*.9), *tx(R.choice(('rock', 'rock', 'wall_c'))), seed=R.randrange(99), n=9, m=6, rough=.3)
    for _ in range(7): a = R.uniform(-1, 1); tube(m, [(a*2, .3, 1.5), (a*2+R.uniform(-1, 1), 2.6, -1.5)], .03, 'rust', 5)
    m.hull((-2.8, 0, -3.2), (2.8, 5, -.6), fire=False); m.hull((-2.8, 0, -.6), (2.8, 1.4, 1.6), fire=False)
    m.hull((-2.8, 0, -3.2), (2.8, 1, 1.6), solid=False, top=lambda x, z: .05+(1.6-z)*.25); return [], None
@piece
def rubble(m, R):
    for _ in range(16): s = R.uniform(.15, .55); m.v.blob((R.gauss(0, .8), s*.4, R.gauss(0, .7)), (s, s*.7, s*.9), *tx('rock'), seed=R.randrange(99), n=8, m=5, rough=.3)
    m.hull((-.9, 0, -.8), (.9, .5, .8)); return [], None
@piece
def wreck(m, R):
    q = car(Model(), 11, 2.6, 2.7, False); merge(m, q, (0, 1.1, 0), 180); decal(m, (2, 2.4, 1.32), (0, 0, 1), 2, 2); return [(1, 1.15, 0), (-3, 1.15, 0)], None
@piece
def planter(m, R):
    for y in (.35, 1.15, 1.95):
        box(m, (-1.8, y, -.4), (1.8, y+.18, .4), 'corr_b', .01, hull=True); box(m, (-1.75, y+.16, -.36), (1.75, y+.19, .36), 'soil', .01); cyl(m, (-1.7, y+.72, 0), .02, 3.4, 'x', 'steel', 6)
        for k in range(12):
            x, z = -1.6+k*.29, R.uniform(-.2, .2); hh = R.uniform(.12, .42); a = R.uniform(0, 3)
            t = 'blanket' if R.random() < .75 else 'soil'
            for q in range(6):
                b = a+q*1.05; c, s = math.cos(b), math.sin(b); l = .10+.05*(q % 3); g = hh*(1-.12*q); w = .028; P0, P1, P2 = (x, y+.19, z), (x+c*l*.6, y+.19+g, z+s*l*.6), (x+c*l*1.7, y+.19+g*.72, z+s*l*1.7)
                for A, B, wa, wb in ((P0, P1, .008, w), (P1, P2, w, .004)):
                    for sg in (1, -1): m.v.face([(A[0]-s*wa, A[1], A[2]+c*wa), (A[0]+s*wa, A[1], A[2]-c*wa), (B[0]+s*wb, B[1], B[2]-c*wb), (B[0]-s*wb, B[1], B[2]+c*wb)], (-c*.5*sg, sg, -s*.5*sg), *tx(t), [(0, 0), (.1, 0), (.1, .3), (0, .3)])
    for x in (-1.8, 1.76):
        for z in (-.4, .36): box(m, (x, 0, z), (x+.04, 2.7, z+.04), 'steel')
    return [(0, .56, .1)], None
@piece
def minecart(m, R):
    for a, b in (((-.75, .35, -.45), (.75, .4, .45)), ((-.75, .35, -.45), (.75, 1.05, -.41)), ((-.75, .35, .41), (.75, 1.05, .45)), ((-.75, .35, -.45), (-.71, 1.05, .45)), ((.71, .35, -.45), (.75, 1.05, .45))): box(m, a, b, 'plate', .015)
    [cyl(m, (x, .2, z), .2, .06, 'z', 'rust', 14) for x in (-.45, .45) for z in (-.42, .36)]; [m.v.blob((R.uniform(-.5, .5), .6, R.uniform(-.25, .25)), (.28, .22, .24), *tx('rock'), seed=k, n=8, m=5) for k in range(6)]; m.hull((-.75, 0, -.45), (.75, .85, .45), P); return [(.1, .9, 0)], (0, .92, 0)
@piece
def timber(m, R):
    [box(m, (x-.1, 0, -.1), (x+.1, 2.55, .1), 'wood', .03, hull=True, pen=PW) for x in (-1.2, 1.2)]; box(m, (-1.4, 2.5, -.12), (1.4, 2.74, .12), 'wood', .03, hull=True, pen=PW)
    for s in (-1, 1): tube(m, [(s*1.15, 1.95, 0), (s*.6, 2.52, 0)], .06, 'wood_d', 6)
    tube(m, [(.9, 2.5, .15), (.9, 2.25, .15)], .01, 'steel', 4); cyl(m, (.9, 2.02, .15), .06, .22, 'y', 'rust', 10); return [], None
@piece
def graves(m, R):
    for i in range(4):
        for j in range(2): x, z = -4.5+i*3, -1+j*2.6; m.v.blob((x, .02, z), (.42, .24, .95), *tx('soil'), seed=i*3+j, n=10, m=6, rough=.1); tube(m, [(x, 0, z-1), (x, .95, z-1)], .03, 'wood_d', 5); tube(m, [(x-.25, .7, z-1), (x+.25, .7, z-1)], .025, 'wood_d', 5); cyl(m, (x+.2, .02, z-.8), .025, .08, 'y', 'canvas', 7)
    return [(0, .05, .3)], None
@piece
def tank(m, R):
    cyl(m, (0, 0, 0), 1.05, .55, 'y', 'metal', 28); cyl(m, (0, 3.0, 0), 1.05, .45, 'y', 'metal', 28); m.v.cyl((0, .55, 0), .94, 2.45, 'y', *GLASS, n=28); m.v.blob((0, 1.65, 0), (.42, .95, .38), *tx('flesh'), seed=3, n=20, m=14)
    for k in range(6): a = k*math.pi/3; tube(m, [(math.cos(a)*1.0, .5, math.sin(a)*1.0), (math.cos(a)*1.0, 3.05, math.sin(a)*1.0)], .03, 'steel', 6)
    for y in (.5, 2.98): cyl(m, (0, y, 0), 1.1, .08, 'y', 'steel', 28)
    for k in range(4): a = k*1.6; tube(m, [(math.cos(a)*.3, 2.98, math.sin(a)*.3), (math.cos(a)*.34, 2.3, math.sin(a)*.34)], .025, 'flesh', 6)
    tube(m, [(0, 3.4, 0), (0, 5, 0)], .2, 'rust', 12); tube(m, [(.7, 3.4, 0), (.7, 5, 0)], .07, 'pipe', 8); box(m, (-.3, .1, 1.0), (.3, .45, 1.12), 'steel', .02); round_hull(m, 1.0, 0, 3.4); return [], None
@piece
def growth(m, R):
    for k in range(7): a, d = R.uniform(0, 6.28), R.uniform(0, 1.5); s = R.uniform(.4, 1.0); m.v.blob((math.cos(a)*d, s*.25, math.sin(a)*d), (s, s*.6, s*.85), *tx('flesh'), seed=k*3+R.randrange(50), n=16, m=9, rough=.3)
    for k in range(5): a = R.uniform(0, 6.28); tube(m, [(math.cos(a)*.6, .3, math.sin(a)*.6), (math.cos(a)*1.4, 1.6, math.sin(a)*1.1), (math.cos(a)*1.9, 3.4, math.sin(a)*1.4), (math.cos(a)*1.7, 7, math.sin(a)*1.2)], .09, 'flesh', 8)
    m.hull((-1.2, 0, -1), (1.2, .6, 1)); return [], None
@piece
def pram(m, R):
    [cyl(m, (x, .18, z), .17, .03, 'z', 'steel', 14) for x in (-.3, .3) for z in (-.24, .21)]; box(m, (-.42, .45, -.22), (.42, .75, .22), 'blanket_b', .06); tube(m, [(-.42, .7, -.2), (-.75, 1.0, -.2), (-.75, 1.0, .2), (-.42, .7, .2)], .014, 'steel', 5); m.v.blob((.22, .78, 0), (.26, .26, .23), *tx('blanket_b'), n=12, m=7, rough=.03); tube(m, [(-.3, .2, 0), (.3, .5, 0)], .012, 'steel', 4); return [], None

# ---- garrison and dive dock
@piece
def ammostack(m, R):
    for i in range(3):
        for j in range(3-(i == 2)):
            x = -.62+j*.62+(.3 if i == 2 else 0); d = R.uniform(-.03, .03); box(m, (x-.28, i*.27, -.24+d), (x+.28, i*.27+.25, .24+d), 'crate', .012); box(m, (x-.29, i*.27+.17, -.25+d), (x+.29, i*.27+.2, .25+d), 'steel', .004); box(m, (x-.1, i*.27+.08, .24+d), (x+.1, i*.27+.16, .252+d), 'yellow', .003)
    m.hull((-.92, 0, -.27), (.92, .52, .27), P); m.hull((-.6, .52, -.27), (.62, .8, .27), P); return [(-.3, .84, 0), (.35, .84, 0)], (0, .84, 0)
@piece
def target(m, R):       # a man cut out of plywood
    for q, h in ((((-.24, .55, -.015), (.24, 1.35, .015)), 1), (((-.13, 1.35, -.015), (.13, 1.7, .015)), 1)): box(m, *q, 'wood_p', .01, hull=True, pen=PW)
    for x in (-.2, .16): box(m, (x, 0, -.02), (x+.04, .6, .02), 'wood_d', .004)
    box(m, (-.3, 0, -.25), (.3, .05, .25), 'wood_d', .01); cyl(m, (0, 1.05, .015), .09, .004, 'z', 'rust', 16)
    for _ in range(6): cyl(m, (R.uniform(-.18, .18), R.uniform(.7, 1.6), .015), .012, .003, 'z', 'canvas', 6)
    return [], None
@piece
def gridboard(m, R):    # the touch screen of the power station; the rooms on it are machines of their own (Zone1..)
    W, H, Y = BOARD[:3]; w = W/2
    for x in (-w-.09, w): box(m, (x, 0, -.06), (x+.09, Y+H+.1, .13), 'metal', .015, hull=True); box(m, (x-.05, 0, -.45), (x+.14, .07, .5), 'steel', .01, hull=True)
    box(m, (-w, Y-.1, -.06), (w, Y, .16), 'metal', .015); box(m, (-w, Y+H, -.06), (w, Y+H+.1, .16), 'metal', .015); box(m, (-w, Y, -.05), (w, Y+H, .09), 'plate', .01); m.hull((-w, Y-.1, -.06), (w, Y+H+.1, .1), P)
    m.v.face([(-w, Y, .1), (w, Y, .1), (w, Y+H, .1), (-w, Y+H, .1)], (0, 0, 1), *tx('board'), [(1, 1), (0, 1), (0, 0), (1, 0)])
    box(m, (-w, Y-.16, .02), (w, Y-.1, .42), 'metal', .015, hull=True); [box(m, (-1.5+k*.62, Y-.1, .2), (-1.12+k*.62, Y-.085, .34), 'canvas', .004) for k in range(5)]
    for x in (-1.2, -.4, .4, 1.2): tube(m, [(x, .02, -.1), (x, Y+.2, -.1), (x, Y+.5, -.06)], .03, 'rust', 7)
    box(m, (-1.1, .02, -.22), (1.1, .5, -.02), 'crate', .02, hull=True); return [(0, Y-.06, .3)], (0, Y-.06, .3)
@piece
def wetrack(m, R):      # diving suits on hooks
    tube(m, [(-1.5, 2.05, 0), (1.5, 2.05, 0)], .025, 'steel', 6); [tube(m, [(x, 0, 0), (x, 2.05, 0)], .025, 'steel', 6) for x in (-1.5, 1.5)]; [box(m, (x-.05, 0, -.3), (x+.05, .05, .3), 'steel', .008) for x in (-1.5, 1.5)]
    dark = ('#(argb,8,8,3)color(0.035,0.04,0.045,1,co)', tx('canvas')[1])
    for k in range(5):
        x = -1.15+k*.56; m.v.blob((x, 1.5, 0), (.2, .38, .09), *dark, seed=k, n=12, m=9, rough=.12)
        for o in (-.09, .09): m.v.blob((x+o, .78, 0), (.085, .5, .08), *dark, seed=9+k, n=9, m=9, rough=.12)
        for o in (-.23, .23): m.v.blob((x+o, 1.4, 0), (.06, .36, .065), *dark, seed=20+k, n=8, m=8, rough=.12)
    m.hull((-1.5, 0, -.1), (1.5, 2.05, .1), P, fire=False); return [], None

@piece
def cell(m, R):         # the colonel's test chamber: three walls and a roof, the door is DFB_Celldoor
    for a, b in (((-1.3, 0, -1.1), (-1.18, 2.7, 1.1)), ((1.18, 0, -1.1), (1.3, 2.7, 1.1)), ((-1.18, 0, -1.1), (1.18, 2.7, -.98)), ((-1.3, 2.58, -1.1), (1.3, 2.7, 1.1))): box(m, a, b, 'plate', .015, hull=True)
    for x in (-1.36, 1.24): box(m, (x, 0, .98), (x+.12, 2.76, 1.2), 'metal', .02, hull=True)
    box(m, (-1.36, 2.44, .98), (1.36, 2.76, 1.2), 'metal', .02); box(m, (-1.24, 2.48, 1.2), (1.24, 2.7, 1.215), 'hazard', .006)
    for x in (-1.3, 1.3):
        o = 1 if x > 0 else -1
        for z in (-.7, 0, .7): box(m, (min(x, x+o*.05), .1, z-.05), (max(x, x+o*.05), 2.6, z+.05), 'steel', .008); [cyl(m, (x+o*.05 if o > 0 else x-.08, y, z), .025, .03, 'x', 'rust', 6) for y in (.3, 1.3, 2.3)]
    for k, x in enumerate((-.8, -.3, .4)): tube(m, [(x, 2.7, -.4), (x, 3.0, -.4+k*.1), (x, 3.3, -.9)], .04, 'rust', 7)
    tube(m, [(-.4, 2.55, -.6), (.4, 2.55, -.6)], .03, 'steel', 6); [tube(m, [(x, 2.55, -.6), (x, 1.9, -.75)], .012, 'steel', 5) for x in (-.35, .35)]; [cyl(m, (x-.05, 1.88, -.75), .055, .1, 'x', 'canvas', 12) for x in (-.35, .35)]      # straps
    for _ in range(9): x, y = R.uniform(-1, 1), R.uniform(.7, 2); tube(m, [(x, y, -.975), (x+.04, y-R.uniform(.1, .3), -.975)], .004, 'canvas', 4)       # scratches
    cyl(m, (.7, 0, -.55), .2, .38, 'y', 'steel', 16); return [], None

_cache = {}
def prop(kind, salt=0):
    k = (kind, salt)
    if k not in _cache: m = Model(); r = KINDS[kind](m, random.Random('%s%d' % k)); _cache[k] = (m, r[0], r[1])
    return _cache[k]


# ---------------------------------------------------------------- machines, doors, lamps, items
LAMP = tx('lamp')
def led(m, a, b, s='glow'): m.v.box(a, b, *LAMP, sels=(s,))


def singles(save):
    fl = tx('flesh')
    m = Model()          # door: origin on the boundary line at floor level, leaf on the +Z side, rises into the ceiling
    box(m, (-.86, .01, .22), (.86, 2.34, .34), 'metal', .02, sels=('door1',)); m.hull((-.86, .01, .22), (.86, 2.34, .34), P, ('door1',))
    for z, o in ((.34, 1), (.22, -1)):
        for x0, x1, y0, y1 in ((-.78, -.08, .15, .85), (.08, .78, .15, .85), (-.78, -.08, 1.35, 2.2), (.08, .78, 1.35, 2.2)): box(m, (x0, y0, z), (x1, y1, z+o*.025), 'metal', .018, sels=('door1',))
        box(m, (-.86, .95, z), (.86, 1.23, z+o*.018), 'hazard', .008, sels=('door1',)); [cyl(m, (x, y, z), .022, o*.03, 'z', 'steel', 6, sels=('door1',)) for x in (-.8, 0, .8) for y in (.08, .9, 1.28, 2.27)]
    for x in (-1.04, .88): box(m, (x, 0, -.26), (x+.16, 2.42, .42), 'steel', .02)
    box(m, (-1.04, 2.34, -.26), (1.04, 2.56, .42), 'steel', .02); box(m, (-.98, 2.38, .42), (.98, 2.52, .435), 'hazard', .003); led(m, (-.12, 2.6, .36), (.12, 2.68, .42), 'led')
    for n, p in (('door1_axis', (0, 0, .28)), ('door1_axis', (0, 1, .28)), ('door1_action', (0, 1.1, .28)), ('door1', (0, 1.1, .28))): m.m.point(n, p)
    save(m, 'Door', ['led'], 'door')
    m = Model()          # tram car door: slides sideways inside the car wall
    box(m, (-.72, .02, .1), (.72, .95, .14), 'yellow', .008, sels=('door1',)); box(m, (-.72, 1.9, .1), (.72, 2.1, .14), 'yellow', .008, sels=('door1',)); m.v.box((-.7, .95, .11), (.7, 1.9, .13), *GLASS, sels=('door1',)); m.hull((-.72, .02, .1), (.72, 2.1, .14), P, ('door1',))
    for x in (-.72, -.04, .64): box(m, (x, .95, .1), (x+.08, 1.9, .14), 'yellow', .006, sels=('door1',))
    led(m, (-.1, 2.18, -.03), (.1, 2.24, 0), 'led')
    for n, p in (('door1_axis', (0, 1, .12)), ('door1_axis', (1, 1, .12)), ('door1_action', (0, 1.1, .12)), ('door1', (0, 1.1, .12))): m.m.point(n, p)
    save(m, 'TramDoor', ['led'], 'tramdoor')
    m = Model(); box(m, (-.72, -.1, -.13), (.72, -.02, .13), 'metal', .015); led(m, (-.64, -.15, -.07), (.64, -.1, .07)); [box(m, (x, -.17, -.12), (x+.015, -.09, .12), 'steel', .003) for x in (-.6, -.3, 0, .3, .59)]; m.hull((-.7, -.14, -.12), (.7, -.02, .12), P); save(m, 'Lamp', ['glow'], 'lamp')
    m = Model(); cyl(m, (0, -.06, 0), .12, .06, 'y', 'steel', 16); m.v.cyl((0, -.22, 0), .09, .16, 'y', *LAMP, sels=('glow',)); m.hull((-.1, -.22, -.1), (.1, 0, .1), P); save(m, 'Beacon', ['glow'], 'lamp')
    m = Model(); turbine_body(m); box(m, (-.55, 0, .8), (.55, 1.25, 1.12), 'metal', .02, hull=True); [cyl(m, (-.35+k*.35, 1.05, 1.12), .08, .02, 'z', 'canvas', 14) for k in range(3)]; led(m, (-.4, .75, 1.12), (.4, .88, 1.135))
    for k in range(12): q = Model(); led(q, (-.09, -2.68, 1.85), (.09, -2.58, 1.87)); merge(m, q, (0, 0, 0), k*30)        # lamps deep in the pit, lit while it runs
    save(m, 'Turbine', ['glow'])
    m = Model()          # generator
    box(m, (-1.2, 0, -.6), (1.2, .18, .6), 'yellow', .02, hull=True); box(m, (-1.05, .18, -.42), (.15, 1.05, .42), 'metal', .04, hull=True); box(m, (.25, .18, -.45), (1.05, 1.4, .45), 'plate', .03, hull=True); [cyl(m, (-.9+k*.28, 1.05, 0), .09, .12, 'y', 'steel', 12) for k in range(4)]
    tube(m, [(-.8, 1.0, .3), (-.8, 1.35, .3), (.1, 1.35, .3), (.1, 2.4, .3)], .055, 'rust', 8); cyl(m, (-1.12, .55, 0), .3, .06, 'x', 'steel', 18); [box(m, (-.95+k*.15, .35, .42), (-.9+k*.15, .85, .45), 'steel', .005) for k in range(7)]; [cyl(m, (.45+k*.2, 1.2, .45), .07, .02, 'z', 'canvas', 12) for k in range(3)]; led(m, (.4, .9, .45), (.85, 1.0, .465)); save(m, 'Generator', ['glow'])
    W, H, Y = BOARD[:3]
    def key(m, u0, v0, u1, v1):       # one touch field: u, v from the lower left corner of the screen
        x0, x1 = W/2-u1, W/2-u0; uv = [(u1/W, 1-v0/H), (u0/W, 1-v0/H), (u0/W, 1-v1/H), (u1/W, 1-v1/H)]
        m.v.face([(x0, Y+v0, .112), (x1, Y+v0, .112), (x1, Y+v1, .112), (x0, Y+v1, .112)], (0, 0, 1), *tx('board'), uv, ('glow',)); m.hull((x0, Y+v0, .1), (x1, Y+v1, .125), P)
    for r in range(1, 12):
        m = Model()
        for _, (x0, z0, x1, z1) in zone(r): (u0, v0), (u1, v1) = on_board(x0, z0), on_board(x1, z1); key(m, u0+.004, v0+.004, u1-.004, v1-.004)
        save(m, 'Zone%d' % r, ['glow'], 'touch')
    for i, u in enumerate(SLOTS): m = Model(); key(m, u, H-.11, u+.1, H-.04); save(m, 'Gridslot%d' % (i+1), ['glow'], 'touch')
    m = Model()          # console
    box(m, (-1.3, 0, 0), (1.3, .74, .7), 'metal', .025, hull=True); m.v.face([(-1.3, .74, .72), (1.3, .74, .72), (1.3, .92, .18), (-1.3, .92, .18)], (0, 1, .4), *tx('steel'), [(0, .3), (1.3, .3), (1.3, 0), (0, 0)])
    for k in range(26): x = -1.15+(k % 13)*.19; z = .3+(k//13)*.18; cyl(m, (x, .9-(z-.18)*.33, z), .022, .025, 'y', ('rust', 'yellow', 'canvas')[k % 3], 6)
    for i in range(3): x = -1.18+i*.8; box(m, (x-.03, .92, .02), (x+.79, 1.56, .14), 'metal', .02); m.v.box((x+.02, .97, .14), (x+.74, 1.5, .15), *tx('screen'), scale=0, sels=('glow',))
    m.hull((-1.3, .74, 0), (1.3, 1.56, .2), P); save(m, 'Console', ['glow'])
    m = Model(); box(m, (-.62, 0, 0), (.62, .85, .8), 'metal', .03, hull=True); cyl(m, (0, .85, .4), .38, .26, 'y', 'steel', 28); cyl(m, (0, 1.11, .4), .34, .07, 'y', 'metal', 28, .2); [cyl(m, (.25*math.cos(k*math.pi/4), 1.1, .4+.25*math.sin(k*math.pi/4)), .03, .1, 'y', 'canvas', 8) for k in range(8)]; m.hull((-.36, .85, .04), (.36, 1.2, .76), P); led(m, (-.4, .5, .8), (.4, .6, .812)); [cyl(m, (-.3+k*.2, .35, .8), .035, .02, 'z', 'rust', 8) for k in range(4)]; save(m, 'Centrifuge', ['glow'])
    m = Model(); box(m, (-.5, 0, 0), (.5, 1.0, .6), 'metal', .025, hull=True); box(m, (-.4, 1.0, 0), (.4, 1.52, .33), 'crate', .025, hull=True); m.v.box((-.32, 1.07, .33), (.32, 1.45, .34), *tx('screen'), scale=0, sels=('glow',)); box(m, (-.15, 1.0, .38), (.15, 1.05, .58), 'hazard', .01); [box(m, (-.36+(k % 9)*.08, 1.0, .4+(k//9)*.05), (-.3+(k % 9)*.08, 1.015, .435+(k//9)*.05), 'canvas', .004) for k in range(18) if not 2 < k % 9 < 6]; save(m, 'Encoder', ['glow'])
    m = Model(); box(m, (-.14, 1.08, 0), (.14, 1.52, .09), 'metal', .015, hull=True); led(m, (-.09, 1.4, .09), (.09, 1.45, .1)); box(m, (-.1, 1.18, .09), (.1, 1.24, .13), 'hazard', .008); [box(m, (-.07+(k % 3)*.05, 1.28+(k//3)*.035, .09), (-.035+(k % 3)*.05, 1.305+(k//3)*.035, .1), 'canvas', .003) for k in range(9)]; tube(m, [(0, 1.52, .04), (0, 2.6, .04)], .018, 'steel', 6); save(m, 'Reader', ['glow'])
    m = Model()          # valve
    tube(m, [(0, 0, .25), (0, 4.6, .25)], .14, 'rust', 14); [cyl(m, (0, y, .25), .2, .06, 'y', 'steel', 14) for y in (.7, .78, 1.7, 1.78)]; cyl(m, (0, 1.2, .3), .05, .35, 'z', 'steel', 10); cyl(m, (0, 1.2, .25), .17, .14, 'z', 'plate', 12); ring = [(.3*math.cos(k*math.pi/10), 1.2+.3*math.sin(k*math.pi/10), .63) for k in range(21)]; tube(m, ring, .022, 'hazard', 7)
    for a in range(5): tube(m, [(0, 1.2, .62), (.3*math.cos(a*1.2566), 1.2+.3*math.sin(a*1.2566), .63)], .014, 'hazard', 5)
    led(m, (-.07, 1.88, .38), (.07, 1.94, .41)); m.hull((-.32, .85, .1), (.32, 1.95, .66), P); m.hull((-.14, 0, .11), (.14, 4.6, .39), P); save(m, 'Valve', ['glow'])
    m = Model(); box(m, (-1.1, 0, 0), (1.1, 2.4, 1.2), 'plate', .05, hull=True); cyl(m, (0, 1.15, 1.2), .56, .1, 'z', 'steel', 28); m.v.cyl((0, 1.15, 1.3), .36, .02, 'z', *LAMP, n=24, sels=('glow',)); [box(m, (-.36+k*.12, .85, 1.32), (-.33+k*.12, 1.45, 1.345), 'rust', .005) for k in range(7)]; [box(m, (-1.15, y, -.02), (1.15, y+.1, 1.25), 'steel', .015) for y in (.1, 1.9)]; cyl(m, (0, 2.4, .6), .32, 4.6, 'y', 'rust', 16); decal(m, (0, 2.0, 1.21), (0, 0, 1), 1.4, 2); save(m, 'Incinerator', ['glow'])
    m = Model(); box(m, (-.5, 0, 0), (.5, 2.0, .55), 'metal', .02, hull=True); box(m, (-.44, .08, .55), (.44, 1.85, .575), 'yellow', .012); m.v.box((-.25, 1.2, .576), (.25, 1.65, .582), *GLASS); box(m, (.32, .9, .575), (.37, 1.15, .62), 'steel', .008); led(m, (-.2, 1.9, .55), (.2, 1.95, .565)); save(m, 'Locker', ['glow'])
    m = Model(); box(m, (-1.2, 0, 0), (1.2, 2.6, .15), 'steel', .03, hull=True); box(m, (-1.2, 1.05, .15), (1.2, 1.4, .165), 'hazard', .005); cyl(m, (0, 1.25, .15), .42, .1, 'z', 'plate', 28); tube(m, [(.32*math.cos(k*math.pi/10), 1.25+.32*math.sin(k*math.pi/10), .34) for k in range(21)], .024, 'rust', 8); [tube(m, [(0, 1.25, .3), (.32*math.cos(a), 1.25+.32*math.sin(a), .34)], .016, 'rust', 5) for a in (.5, 2.6, 4.7)]; [box(m, (s*1.05-.1, y, .15), (s*1.05+.1, y+.25, .25), 'plate', .02) for s in (-1, 1) for y in (.4, 1.9)]; led(m, (-.2, 2.3, .15), (.2, 2.38, .165)); save(m, 'Lever', ['glow'])
    m = Model(); box(m, (-.22, .95, 0), (.22, 1.55, .1), 'metal', .015); box(m, (-.16, 1.15, .1), (.16, 1.4, .108), 'steel', .003); cyl(m, (0, 1.05, .1), .04, .03, 'z', 'rust', 12); led(m, (-.12, 1.44, .1), (.12, 1.49, .112)); m.hull((-.22, .95, 0), (.22, 1.55, .1), P); save(m, 'Trampanel', ['glow'])
    m = Model(); box(m, (-.05, 0, -.05), (.05, 1.62, 0), 'yellow', .01, hull=True); box(m, (-.2, 0, -.2), (.2, .03, .1), 'steel', .008); box(m, (-.16, 1.05, 0), (.16, 1.55, .09), 'yellow', .015); box(m, (-.11, 1.2, .09), (.11, 1.36, .098), 'steel', .003); cyl(m, (0, 1.28, .098), .045, .03, 'z', 'rust', 14); led(m, (-.1, 1.42, .09), (.1, 1.48, .102)); m.hull((-.16, 1.05, 0), (.16, 1.55, .09), P); save(m, 'Tramcall', ['glow'])
    m = Model(mass=20000)          # surface hatch: concrete portal dug into the slope
    for a, b in (((-2.6, -4, -3), (-1.5, 3.2, 1.5)), ((1.5, -4, -3), (2.6, 3.2, 1.5)), ((-1.5, 2.7, -3), (1.5, 3.2, 1.5)), ((-1.5, -4, -3), (1.5, 0, 1.5))): box(m, a, b, 'wall_b', .06, hull=True, pen=PEN_CONCRETE)
    box(m, (-1.5, 0, -.3), (1.5, 2.7, 0), 'steel', .02, hull=True); m.road(-1.5, 0, 1.5, 1.5); box(m, (-1.4, 1.2, 0), (1.4, 1.55, .02), 'hazard', .005); cyl(m, (0, 1.0, 0), .3, .1, 'z', 'plate', 20); led(m, (-.2, 2.45, 0), (.2, 2.55, .02)); save(m, 'Hatch', ['glow'])
    for i, r in enumerate(((.42, .36, .34), (.3, .26, .28), (.2, .3, .2))): m = Model(); m.v.blob((0, 0, 0), r, *fl, seed=40+i, n=20, m=14, rough=.4, sels=('glow',)); save(m, 'Flesh%s' % 'ABC'[i], ['glow'], 'flesh')
    # ---- garrison, dive dock
    def bottle(m, x, y, z, h=.62, r=.09, t='yellow'): cyl(m, (x, y, z), r, h, 'y', t, 18); m.v.blob((x, y+h, z), (r, r*.7, r), *tx(t), seed=1, n=14, m=8, rough=0); cyl(m, (x, y+h+.05, z), .022, .06, 'y', 'steel', 8)
    m = Model(); box(m, (-1.0, 0, 0), (1.0, .8, .7), 'metal', .03, hull=True); box(m, (-.95, .8, 0), (.95, 1.35, .3), 'plate', .02, hull=True); m.v.box((-.85, .9, .3), (-.1, 1.28, .31), *tx('screen'), scale=0, sels=('glow',)); cyl(m, (.5, .8, .5), .12, .05, 'y', 'hazard', 18); cyl(m, (.5, .85, .5), .025, .03, 'y', 'steel', 8); [cyl(m, (.1+(k % 5)*.16, 1.0+(k//5)*.16, .3), .03, .03, 'z', ('rust', 'yellow', 'canvas')[k % 3], 8) for k in range(10)]; decal(m, (0, .4, .701), (0, 0, 1), .5, 2); save(m, 'Commander', ['glow'])
    m = Model(); box(m, (-.55, .75, 0), (.55, 1.55, .3), 'crate', .02, hull=True); box(m, (-.5, .8, .3), (.5, 1.5, .315), 'metal', .008); [box(m, (x-.12, 1.0, .315), (x+.12, 1.3, .33), 'canvas', .01) for x in (-.27, .27)]; [cyl(m, (x+o, 1.15, .33), .045, .05, 'z', 'steel', 14) for x in (-.27, .27) for o in (-.055, .055)]; led(m, (-.2, 1.42, .315), (.2, 1.47, .325)); save(m, 'Nvgcase', ['glow'])
    m = Model(); box(m, (-.7, 0, 0), (.7, 2.0, .12), 'metal', .015, hull=True); box(m, (-.7, 0, .12), (.7, .12, .55), 'steel', .01, hull=True); [bottle(m, x, .12, .33) for x in (-.5, -.25, 0, .25, .5)]; box(m, (-.7, .5, .44), (.7, .54, .47), 'steel', .005); led(m, (-.2, 1.85, .12), (.2, 1.9, .132)); [m.v.blob((x, 1.4, .2), (.1, .07, .06), '#(argb,8,8,3)color(0.03,0.03,0.035,1,co)', tx('canvas')[1], seed=5, n=10, m=7, rough=.1) for x in (-.4, 0, .4)]; m.hull((-.62, .12, .22), (.62, .85, .46), P); save(m, 'Divelocker', ['glow'])
    m = Model(); box(m, (-.8, 0, 0), (.8, .12, .8), 'yellow', .02, hull=True); cyl(m, (-.75, .45, .4), .28, 1.0, 'x', 'metal', 24); box(m, (.3, .12, .1), (.75, .95, .7), 'plate', .03, hull=True); cyl(m, (.52, .95, .4), .1, .15, 'y', 'steel', 14); [cyl(m, (-.5+k*.3, .8, .55), .07, .02, 'z', 'canvas', 14) for k in range(2)]; tube(m, [(.5, .8, .7), (.5, .7, 1.0), (.1, .2, .95), (-.2, .1, .9)], .02, 'rust', 6); m.hull((-.76, .12, .12), (.26, .76, .68), P); led(m, (.36, .8, .7), (.66, .87, .712)); save(m, 'Compressor', ['glow'])
    m = Model(); box(m, (-.28, .7, 0), (.28, 1.75, .18), 'hazard', .02, hull=True); box(m, (-.22, .78, .18), (.22, 1.5, .2), 'metal', .01); tube(m, [(0, 1.0, .2), (0, 1.45, .45)], .025, 'steel', 8); cyl(m, (0, 1.42, .42), .04, .12, 'z', 'rust', 10); led(m, (-.18, 1.58, .18), (.18, 1.66, .195)); tube(m, [(0, 1.75, .09), (0, 4.8, .09)], .05, 'rust', 8); save(m, 'Floodlever', ['glow'])
    # ---- helipad and crash
    rnd = random.Random(77)
    m = Model(); box(m, (-1.3, 0, 0), (1.3, .75, .7), 'wood_d', .015, hull=True, pen=PW); box(m, (-1.15, .75, .02), (-.2, 1.5, .5), 'metal', .02); box(m, (-.1, .75, .02), (.6, 1.25, .45), 'crate', .02); [cyl(m, (-1.05+k*.17, 1.35, .5), .035, .03, 'z', 'canvas', 10) for k in range(5)]; cyl(m, (-.7, 1.0, .5), .14, .015, 'z', 'steel', 20)
    led(m, (-.05, 1.05, .45), (.2, 1.13, .465)); tube(m, [(.9, .77, .3), (.9, .95, .3), (.86, 1.05, .36)], .015, 'steel', 6); tube(m, [(-.6, 1.5, .2), (-.6, 3.8, .1)], .012, 'steel', 5); m.hull((-1.15, .75, .02), (.6, 1.5, .5), P); save(m, 'Radioset', ['glow'])
    m = Model(); box(m, (-.4, .8, 0), (.4, 1.9, .22), 'hazard', .02, hull=True); box(m, (-.33, .88, .22), (.33, 1.6, .24), 'metal', .01); box(m, (-.03, 1.0, .24), (.03, 1.45, .36), 'steel', .01); cyl(m, (0, 1.45, .33), .06, .08, 'z', 'rust', 12); led(m, (-.25, 1.7, .22), (.25, 1.8, .235)); tube(m, [(0, 1.9, .1), (0, 11.4, .1)], .04, 'steel', 6); save(m, 'Roofswitch', ['glow'])
    m = Model(); box(m, (-.8, .3, 0), (.8, 2.3, .4), 'metal', .03, hull=True); cyl(m, (-.15, 1.4, .4), .55, .04, 'z', 'steel', 28); [box(m, (-.68, 1.0+k*.13, .44), (.38, 1.03+k*.13, .455), 'plate', .004) for k in range(7)]; led(m, (.5, 1.9, .4), (.7, 1.98, .415)); cyl(m, (.6, 1.3, .4), .07, .07, 'z', 'rust', 12); tube(m, [(-.2, 2.3, .2), (-.2, 4, .2)], .22, 'corr_b', 12); save(m, 'Vent', ['glow'])
    m = Model(); cyl(m, (0, 0, .7), .62, 1.0, 'y', 'metal', 28); cyl(m, (0, 1.0, .7), .5, .08, 'y', 'hazard', 28); cyl(m, (0, 1.08, .7), .3, .05, 'y', 'steel', 24); [cyl(m, (.56*math.cos(k*math.pi/4), .98, .7+.56*math.sin(k*math.pi/4)), .035, .08, 'y', 'steel', 8) for k in range(8)]; box(m, (-.35, .35, 1.27), (.35, .75, 1.33), 'hazard', .01); led(m, (-.15, .82, 1.27), (.15, .9, 1.325)); m.hull((-.55, 0, .15), (.55, 1.13, 1.25), P); save(m, 'Cask', ['glow'])
    m = Model(); box(m, (-.35, 1.0, 0), (.35, 1.8, .25), 'crate', .02, hull=True); box(m, (-.3, 1.05, .25), (.3, 1.66, .27), 'canvas', .01); box(m, (-.06, 1.2, .27), (.06, 1.52, .28), 'rust', .003); box(m, (-.16, 1.3, .27), (.16, 1.42, .28), 'rust', .003); led(m, (-.2, 1.71, .25), (.2, 1.76, .262)); save(m, 'Maskbox', ['glow'])
    m = Model()          # rupture: a black hole with broken concrete and bent bars round it
    n = 22; ring = [((.85+.28*rnd.random())*math.cos(k*2*math.pi/n), 1.3+(.95+.25*rnd.random())*math.sin(k*2*math.pi/n)) for k in range(n)]
    for k in range(n): a, b = ring[k], ring[(k+1) % n]; m.v.face([(0, 1.3, .03), (a[0], a[1], .03), (b[0], b[1], .03)], (0, 0, 1), '#(argb,8,8,3)color(0.01,0.01,0.012,1,co)', tx('rock')[1], [(0, 0), (0, 1), (1, 1)])
    for k in range(n):
        x, y = ring[k]; r = .14+.12*rnd.random(); m.v.blob((x*1.04, 1.3+(y-1.3)*1.04, .07), (r*1.3, r, .13), *tx('wall_b'), seed=k, n=8, m=6, rough=.5)
        if k % 2: tube(m, [(x*1.02, y, .05), (x*.75, 1.3+(y-1.3)*.78, .12+.25*rnd.random()), (x*.6, 1.3+(y-1.3)*.62, .3*rnd.random()+.05)], .012, 'rust', 5)
    for k in range(9): r = .1+.14*rnd.random(); m.v.blob((rnd.uniform(-1.1, 1.1), r*.5, rnd.uniform(.15, .8)), (r*1.2, r*.7, r), *tx('wall_b'), seed=60+k, n=8, m=6, rough=.5)
    m.hull((-1.15, .1, 0), (1.15, 2.45, .1), P); save(m, 'Breach')
    m = Model(); [box(m, (-1.0+k*.68, .35, .1+.02*(k % 2)), (-.34+k*.68, 2.3, .13+.02*(k % 2)), ('plate', 'rust', 'metal')[k], .008) for k in range(3)]; [box(m, (-1.15, y, .15), (1.15, y+.09, .2), 'steel', .01) for y in (.7, 1.8)]; [cyl(m, (x, y+.045, .2), .03, .03, 'z', 'rust', 8) for x in (-1.05, -.35, .35, 1.05) for y in (.7, 1.8)]; save(m, 'Breachplate')
    m = Model(mass=20000)          # roof of the pad: two steel leaves
    for x0, x1 in ((-6, -.03), (.03, 6)):
        box(m, (x0, .02, -5.5), (x1, .2, 5.5), 'plate', .03, hull=True); [box(m, (x0+.3, -.18, z-.12), (x1-.3, .02, z+.12), 'rust', .02) for z in (-4.4, -2.2, 0, 2.2, 4.4)]
    box(m, (-.25, -.03, -5.5), (-.03, .02, 5.5), 'hazard', .005); box(m, (.03, -.03, -5.5), (.25, .02, 5.5), 'hazard', .005); save(m, 'Padroof')
    m = Model(); q = [(-6, 0, -5.5), (6, 0, -5.5), (6, 0, 5.5), (-6, 0, 5.5)]; m.v.face(q, (0, -1, 0), *LAMP, [(0, 0), (1, 0), (1, 1), (0, 1)], ('glow',)); [box(m, (-6, -.5-.1*(k % 2), z-.1), (6, -.3-.1*(k % 2), z+.1), 'rust', .02) for k, z in enumerate((-3.4, .4, 3.2))]; m.hull((-6, 0, -5.5), (6, .2, 5.5), P); save(m, 'Padsky', ['glow'])
    m = Model()          # what the crash leaves round the wreck
    for k in range(26):
        a = rnd.uniform(0, 6.28); d = rnd.uniform(1.5, 3.1); r = .12+.3*rnd.random()**2; m.v.blob((d*2.3*math.cos(a), r*.4, d*math.sin(a)), (r*1.3, r*.7, r), *tx('wall_b'), seed=k, n=8, m=6, rough=.5)
    for a, b in (((-7, .1, -2.6), (-1, 1.6, -3.1)), ((3, .05, 3.1), (8, .6, 2.2)), ((5.5, 0, -2.5), (6.2, 3.4, -2.9))): tube(m, [a, b], .09, 'rust', 6)
    for k in range(7): x, z = rnd.uniform(-7, 7), rnd.choice((-1, 1))*rnd.uniform(2, 3.2); box(m, (x, .02, z), (x+.5+rnd.random(), .06+.1*rnd.random(), z+.4), rnd.choice(('plate', 'corr', 'yellow')), .01)
    save(m, 'Padrubble')
    # ---- Project Draug: the door of the chamber, its lock, and the papers on the walls
    m = Model(); box(m, (-1.22, .01, 1.02), (1.22, 2.46, 1.14), 'metal', .02, hull=True); box(m, (-1.1, .1, 1.14), (1.1, 1.3, 1.165), 'plate', .015); box(m, (-1.22, 1.36, 1.14), (1.22, 1.5, 1.16), 'hazard', .006)
    box(m, (-.36, 1.62, 1.14), (.36, 1.9, 1.18), 'steel', .01); m.v.box((-.29, 1.68, 1.165), (.29, 1.84, 1.185), '#(argb,8,8,3)color(0.01,0.012,0.015,1,co)', tx('canvas')[1], scale=0); [cyl(m, (-.25+k*.125, 1.66, 1.19), .011, .2, 'y', 'rust', 6) for k in range(5)]
    for y in (.4, 1.4, 2.2): box(m, (-1.2, y-.07, 1.16), (-.75, y+.07, 1.24), 'rust', .012); box(m, (.75, y-.07, 1.16), (1.2, y+.07, 1.24), 'rust', .012)
    save(m, 'Celldoor', [], 'piece')
    m = Model(); box(m, (-.3, .85, 0), (.3, 1.7, .2), 'hazard', .02, hull=True); box(m, (-.25, .9, .2), (.25, 1.5, .215), 'plate', .01); box(m, (-.07, 1.05, .215), (.07, 1.35, .24), 'steel', .008); tube(m, [(0, 1.12, .24), (0, 1.3, .36)], .02, 'steel', 8); cyl(m, (-.06, 1.3, .36), .03, .12, 'x', 'rust', 12); led(m, (-.2, 1.56, .2), (.2, 1.62, .212)); [tube(m, [(x, 1.7, .1), (x, 3.3, .1)], .025, 'rust', 7) for x in (-.15, .15)]; save(m, 'Cellpanel', ['glow'])
    paper = ('#(argb,8,8,3)color(0.62,0.58,0.47,1,co)', tx('canvas')[1]); ink = ('#(argb,8,8,3)color(0.06,0.06,0.07,1,co)', tx('canvas')[1])
    m = Model(); box(m, (-.19, 1.2, 0), (.19, 1.72, .025), 'wood_d', .006, hull=True); m.v.box((-.165, 1.22, .025), (.165, 1.66, .031), *paper, scale=0); m.v.box((-.15, 1.235, .031), (.17, 1.65, .035), *paper, scale=0); box(m, (-.07, 1.655, .025), (.07, 1.7, .055), 'steel', .006); led(m, (-.17, 1.7, .025), (-.13, 1.715, .035))
    m.v.box((-.05, 1.6, .035), (.13, 1.618, .037), *ink, scale=0); [m.v.box((-.13+(k*37 % 11)*.012, 1.56-k*.024, .035), (.13, 1.566-k*.024, .0365), *ink, scale=0) for k in range(11)]; m.v.box((-.13, 1.25, .035), (-.03, 1.275, .037), '#(argb,8,8,3)color(0.4,0.03,0.02,1,co)', tx('canvas')[1], scale=0); save(m, 'Dossier', ['glow'])
    def item(cls, fn):
        m = Model(house=False, mass=5); fn(m)
        if cls in ('Injector', 'NightEye'):     # half a turn: the inject animation wants the needle at -X
            for l in (m.v, m.g, m.w, m.f, m.m, m.r): l.pts = [(-p[0], p[1], -p[2], *p[3:]) for p in l.pts]; l.nor = [(-n[0], n[1], -n[2], *n[3:]) for n in l.nor]
        save(m, cls, [], 'item')
    H = lambda m, a, b: m.hull(a, b, P)
    def shaft(m): cyl(m, (-.35, .05, 0), .032, .7, 'x', 'steel', 14); cyl(m, (-.12, .05, 0), .05, .18, 'x', 'rust', 14); cyl(m, (.25, .05, 0), .042, .05, 'x', 'steel', 14); H(m, (-.35, 0, -.05), (.35, .1, .05))
    def blades(m, x=0):
        cyl(m, (x-.03, .2, 0), .06, .06, 'x', 'steel', 14)
        for i in range(14):
            a = i*math.pi/7; c, s = math.cos(a), math.sin(a)
            for f in ((-1, 0, 0), (1, 0, 0)): m.v.face([(x-.02, .2+c*.05-s*.02, s*.05+c*.02), (x+.02, .2+c*.05+s*.02, s*.05-c*.02), (x+.02, .2+c*.2+s*.03, s*.2-c*.03), (x-.02, .2+c*.2-s*.03, s*.2+c*.03)], f, *tx('steel'), uv=[(0, 0), (.1, 0), (.1, .2), (0, .2)])
    def bl(m): blades(m); H(m, (-.04, 0, -.2), (.04, .4, .2))
    def rotor(m): cyl(m, (-.35, .2, 0), .035, .7, 'x', 'steel', 14); [blades(m, x) for x in (-.15, 0, .15)]; H(m, (-.35, 0, -.2), (.35, .4, .2))
    def coil(m): cyl(m, (0, 0, 0), .06, .14, 'y', 'metal', 16); cyl(m, (0, .14, 0), .025, .05, 'y', 'rust', 10); [cyl(m, (0, .02+k*.03, 0), .064, .012, 'y', 'yellow', 16) for k in range(4)]; H(m, (-.06, 0, -.06), (.06, .19, .06))
    def spool(m): cyl(m, (-.12, .15, 0), .15, .02, 'x', 'wood', 20); cyl(m, (.1, .15, 0), .15, .02, 'x', 'wood', 20); [cyl(m, (-.098+k*.02, .15, 0), .11, .016, 'x', 'rust' if k % 3 else 'yellow', 16) for k in range(10)]; H(m, (-.12, 0, -.15), (.12, .3, .15))
    def vial(t):
        def f(m): m.v.cyl((0, 0, 0), .018, .1, 'y', *GLASS, n=12); cyl(m, (0, .1, 0), .02, .02, 'y', 'steel', 12); cyl(m, (0, .003, 0), .015, .06 if t == 'flesh' else .006, 'y', t, 10); H(m, (-.02, 0, -.02), (.02, .12, .02))
        return f
    def cart(m): box(m, (-.05, 0, -.03), (.05, .03, .03), 'canvas', .004); box(m, (-.04, .03, -.02), (.04, .034, .02), 'flesh', .001); H(m, (-.05, 0, -.03), (.05, .03, .03))
    def card(t):
        def f(m): box(m, (-.045, 0, -.03), (.045, .006, .03), t, .001, .1); H(m, (-.045, 0, -.03), (.045, .012, .03))
        return f
    def core(m): m.v.blob((0, .12, 0), (.14, .12, .13), *fl, seed=9, rough=.35, n=18, m=12); H(m, (-.13, 0, -.12), (.13, .24, .12))
    def tubei(m): m.v.cyl((0, .03, 0), .025, .09, 'y', *GLASS, n=14); cyl(m, (0, 0, 0), .024, .03, 'y', 'steel', 12); cyl(m, (0, .04, 0), .009, .06, 'y', 'rust', 8); H(m, (-.026, 0, -.026), (.026, .12, .026))
    def platei(m): box(m, (-.45, 0, -.35), (.45, .025, .35), 'plate', .006, hull=True); [cyl(m, (x, .025, z), .02, .006, 'y', 'rust', 8) for x in (-.38, .38) for z in (-.28, .28)]
    def isotope(m):
        cyl(m, (0, 0, 0), .12, .34, 'y', 'yellow', 20); cyl(m, (0, .05, 0), .125, .03, 'y', 'hazard', 20); cyl(m, (0, .26, 0), .125, .03, 'y', 'hazard', 20); cyl(m, (0, .34, 0), .07, .04, 'y', 'steel', 14); tube(m, [(-.08, .34, 0), (-.08, .44, 0), (.08, .44, 0), (.08, .34, 0)], .012, 'steel', 6); H(m, (-.12, 0, -.12), (.12, .44, .12))
    def divetank(m):    # lies along Y like a rifle on the back
        cyl(m, (0, -.3, 0), .085, .55, 'y', 'yellow', 18); m.v.blob((0, .25, 0), (.085, .07, .085), *tx('yellow'), seed=1, n=14, m=8, rough=0); cyl(m, (0, .29, 0), .022, .06, 'y', 'steel', 8); [cyl(m, (0, y, 0), .09, .03, 'y', 'canvas', 18) for y in (-.18, .1)]; box(m, (-.035, .33, -.02), (.035, .37, .02), 'steel', .006); tube(m, [(.03, .35, 0), (.12, .3, 0), (.13, .05, 0), (.11, -.1, 0)], .012, 'canvas', 6); m.v.blob((.11, -.13, 0), (.035, .035, .03), *tx('steel'), seed=2, n=10, m=7, rough=0); H(m, (-.09, -.3, -.09), (.14, .37, .09))
    def key_(m): box(m, (-.03, 0, -.02), (.03, .012, .02), 'rust', .003); tube(m, [(.03, .006, 0), (.1, .006, 0)], .005, 'steel', 6); [box(m, (x, .002, 0), (x+.008, .01, .018), 'steel', .001) for x in (.075, .09)]; H(m, (-.03, 0, -.02), (.1, .02, .02))
    def injector(m):
        cyl(m, (-.055, .016, 0), .014, .1, 'x', 'canvas', 14); cyl(m, (.045, .016, 0), .015, .012, 'x', 'hazard', 14); cyl(m, (.057, .016, 0), .008, .018, 'x', 'steel', 10); cyl(m, (.075, .016, 0), .0015, .02, 'x', 'steel', 6)
        cyl(m, (-.075, .016, 0), .009, .022, 'x', 'yellow', 12); m.v.cyl((-.02, .017, 0), .0145, .035, 'x', *GLASS, n=14); H(m, (-.075, 0, -.016), (.095, .034, .016))
    def leash(m):           # a coil, a dish and a handle. Forward is +X like the other things for the hand
        box(m, (-.2, .03, -.035), (.1, .11, .035), 'plate', .01); box(m, (-.17, -.09, -.02), (-.11, .04, .02), 'canvas', .012); tube(m, [(-.1, .03, 0), (-.05, -.03, 0), (-.02, .03, 0)], .005, 'steel', 6)
        cyl(m, (.1, .07, 0), .02, .2, 'x', 'steel', 12); [cyl(m, (.12+k*.028, .07, 0), .036, .012, 'x', 'rust', 18) for k in range(6)]; cyl(m, (.3, .07, 0), .03, .03, 'x', 'steel', 18, .075); cyl(m, (.33, .07, 0), .078, .01, 'x', 'metal', 20); cyl(m, (.34, .07, 0), .012, .05, 'x', 'yellow', 8)
        [m.v.cyl((-.17+k*.034, .125, 0), .012, .03, 'y', *GLASS, n=10) for k in range(8)]; box(m, (-.19, .108, -.018), (.09, .126, .018), 'metal', .004); tube(m, [(-.2, .07, .03), (-.1, .06, .06), (.05, .06, .055), (.12, .07, .035)], .007, 'canvas', 6); H(m, (-.2, -.09, -.04), (.38, .16, .04))
    def nighteye(m):        # shorter and thicker than the tracker, two needles
        box(m, (-.05, .002, -.022), (.045, .036, .022), 'plate', .008); m.v.cyl((-.03, .038, 0), .012, .055, 'x', *GLASS, n=14); [cyl(m, (.045, .018, z), .007, .016, 'x', 'steel', 10) for z in (-.011, .011)]; [cyl(m, (.061, .018, z), .0013, .02, 'x', 'steel', 6) for z in (-.011, .011)]
        cyl(m, (-.068, .019, 0), .012, .018, 'x', 'hazard', 12); H(m, (-.068, 0, -.024), (.082, .05, .024))
    for c, f in (('Injector', injector), ('Leash', leash), ('NightEye', nighteye), ('DiveTank', divetank), ('CommandKey', key_), ('RadioTube', tubei), ('SteelPlate', platei), ('Isotope', isotope), ('TurbineShaft', shaft), ('TurbineBlades', bl), ('TurbineRotor', rotor), ('IgnitionCoil', coil), ('CableSpool', spool), ('SampleVial', vial('steel')), ('SampleVialFull', vial('flesh')), ('BioMarker', cart), ('KeycardBlank', card('tile_w')), ('KeycardRaw', card('steel')), ('LabKeycard', card('hazard')), ('FleshCore', core)): item(c, f)
