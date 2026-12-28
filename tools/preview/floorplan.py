#!/usr/bin/env python3
"""docs/floorplan.png from layout.py"""
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
import layout as L
from kit import rot
from PIL import Image, ImageDraw, ImageFont
S = 14; M = 60; X0, X1, Z0, Z1 = -10, 262, 3, 166; TOP = 150; BOT = 700
W, H = (X1-X0)*S+2*M, (Z1-Z0)*S+TOP+BOT; im = Image.new('RGB', (W, H), '#12151a'); d = ImageDraw.Draw(im)
F = lambda s, b='': ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans%s.ttf' % b, s)
P = lambda x, z: (M+(x-X0)*S, TOP+(Z1-z)*S)
COL = {L.HALL: '#39414b', L.BAR: '#4f6b8a', L.ARM: '#8a5648', L.WRK: '#8a7544', L.MED: '#4b8583', L.TUR: '#8a7544', L.SEC: '#6b5b8c', L.STO: '#6d6f4c', L.LAB: '#8c3f4d', L.PWR: '#a07a2c', L.TRAM: '#3f7657', L.COM: '#5d7a56'}
NAME = dict(barracks='Barracks\n(start)', commons='Commons\nshanty town', canteen='Canteen', kitchen='Kitchen', wash='Washroom', school='School', chapel='Chapel', turbine='Turbine hall', workshop='Workshop', pumps='Pumps', power='Power\nstation', storage='Storage', security='Security', medical='Medical', armory='Armory', maproom='Map room', pad='Helipad', p1='HEARTH stop', p2='WORKS stop', p3='CITADEL stop', laba='Lab A', labb='Lab B', decon='Decon', airlock='Airlock', mine='Old mine', farm='Farm', shrine='Shrine', pit='The shaft', dock='Dive dock', outpost='Drowned\noutpost', guard='Guard room', quarters='Quarters', opsroom='Command post', ordnance='Ordnance', killhouse='Kill house', brig='Brig', range='Firing range')
order = [n for n in L.AREAS if n not in L.CARS]
for n in order:
    x0, z0, x1, z1, h, r, t = L.AREAS[n]; a, b = P(x0, z1), P(x1, z0); th = L.THEME[n]; d.rectangle([a, b], fill='#1f5566' if n in L.WET else '#4a4038' if th == 'rock' and r == L.HALL else '#23292f' if th == 'tunnel' else COL[r], outline='#0b0d10', width=3)
for x0, x1 in ((-9, 261),):
    for z in (80.63, 82.07): d.line([P(x0, z), P(x1, z)], fill='#8b8f94', width=2)
for k, a, x, z, yaw in L.PROPS:
    sz = {'shack': (5.2, 3.8), 'loft': (5.2, 3.8), 'bunk': (.9, 2), 'bed': (.9, 2), 'shelf': (2.1, .5), 'table': (2, .8), 'mess': (3, 1.7), 'tank': (2, 2), 'planter': (3.6, .8), 'pew': (2.8, .5), 'sparerunner': (2.3, 2.3), 'turbinepit': (8, 8), 'wreck': (11, 2.6), 'watertank': (1.7, 1.7), 'column': (.6, .6), 'gunrack': (2.2, .5), 'collapse': (5.6, 6), 'growth': (2.6, 2), 'lift': (3.4, 3.4), 'switchgear': (2.4, .7), 'cage': (2.2, 2.2), 'screen': (2, .2), 'ammostack': (1.2, .8), 'sandbags': (1.8, .6), 'maptable': (2.4, 1.4), 'counter': (3, .6), 'wetrack': (2, .6), 'crate': (1, .7)}.get(k)
    if sz:
        q = [rot((sx*sz[0]/2, 0, sz_*sz[1]/2), yaw) for sx, sz_ in ((-1, -1), (1, -1), (1, 1), (-1, 1))]; d.polygon([P(x+c[0], z+c[2]) for c in q], fill='#c7c2b4' if k in ('shack', 'loft') else '#00000000' and '#9aa0a4')
for n, x in list(L.CARS.items())[1:]: d.rectangle([P(x-5.5, 82.6), P(x+5.5, 80)], fill='#d9a441', outline='#0b0d10', width=2)
for a, b, x, z, ax, w, k in L.PORTALS:
    c = {'open': '#aab2bb', 'door': '#ffd27a', 'tram': '#ffd27a'}.get(k, '#ff5a5a'); q = max(w/2, .8)
    d.line([P(x, z-q), P(x, z+q)] if ax == 'x' else [P(x-q, z), P(x+q, z)], fill=c, width=9 if k != 'open' else 5)
MK = {'GENERATOR': ('G', '#ffb020'), 'BREAKER': None, 'CONSOLE': ('1', '#5ad1ff'), 'CENTRIFUGE': ('2', '#5ad1ff'), 'RADIO': ('3', '#ffe45c'), 'ROOF': ('4', '#ffe45c'), 'BREACH': ('R', '#ff7a5c'), 'CASK': ('C', '#ffe45c'), 'MASKS': ('M', '#8fe08a'), 'VENT': ('5', '#ffe45c'), 'ENCODER': ('6', '#5ad1ff'), 'COMMAND': ('7', '#5ad1ff'), 'READER': ('8', '#5ad1ff'), 'FLOODGATE': ('9', '#5ad1ff'), 'VALVE': ('10', '#5ad1ff'), 'INCINERATOR': ('11', '#5ad1ff'), 'LOCKER': ('12', '#5ad1ff'), 'EXIT': ('13', '#5ad1ff'), 'NVG': ('N', '#8fe08a'), 'DIVELOCKER': ('D', '#8fe08a'), 'COMPRESSOR': ('A', '#8fe08a')}
def mark(p, t, c): d.ellipse([p[0]-17, p[1]-17, p[0]+17, p[1]+17], fill=c, outline='#0b0d10', width=3); d.text(p, t, font=F(22, '-Bold'), fill='#0b0d10', anchor='mm')
for n, t in NAME.items():
    a = L.AREAS[n]; p = P((a[0]+a[2])/2, (a[1]+a[3])/2+(2.2 if n not in ('decon', 'airlock') and n[0] != 'p' else 0)); lv = L.FLOOR[n]; t += '\n%+g m' % lv if lv and n not in ('airlock', 'decon') else ''; d.multiline_text(p, t, font=F(27 if n not in ('airlock', 'shrine', 'decon', 'kitchen') else 21, '-Bold'), fill='#ffffff', anchor='mm', align='center', stroke_width=5, stroke_fill='#12151a')
