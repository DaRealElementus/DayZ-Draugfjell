"""Plain figures and a plain helicopter for the preview pictures only. In the game these are DayZ's own infected and its crashed UH-1Y."""
import math, os, random, sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
from kit import Model, tx, tube, box, cyl
def figure(path, seed):
    r = random.Random(seed); m = Model(); u = r.uniform; body, legs, skin = r.choice(('canvas', 'wood_d', 'plate', 'plaster_g')), r.choice(('wall_d', 'canvas', 'rock')), 'plaster_w'
    lean, s, tw = u(.12, .42), u(.25, .5)*r.choice((-1, 1)), u(-.12, .12); hip = (0, .92, 0); neck = (tw, 1.45, lean)
    m.v.blob((tw*.65, 1.27, lean*.68), (.2, .27, .14), *tx(body), seed=seed, n=20, m=14, rough=.05); m.v.blob((tw*.2, 1.0, lean*.15), (.165, .17, .125), *tx(body), seed=seed+1, n=18, m=12, rough=.04)
    m.v.blob((tw*1.2, 1.64, lean+.09), (.088, .125, .105), *tx(skin), seed=seed, n=16, m=12, rough=.05); tube(m, [neck, (tw*1.1, 1.58, lean+.06)], .055, skin, 8)
    for sd in (-1, 1):
        st = s*sd; hx = .1*sd; knee = (hx*1.1, .5, st*.55+.12); foot = (hx, .08+max(0, -st)*.5, st-.05)
        tube(m, [(hx, .95, 0), ((hx+knee[0])/2, .72, knee[2]*.55), knee], .078, legs, 10); tube(m, [knee, foot], .057, legs, 10); m.v.blob((foot[0], foot[1]-.02, foot[2]+.07), (.05, .05, .13), *tx('rock'), seed=1, n=10, m=6, rough=.05); m.v.blob(knee, (.075, .08, .075), *tx(legs), n=10, m=6, rough=.03)
        sh = (tw+.21*sd, 1.4, lean-.02); up = u(-.35, .45); el = (sh[0]+.07*sd, 1.2+up*.3, lean+.2); ha = (el[0]-.05*sd, el[1]+up*.35, el[2]+.27)
        m.v.blob(sh, (.075, .075, .075), *tx(body), n=10, m=6, rough=.03); tube(m, [sh, el], .05, body, 8); tube(m, [el, ha], .038, skin, 8); m.v.blob((ha[0], ha[1], ha[2]+.05), (.035, .025, .075), *tx(skin), n=8, m=6, rough=.1)
    m.save(path)
def heli(path):
    """nose towards -X, lying on its skids"""
    m = Model(); T = tx('plate'); G = '#(argb,8,8,3)color(0.01,0.01,0.012,1,co)'
    prof = [(-4.6, .95, .25, .3), (-4.2, 1.05, .62, .6), (-3.3, 1.35, 1.05, .95), (-2.2, 1.45, 1.22, 1.12), (-.2, 1.45, 1.22, 1.12), (.9, 1.55, .95, .85), (1.7, 1.8, .42, .42), (4.0, 2.05, .27, .27), (6.6, 2.3, .16, .18)]; n = 18
    ring = lambda q: [(q[0], q[1]+q[3]*max(-.8, min(1, math.sin(k*2*math.pi/n)*1.15)), q[2]*math.cos(k*2*math.pi/n)) for k in range(n)]
    for u, v in zip(prof, prof[1:]):
        A, B = ring(u), ring(v)
        for k in range(n):
            j = (k+1) % n; an = (k+.5)*2*math.pi/n; m.v.face([A[k], A[j], B[j], B[k]], (0, math.sin(an), math.cos(an)), *T, [(u[0]/2, k/6), (u[0]/2, (k+1)/6), (v[0]/2, (k+1)/6), (v[0]/2, k/6)])
    for z in (-1, 1):
        m.v.face([(-3.9, 1.35, z*.86), (-2.7, 1.3, z*1.2), (-2.7, 2.15, z*1.0), (-3.4, 2.1, z*.82)], (0, .1, z), G, tx('rock')[1], [(0, 0)]*4); m.v.face([(-2.3, .7, z*1.235), (-.4, .7, z*1.235), (-.4, 2.0, z*1.1), (-2.3, 2.0, z*1.1)], (0, 0, z), G, tx('rock')[1], [(0, 0)]*4)
        tube(m, [(-3.9, .3, z*1.35), (-3.6, .1, z*1.35), (.6, .1, z*1.35)], .06, 'steel', 8); [tube(m, [(x, .1, z*1.35), (x, .75, z*.9)], .05, 'steel', 6) for x in (-2.8, -.4)]
    box(m, (-1.9, 2.4, -.55), (1.2, 2.95, .55), 'plate', .12); cyl(m, (-.9, 2.95, 0), .12, .6, 'y', 'steel', 12); box(m, (6.1, 2.3, -.06), (7.1, 4.0, .06), 'plate', .04); box(m, (5.2, 2.2, -1.2), (5.8, 2.27, 1.2), 'plate', .03)
    for q in (-1, 1): tube(m, [(-.9, 3.5, 0), (-.9+q*2.4, 3.45, q*2.2), (-.9+q*3.9, 3.0 if q < 0 else 2.5, q*3.7)], .12, 'steel', 6)
    tube(m, [(6.8, 3.5, .1), (6.95, 4.6, .16)], .05, 'steel', 6); m.save(path)
if __name__ == '__main__':
    d = sys.argv[1]; os.makedirs(d, exist_ok=True); heli(os.path.join(d, 'heli.p3d')); [figure(os.path.join(d, 'fig%d.p3d' % i), 10+i*7) for i in range(10)]
