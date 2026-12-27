"""The way the two giants move, the same sums as in DFB_Giants.c, to look at them without the game (tools/rig.py is only a preview)."""
import math
import numpy as np
V = lambda *a: np.array(a, float)
def nz(v): return v/(np.linalg.norm(v)+1e-9)
def cr(a, b): return np.cross(a, b)
def clamp(x, a, b): return max(a, min(b, x))
def ease(t): t = clamp(t, 0, 1); return t*t*(3-2*t)

BRUTE = dict(hip=1.1, hipw=.13, thigh=.56, shin=.54, ankle=.148, back=-.38, spine=.1, lean=24, neck=(0, .56, .33), head=1.3,
             shR=(.5, .55, .02), shL=(-.45, .5, .02), upR=.62, foR=.6, upL=.33, foL=.3, walk=1.9, run=2.7, lift=.17,
             restR=(4, 19, 20), hand=.8, restL=(8, 16, 30), coils=0, big=1.)
GROWTH = dict(hip=1.33, hipw=.17, thigh=.68, shin=.64, ankle=.187, back=-.5, spine=.13, lean=30, neck=(-.1, .66, .42), head=1.35,
              shR=(.68, .72, .0), shL=(-.6, .6, .0), upR=.72, foR=.68, upL=.5, foL=.46, walk=2.3, run=3.3, lift=.21,
              restR=(2, 23, 24), hand=1., restL=(10, 16, 34), coils=3, big=1.2)

def grow(R, z): return {k: (tuple(x*z for x in v) if k in ('neck', 'shR', 'shL') else v if k in ('lean', 'restR', 'restL', 'coils', 'head') else v*z) for k, v in R.items()}
BRUTE, GROWTH = grow(BRUTE, 1.12), grow(GROWTH, 1.15)


# one swing: time, lean, twist, crouch, big arm pitch/out/elbow, small arm pitch
SLAM = [(0, 0, 0, 0, None), (.55, -26, 14, .02, (150, 34, 60)), (.85, -30, 18, .0, (168, 30, 70)), (1.02, 34, -10, .2, (72, 4, 6)), (1.35, 36, -10, .22, (66, 4, 4)), (2.1, 0, 0, 0, None)]
SWIPE = [(0, 0, 0, 0, None), (.5, -4, 40, .06, (62, 92, 40)), (.82, -6, 50, .08, (66, 104, 46)), (1.04, 14, -34, .12, (72, -8, 14)), (1.25, 14, -48, .12, (66, -30, 26)), (2.1, 0, 0, 0, None)]

ROAR = [(0, 0, 0, 0, None), (.45, 16, 0, .16, (20, 30, 40)), (.9, -30, 0, .02, (24, 62, 44)), (2.5, -26, 0, .04, (20, 66, 40)), (3., 0, 0, 0, None)]


def keys(K, t, rest):
    for a, b in zip(K, K[1:]):
        if t <= b[0]:
            u = clamp((t-a[0])/(b[0]-a[0]), 0, 1); u = u*u if b[0]-a[0] < .25 else ease(u); A, B = (a[4] or rest), (b[4] or rest); return [a[i]+(b[i]-a[i])*u for i in (1, 2, 3)]+[tuple(x+(y-x)*u for x, y in zip(A, B))]
    return [0, 0, 0, rest]


def frame(o, along, front):
    y = nz(along); x = cr(y, front); x = nz(x) if np.linalg.norm(x) > .05 else nz(cr(y, V(.3, .2, 1))); return np.stack([x, y, cr(x, y)]), np.array(o, float)


def turn(v, ax, deg): a = math.radians(deg); return v*math.cos(a)+cr(ax, v)*math.sin(a)+ax*np.dot(ax, v)*(1-math.cos(a))