for q, x, t in (('car2', 0, 'OLD MINE stop'), ('car4', 0, 'LABS stop')): d.text(P(L.CARS[q], 78.9), t, font=F(24, '-Bold'), fill='#fff', anchor='mm', stroke_width=5, stroke_fill='#12151a')
for i in range(5): a = L.AREAS['home%d' % (i+1)]; d.text(P((a[0]+a[2])/2, 5.4), 'Home', font=F(21, '-Bold'), fill='#fff', anchor='mm', stroke_width=4, stroke_fill='#12151a')
for m, a, x, z, yaw, k, i in L.STATIONS:
    if MK.get(k) and not (k == 'LOCKER' and i == 1): f = rot((0, 0, .9), yaw); mark(P(x+f[0], z+f[2]), *(('S', '#8dea7a') if k == 'LOCKER' and i >= 10 else MK[k]))
mark(P(147, 48.4), 'P', '#ffb020')
for n, x, z in L.AIR: mark(P(x, z), 'O', '#bfe9ff')
# which way the ramps go down
for n, (ax, a, b, ya, yb) in L.SLOPE.items():
    r = L.AREAS[n]
    if ya < yb: a, b = b, a
    c = (r[1]+r[3])/2 if ax == 'x' else (r[0]+r[2])/2; p, q = (P(a, c), P(b, c)) if ax == 'x' else (P(c, a), P(c, b)); d.line([p, q], fill='#ff9d5c', width=5); s_ = 1 if (q[0]-p[0])+(q[1]-p[1]) > 0 else -1
    d.polygon([(q[0]+s_*8, q[1]), (q[0]-s_*14, q[1]-12), (q[0]-s_*14, q[1]+12)] if ax == 'x' else [(q[0], q[1]+s_*8), (q[0]-12, q[1]-s_*14), (q[0]+12, q[1]-s_*14)], fill='#ff9d5c')
# side view from the south
base = H-300; V = 14; d.text((M, H-670), 'Side view, looking north (same scale)', font=F(26, '-Bold'), fill='#fff')
for n in sorted(order, key=lambda n: -L.AREAS[n][1]):
    r = L.AREAS[n]; y0 = L.FLOOR[n]; th = L.THEME[n]; d.rectangle([P(r[0], 0)[0], base-(y0+r[4])*V, P(r[2], 0)[0], base-y0*V], fill='#1f5566' if n in L.WET else '#4a4038' if th == 'rock' and r[5] == L.HALL else '#23292f' if th == 'tunnel' else COL[r[5]], outline='#0b0d10', width=2)
for y in (4, 0, -12, -16): d.line([(M-8, base-y*V), (M, base-y*V)], fill='#aab2bb', width=3); d.text((M-12, base-y*V), '%+d' % y if y else '0', font=F(20), fill='#aab2bb', anchor='rm')
for t, x, y in (('Farm / mine', 38, 8.2), ('Homes', 40, -1.6), ('Turbine hall', 121, 1.4), ('Citadel', 211, 3.8), ('The shaft', 174, -7), ('Labs', 214, -9.6), ('Helipad', 112, 10.5)): d.text((P(x, 0)[0], base-y*V), t, font=F(23, '-Bold'), fill='#fff', anchor='mm', stroke_width=4, stroke_fill='#12151a')
d.text((M, 36), 'DRAUGFJELL  -  the settlement under the mountain', font=F(46, '-Bold'), fill='#fff')
d.text((M, 98), '272 x 163 m, %d areas. North is up. Heights are measured from the commons; orange arrows run downhill.' % len(L.AREAS)+'', font=F(26), fill='#aab2bb')
x, y = M, H-88
for c, t in (('#39414b', 'corridors'), ('#5d7a56', 'commons'), ('#a07a2c', 'power station'), ('#8c3f4d', 'labs'), ('#4a4038', 'mine passages'), ('#1f5566', 'flooded cave'), ('#d9a441', 'tram car')): d.rectangle([x, y, x+30, y+30], fill=c); d.text((x+42, y+15), t, font=F(24), fill='#dfe3e7', anchor='lm'); x += 82+d.textlength(t, font=F(24))
for c, t in (('#ffd27a', 'door'), ('#ff5a5a', 'quest door')): d.line([(x, y+15), (x+34, y+15)], fill=c, width=9); d.text((x+46, y+15), t, font=F(24), fill='#dfe3e7', anchor='lm'); x += 86+d.textlength(t, font=F(24))
d.text((M, H-40), 'G generators   P touch screen   1 lockdown console   2 centrifuge   3 radio   4 helipad roof   R ruptures   M gas masks   S radiation suits   C lead cask   5 ventilation   6 card encoder   7 command post   8 lab reader   9 flood lever   10 valves   11 incinerator   12 NBC lockers   13 way out   N night vision   D dive locker   A air   O air pocket', font=F(22), fill='#dfe3e7', anchor='lm')
im.save(sys.argv[1], optimize=True)
