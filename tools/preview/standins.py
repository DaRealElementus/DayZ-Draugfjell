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
    m = Model(); T = tx('plate')
    m.v.blob((-1.2, 1.2, 0), (3.0, 1.1, 1.25), *T, seed=5, n=26, m=16, rough=.12); m.v.blob((-3.2, 1.0, 0), (1.3, .8, .95), *tx('rock'), seed=8, n=18, m=12, rough=.2)
    tube(m, [(1.2, 1.5, 0), (4.2, 2.3, .4), (6.6, 3.6, 1.2)], .3, 'plate', 14); box(m, (6.3, 3.3, 1.1), (7.0, 5.0, 1.22), 'plate', .03); cyl(m, (-.9, 2.1, 0), .25, .5, 'y', 'steel', 14)
    for a, l in ((.5, 5.2), (2.4, 2.6), (3.9, 4.4)): c, s = math.cos(a), math.sin(a); tube(m, [(-.9, 2.5, 0), (-.9+c*l*.5, 2.45, s*l*.5), (-.9+c*l, 1.7, s*l*.8)], .09, 'steel', 6)
    for z in (-1.2, 1.2): tube(m, [(-3, .1, z), (1, .08, z*1.1)], .05, 'steel', 8)
    m.save(path)
if __name__ == '__main__':
    d = sys.argv[1]; os.makedirs(d, exist_ok=True); heli(os.path.join(d, 'heli.p3d')); [figure(os.path.join(d, 'fig%d.p3d' % i), 10+i*7) for i in range(10)]