def pose(R, phase=0, speed=0, age=0, swing=None, st=0, dead=0, low=0, roar=0, look=None):
    """parts of one moment, standing at the origin, front +Z"""
    out = []; w = clamp(speed/.8, 0, 1); fast = clamp((speed-1)/1.8, 0, 1); cyc = R['walk']+(R['run']-R['walk'])*fast; duty = .64-.14*fast; step = cyc*duty*w; up, fr, ri = V(0, 1, 0), V(0, 0, 1), V(1, 0, 0); tau = 2*math.pi
    breath = math.sin(age*1.25); lean = R['lean']+breath*1.6+fast*8; twist = 9*math.cos(tau*phase)*w; roll = 4.5*math.sin(tau*phase+.5)*w; crouch = .03+.008*breath+(.055+.03*fast)*w*(.5+.5*math.cos(2*tau*phase-.7))+low+.085*fast*R['big']; lean += low*42; armR = R['restR']; armL = R['restL']; heavy = 0
    # arms swing against the legs, the heavy one late
    armR = (armR[0]-(20+10*fast)*math.cos(tau*phase-.55)*w+2*breath, armR[1]+3*breath, armR[2]+(8+10*math.cos(tau*phase-1.1))*w); armL = (armL[0]+(26+16*fast)*math.cos(tau*phase-.2)*w-2*breath, armL[1]+2*breath, armL[2]+16*fast*w)
    if swing:
        a, b, c, arm = keys(SLAM if swing == 1 else SWIPE, st, armR); lean += a; twist += b; crouch += c*R['big']; armR = arm
        g = ease(min(st/.5, (2.-st)/.6)); armL = (armL[0]-40*g, armL[1]+22*g, armL[2]+20*g)
    if roar > 0: a, b, c, arm = keys(ROAR, roar, armR); shake = ease((roar-.8)/.3)*ease((2.7-roar)/.4); lean += a+2.2*shake*math.sin(age*41); twist += 2.5*shake*math.sin(age*33); crouch += c; armR = arm; armL = (armL[0]+10*shake, armL[1]+44*shake, armL[2]+20*shake)
    if dead > 0:        # the knees go first, then all of it comes down forward
        k = ease(dead/.75); f = clamp((dead-.55)/.75, 0, 1)**2; crouch += .5*R['hip']*k; lean = (lean-12*k)*(1-f)+76*f; twist = twist*(1-k)+14*f; armR = (armR[0]*(1-f)+80*f, armR[1]*(1-k)+34*k, 18); armL = (armL[0]*(1-f)+60*f, 30*k+armL[1]*(1-k), 30); crouch += .2*R['hip']*f
    pel = up*(R['hip']-crouch)+fr*(R['back']+(.12 if swing else 0)*0)+ri*.05*R['big']*math.sin(tau*phase)*w
    pf = turn(fr, up, -5*math.cos(tau*phase)*w+twist*.25); pu = turn(turn(up, cr(up, pf), lean*.22), pf, roll*.5); out.append(('Pelvis', frame(pel, pu, pf)))
    sf = turn(fr, up, twist); sr = cr(up, sf); cu = turn(turn(up, sr, lean), sf, -roll); cf = turn(sf, sr, lean); cr_ = nz(cr(cu, cf)); cf = cr(cr_, cu); ch = pel+pu*R['spine']; out.append(('Chest', frame(ch, cu, cf))); at = lambda q: ch+cr_*q[0]+cu*q[1]+cf*q[2]
    # the head watches you whatever the body does
    hd = look if look is not None else fr; hd = nz(hd); hd = nz(cf*.25+hd*.75) if dead <= 0 else cf; hu = nz(up*.8+cu*.2) if dead <= 0 else cu; hu = nz(hu-hd*np.dot(hu, hd)); out.append(('Head', frame(at(R['neck']), hu, hd)))
    # arms hang from the shoulders in the frame of the body turned upright by most of the lean
    au = nz(turn(cu, cr_, -lean*.8)); af = cr(cr_, au)
    def way(p, o, s): p, o = math.radians(p), math.radians(o); return nz(-au*math.cos(p)*math.cos(o)+af*math.sin(p)*math.cos(o)+cr_*s*math.sin(o))
    for side, s, arm in (('R', 1, armR), ('L', -1, armL)):
        p, o, e = arm; d1, d2 = way(p, o, s), way(p+e, o*.45, s); d3 = way(p+e*1.25, o*.3, s); a = at(R['sh'+side]); b = a+d1*R['up'+side]; c = b+d2*R['fo'+side]; low_ = .12*R['big']
        if c[1] < low_: c = c.copy(); c[1] = low_; d2 = nz(c-b)
        reach = R['hand'] if side == 'R' else .3*R['big']; least = -(c[1]-.05)/reach
        if d3[1] < least: d3 = V(d3[0], 0, d3[2]); d3 = nz(d3)*math.sqrt(max(0, 1-least*least)); d3[1] = least
        out += [('Arm'+side, frame(a, d1, way(p+90, 0, s))), ('Fore'+side, frame(b, d2, way(p+e+90, 0, s))), ('Hand'+side, frame(c, d3, way(p+e+90, 0, s)))]
    for s, off in ((1, 0), (-1, .5)):
        ph = (phase+off) % 1; ft = V(s*(R['hipw']+.05*R['big'])*1.15, 0, R['back']+.12*R['big']); pitch = 0
        if ph < duty: z = step*(.5-ph/duty); y = 0; pitch = -14*w*ease((ph/duty-.72)/.28)
        else: t = (ph-duty)/(1-duty); z = step*(-.5+ease(t)); y = R['lift']*(1+.5*fast)*math.sin(math.pi*t)*w; pitch = w*(-34*(1-t)*math.sin(math.pi*min(1, t*1.6))+16*t*math.sin(math.pi*t))
        stand = .14*R['big']*s*(1-w); ank = ft+V(0, R['ankle']+y-pitch*.0022*(pitch < 0), z+stand); hip = pel+cr(pu, pf)*s*R['hipw']; d = ank-hip; L1, L2 = R['thigh'], R['shin']; L = np.linalg.norm(d); m = L1+L2-.004
        if L > m: ank = hip+d/L*m; d = ank-hip; L = m
        L = max(L, abs(L1-L2)+.05); a = math.acos(clamp((L1*L1+L*L-L2*L2)/(2*L1*L), -1, 1)); kd = nz(fr+cr(up, fr)*s*.28); n = nz(cr(nz(d), kd)); kn = hip+turn(nz(d), n, math.degrees(a))*L1
        out += [('Thigh', frame(hip, kn-hip, fr)), ('Shin', frame(kn, ank-kn, fr))]; toe = nz(turn(fr, up, s*9)); tr = cr(up, toe); out.append(('Foot', frame(ank, turn(toe, tr, -pitch), turn(up, tr, -pitch))))
    for i in range(R['coils']):
        q = at(tuple(x*1.15 for x in ((.34, .8, -.42), (-.3, .72, -.36), (.03, .52, -.5))[i])); d = nz(-cf*.8+cr_*(.75, -.8, -.1)[i]+cu*.25); sz = 1.15*1.15
        for j in range(4): nm = 'Coil%d' % (j+1) if j < 3 else 'Sting'; wave = V(math.sin(age*1.1+i*2.1-j*.8), .55*math.cos(age*.8+i*1.3-j*.7), math.cos(age*1.3+i*1.7-j*.9)); d = nz(d+wave*.33+(up*(.42-.36*j)+cr_*(.12, -.12, .05)[i]*j)*(1 if dead <= 0 else 0)-up*(.5 if dead > 0 else 0)); out.append((nm, frame(q, d, cf))); q = q+d*.34*sz; sz *= .8
    return out
