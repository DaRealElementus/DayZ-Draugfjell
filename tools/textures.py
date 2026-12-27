"""Materials: CC0 photo-scans (ambientCG) + a few painted ones -> .paa (_co _nohq _smdi _ca _mc _as) and .rvmat.
The scans are not stored in the repo; `fetch()` downloads them once into tools/.texcache and checks their SHA-256."""
import struct, os, multiprocessing, urllib.request, hashlib, json
import numpy as np
from PIL import Image, ImageDraw, ImageFont, ImageFilter
HERE = os.path.dirname(os.path.abspath(__file__))
CACHE = os.environ.get('DFB_TEXCACHE', os.path.join(HERE, '.texcache'))
BASE = 'https://raw.githubusercontent.com/zuujis-cc0/ambientcg-materials-%s/HEAD/%s/1K-JPG/%s_1K-JPG_%s.jpg'
rng = np.random.default_rng(7)

# name: (scan, mirror repo, metres per repeat, colour multiply, saturation, specular, normal size)
SCANS = {
    'wall': ('Concrete044B', 'concrete-3', 2.6, (1.3, 1.28, 1.22), .9, .22, 1024), 'wall_b': ('Concrete044C', 'concrete-3', 2.6, (1.3, 1.28, 1.22), .9, .22, 1024),
    'wall_c': ('Concrete043C', 'concrete-3', 2.6, (1.4, 1.38, 1.32), .9, .2, 1024), 'wall_d': ('Concrete043B', 'concrete-3', 2.6, (1.4, 1.38, 1.32), .9, .2, 1024),
    'ceiling': ('Concrete042A', 'concrete-3', 3.0, (1.0, .98, .94), .8, .15, 512), 'floor': ('Concrete036', 'concrete-2', 3.0, (.72, .70, .66), .9, .4, 1024),
    'plaster_g': ('PaintedPlaster011', 'painted-plaster', 2.4, (.62, .68, .58), .9, .3, 1024), 'plaster_r': ('PaintedPlaster010', 'painted-plaster', 2.4, (.62, .66, .56), .9, .3, 1024),
    'plaster_w': ('PaintedPlaster014', 'painted-plaster', 2.4, (.72, .70, .64), .9, .3, 1024), 'plaster_y': ('PaintedPlaster018', 'painted-plaster', 2.4, (.72, .68, .58), .45, .3, 1024),
    'plaster_m': ('PaintedPlaster015', 'painted-plaster', 2.4, (.70, .73, .70), .8, .35, 1024),
    'tile': ('Tiles038', 'tiles', 1.6, (.74, .76, .73), .9, .75, 1024), 'metro': ('Tiles032', 'tiles', 1.2, (.72, .85, .74), .75, .85, 1024),
    'tile_w': ('Tiles036', 'tiles', 1.5, (.70, .70, .66), .9, .8, 512), 'floor_t': ('Tiles017', 'tiles', 2.0, (.80, .78, .74), .9, .55, 1024), 'floor_c': ('Tiles015', 'tiles', 1.8, (.85, .85, .80), .8, .55, 512),
    'metal': ('PaintedMetal014', 'painted-metal', 1.6, (.62, .66, .60), .75, .5, 1024), 'steel': ('MetalPlates013', 'metal-plates', 2.0, (.75, .74, .72), .8, .8, 1024),
    'plate': ('MetalPlates010', 'metal-plates', 2.2, (.70, .66, .62), .75, .6, 1024), 'hazard': ('PaintedMetal016', 'painted-metal', 1.2, (.80, .76, .70), .85, .4, 512),
    'crate': ('PaintedMetal006', 'painted-metal', 1.4, (.55, .56, .44), .45, .4, 512), 'yellow': ('PaintedMetal001', 'painted-metal', 1.6, (.70, .66, .55), .8, .4, 512),
    'danger': ('PaintedMetal017', 'painted-metal', 1.0, (.8, .78, .74), .9, .4, 512), 'firstaid': ('PaintedMetal018', 'painted-metal', 1.0, (.8, .8, .76), .9, .4, 512),
    'rust': ('Rust004', 'rust', 1.2, (.85, .80, .75), .9, .25, 512), 'pipe': ('PaintedMetal013', 'painted-metal', 1.0, (.62, .58, .52), .7, .5, 512),
    'diamond': ('DiamondPlate008C', 'diamond-plate', 1.0, (.80, .79, .76), .9, .7, 512), 'grate': ('MetalWalkway005', 'metal-walkway', 1.2, (.75, .70, .66), .9, .5, 512),
    'corr': ('CorrugatedSteel007B', 'corrugated-steel', 1.6, (.62, .62, .58), .6, .4, 1024), 'corr_b': ('CorrugatedSteel005', 'corrugated-steel', 1.6, (.70, .68, .64), .9, .5, 512),
    'canvas': ('Fabric028', 'fabric', .8, (.75, .72, .62), .9, .08, 512), 'blanket': ('Fabric018', 'fabric', .6, (.55, .56, .46), .5, .08, 512),
    'blanket_r': ('Fabric016', 'fabric', .6, (.62, .55, .52), .75, .08, 512), 'blanket_b': ('Fabric003', 'fabric', .6, (.75, .75, .75), .7, .08, 512),
    'wood': ('Planks012', 'planks', 1.8, (.72, .66, .58), .8, .15, 1024), 'wood_d': ('Planks023A', 'planks', 1.8, (.70, .66, .62), .8, .15, 512), 'wood_p': ('PaintedWood009B', 'painted-wood', 1.4, (.62, .68, .62), .55, .2, 512),
    'rock': ('Rock016', 'rock', 3.2, (1.25, 1.2, 1.12), .7, .2, 1024), 'ballast': ('Gravel020', 'gravel', 1.6, (.85, .82, .78), .8, .15, 1024), 'soil': ('Ground015', 'ground', 1.4, (.55, .48, .42), .9, .08, 512),
    'flesh': ('Rock009', 'rock', 1.1, None, 1, .95, 1024),
}
PAINTED = {'screen': 1, 'lamp': 1, 'signs': 1, 'board': 1, 'bone': 1, 'hide': 1, 'crawl': 1, 'sac': 1, 'void': 1}
SCALE = {k: v[2] for k, v in SCANS.items()}; SCALE.update(screen=1, lamp=1, signs=1, board=1, bone=.25, hide=.5, crawl=.4, sac=.1, void=1)
SIGNS = ['HEARTH', 'WORKS', 'CITADEL', 'LABS  -  SEALED', '< COMMONS   TRAM >', 'WATER IS LIFE', 'LIGHTS OUT 22:00', 'WE KEEP THE FIRE', 'POWER STATION', 'TURBINE HALL', 'MIND THE GAP', 'DEEP LEVEL 0', 'RATION HALL', 'INFIRMARY', 'ARMORY', 'NO OPEN FLAME']


def fetch():
    """download the scans that are missing; checksums in scans.json"""
    os.makedirs(CACHE, exist_ok=True); sums = json.load(open(os.path.join(HERE, 'scans.json')))
    for name, digest in sums.items():
        p = os.path.join(CACHE, name)
        if os.path.exists(p): continue
        scan, m = name[:-4].rsplit('_', 1); repo = next(v[1] for v in SCANS.values() if v[0] == scan)
        b = urllib.request.urlopen(BASE % (repo, scan, scan, m), timeout=60).read()
        if hashlib.sha256(b).hexdigest() != digest: raise SystemExit('checksum mismatch: '+name)
        open(p, 'wb').write(b)


def scan(name, m, mode='RGB'):
    p = os.path.join(CACHE, '%s_%s.jpg' % (name, m))
    if not os.path.exists(p): return None
    im = Image.open(p).convert(mode); return np.asarray(im if im.size == (1024, 1024) else im.resize((1024, 1024), Image.LANCZOS)).astype(np.float32)


def noise(beta, n=512, seed=None):
    r = np.random.default_rng(seed) if seed is not None else rng
    f = np.fft.fftfreq(n)[:, None]**2+np.fft.fftfreq(n)[None]**2; f[0, 0] = 1
    a = np.fft.ifft2(np.fft.fft2(r.standard_normal((n, n)))*f**(-beta/2)).real
    a -= a.min(); return a/a.max()


def step(a, lo, hi): return np.clip((a-lo)/(hi-lo), 0, 1)
def mix(c0, c1, t): return np.array(c0, np.float32)*(1-t[..., None])+np.array(c1, np.float32)*t[..., None]


# ---------------------------------------------------------------- block compression
def blocks(a):
    h, w = a.shape[:2]; return a.reshape(h//4, 4, w//4, 4, -1).swapaxes(1, 2).reshape(-1, 16, a.shape[2] if a.ndim == 3 else 1)


def dxt1(img):
    b = blocks(img[..., :3]).astype(np.float32); mu = b.mean(1, keepdims=True); d = b-mu
    ax = np.ones((len(b), 3), np.float32)
    cov = np.einsum('nij,nik->njk', d, d)
    for _ in range(4): ax = np.einsum('njk,nk->nj', cov, ax); ax /= np.linalg.norm(ax, axis=1, keepdims=True)+1e-6
    pr = np.einsum('nij,nj->ni', d, ax); lo, hi = pr.min(1), pr.max(1); ins = (hi-lo)/16
    e0 = np.clip(mu[:, 0]+ax*(hi-ins)[:, None], 0, 255); e1 = np.clip(mu[:, 0]+ax*(lo+ins)[:, None], 0, 255)
    p = lambda c: (np.round(c[:, 0]*31/255).astype(int) << 11) | (np.round(c[:, 1]*63/255).astype(int) << 5) | np.round(c[:, 2]*31/255).astype(int)
    c0, c1 = p(e0), p(e1); sw = c0 < c1; c0, c1 = np.where(sw, c1, c0), np.where(sw, c0, c1)
    up = lambda c: np.stack([(c >> 11)*255/31, ((c >> 5) & 63)*255/63, (c & 31)*255/31], 1)
    a, z = up(c0), up(c1); pal = np.stack([a, z, (2*a+z)/3, (a+2*z)/3], 1)
    ix = ((b[:, :, None]-pal[:, None])**2).sum(-1).argmin(-1); ix[c0 == c1] = 0
    o = np.zeros(len(b), dtype=[('a', '<u2'), ('b', '<u2'), ('c', '<u4')])
    o['a'], o['b'], o['c'] = c0, c1, (ix.astype(np.uint64) << (np.arange(16, dtype=np.uint64)*2)).sum(1).astype(np.uint32)
    return o


def dxt5(img):
    al = blocks(img[..., 3:4])[..., 0].astype(np.float32); hi, lo = al.max(1).round().astype(int), al.min(1).round().astype(int)
    pal = np.stack([hi, lo]+[((7-i)*hi+i*lo)/7 for i in range(1, 7)], 1); ix = np.abs(al[:, :, None]-pal[:, None]).argmin(-1); ix[hi == lo] = 0
    bits = (ix.astype(np.uint64) << (np.arange(16, dtype=np.uint64)*3)).sum(1)
    c = dxt1(img); o = np.zeros(len(c), dtype=[('h', 'u1'), ('l', 'u1'), ('x', 'u1', 6), ('a', '<u2'), ('b', '<u2'), ('c', '<u4')])
    o['h'], o['l'] = hi, lo; o['x'] = np.stack([(bits >> np.uint64(8*i)) & np.uint64(255) for i in range(6)], 1).astype('u1')
    for k in 'abc': o[k] = c[k]
    return o


def paa(img, path, swizzle=None, alpha=False):
    """swizzle: the 4 bytes TexView writes for that texture class (order A R G B)"""
    img = np.clip(img, 0, 255); n = img.shape[0]; five = img.shape[2] == 4; mips = []; im = img.astype(np.float32)
    while im.shape[0] >= 4:
        u = im.round()
        mips.append((im.shape[0], (dxt5(u) if five else dxt1(u)).tobytes())); im = (im[::2, ::2]+im[1::2, ::2]+im[::2, 1::2]+im[1::2, 1::2])/4
    av = [int(v) for v in img.reshape(-1, img.shape[2]).mean(0)]+[255]
    head = struct.pack('<H', 0xFF05 if five else 0xFF01)
    head += b'GGATCGVA'+struct.pack('<I4B', 4, av[2], av[1], av[0], av[3])+b'GGATCXAM'+struct.pack('<I4B', 4, 255, 255, 255, 255)
    if alpha: head += b'GGATGALF'+struct.pack('<II', 4, 1)
    if swizzle: head += b'GGATZIWS'+struct.pack('<I', 4)+bytes(swizzle)
    pos = len(head)+8+4+64+2; offs = []
    for _, d in mips: offs.append(pos); pos += 7+len(d)
    head += b'GGATSFFO'+struct.pack('<I16I', 64, *(offs+[0]*(16-len(offs))))+struct.pack('<H', 0)
    open(path, 'wb').write(head+b''.join(struct.pack('<HH', k, k)+struct.pack('<I', len(d))[:3]+d for k, d in mips)+b'\0'*6)


# ---------------------------------------------------------------- painted textures
def font(sz):
    for p in ('/usr/share/fonts/truetype/dejavu/DejaVuSansCondensed-Bold.ttf', 'DejaVuSans-Bold.ttf'):
        try: return ImageFont.truetype(p, sz)
        except OSError: pass
    return ImageFont.load_default(sz)


def signs(n=1024):
    """atlas: 2 columns x 8 rows of enamel plates"""
    im = Image.new('RGB', (n, n)); d = ImageDraw.Draw(im); w, h = n//2, n//8
    for i, t in enumerate(SIGNS):
        x, y = i % 2*w, i//2*h; bg, fg = ((24, 66, 52), (222, 218, 200)) if i < 4 or i in (4, 10) else ((196, 188, 166), (40, 36, 32)) if i % 3 else ((108, 28, 22), (226, 216, 196))
        d.rectangle([x, y, x+w, y+h], fill=bg); d.rectangle([x+7, y+7, x+w-8, y+h-8], outline=fg, width=3)
        s = 72
        while d.textlength(t, font=font(s)) > w-50: s -= 2
        d.text((x+w/2, y+h/2), t, fill=fg, font=font(s), anchor='mm')
    a = np.asarray(im).astype(np.float32); m, f = noise(1.6, n, 3), noise(1.1, n, 4)
    chip = step(m*.55+f*.45, .60, .64)[..., None]; dirt = .55+.45*step(noise(2, n, 5), .2, .6)[..., None]
    return a*dirt*(1-chip)+np.array((66, 40, 26))*(.7+.6*f[..., None])*chip


def screen(n=512):
    yy = np.mgrid[:n, :n][0]; s = np.zeros((n, n, 3)); s[...] = (5, 16, 12); s[yy % 4 < 2] = (2, 8, 6)
    im = Image.fromarray(s.astype('uint8')); d = ImageDraw.Draw(im); ft = font(23)
    for i, t in enumerate(['DRAUGFJELL  DEEP LEVEL 0', 'LOCKDOWN ........ ACTIVE', 'CONTAINMENT ..... FAILED', 'GRID ............ 3 LINES MAX', 'LAB SEAL ........ HOLDING', 'TRAM ............ NO POWER', 'RESIDENTS ....... 0 / 412', '', '> _']):
        d.text((24, 30+i*50), t, fill=(70, 230, 140), font=ft)
    a = np.asarray(im).astype(np.float32); return a+np.asarray(im.filter(ImageFilter.GaussianBlur(6))).astype(np.float32)*.8


def board(n=2048):
    """the map on the touch screen, bright lines on dark fields: a glowing material tints the whole field. Same picture lit and unlit."""
    import layout as L
    W, H = L.BOARD[:2]; k = 2*n/W; im = Image.new('RGB', (2*n, n), (9, 13, 15)); d = ImageDraw.Draw(im)     # drawn 2:1, then squeezed into a square
    P = lambda u, v: (u*k, n-v*k)
    def field(a, fill, line, w=5): (u0, v0), (u1, v1) = L.on_board(*a[:2]), L.on_board(*a[2:4]); p, q = P(u0+.004, v1-.004), P(u1-.004, v0+.004); d.rectangle([p, q], fill=fill, outline=line, width=w); return p, q
    for g in range(0, 2*n, 64): d.line([(g, 0), (g, n)], fill=(12, 18, 20)); d.line([(0, g), (2*n, g)], fill=(12, 18, 20))
    for m, a in L.AREAS.items():
        if a[5] == L.HALL and m[0] != 't' and m != 's1' and m not in ('s2', 's3'): field(a, (17, 24, 27), (44, 58, 62), 3)
    T = dict(barracks='BARRACKS', commons='COMMONS', canteen='CANTEEN', kitchen='KITCHEN', wash='WASH', school='SCHOOL', chapel='CHAPEL', pumps='PUMPS', maproom='MAP ROOM', mine='OLD MINE', shrine='SHRINE', farm='FARM', pad='HELIPAD', turbine='TURBINE|HALL', workshop='WORK-|SHOP', storage='STORAGE', security='SECURITY', medical='MEDICAL', armory='ARMORY',
             quarters='QUARTERS', opsroom='COMMAND', ordnance='ORDNANCE', killhouse='KILL HOUSE', brig='BRIG', power='POWER|YOU ARE|HERE', dock='DIVE|DOCK', laba='LAB A', labb='LAB B', decon='DECON', p1='TRAM  HEARTH', p2='TRAM  WORKS', p3='TRAM  CITADEL', airlock='LOCK', tunnel='TRAM  LINE')
    def text(p, q, t, big):
        t = t.split('|'); s = big
        while max(d.textlength(x, font=font(s)) for x in t) > q[0]-p[0]-24 or s*1.12*len(t) > q[1]-p[1]-10: s -= 1
        for i, x in enumerate(t): d.text(((p[0]+q[0])/2, (p[1]+q[1])/2+(i-(len(t)-1)/2)*s*1.12), x, fill=(255, 255, 255), font=font(s), anchor='mm')
    for r in range(1, 12):
        for m, a in L.zone(r):
            p, q = field(a, (70, 74, 76), (235, 240, 240))
            if m in T: text(p, q, T[m], 92 if m in ('commons', 'laba') else 72)
    f = lambda u, v, t, s, c=(170, 186, 186), an='lm': d.text(P(u, v), t, fill=c, font=font(s), anchor=an)
    f(.12, H-.075, 'DRAUGFJELL   GRID CONTROL', 110); f(W-.68, H-.075, 'LINES', 84, an='rm'); f(.12, .065, 'TOUCH A ROOM TO SWITCH IT.  GREEN HAS POWER.  ONE LINE FOR EACH GENERATOR.', 74, (120, 134, 134))
    for u in L.SLOTS: d.rectangle([P(u, H-.04), P(u+.1, H-.11)], fill=(150, 156, 158), outline=(235, 240, 240), width=5)
    return np.asarray(im.resize((n, n), Image.LANCZOS)).astype(np.float32)


def decals(n=1024):
    """alpha atlas 2x2: blood spatter, water stain, soot, handwriting"""
    o = np.zeros((n, n, 4), np.float32); h = n//2; yy, xx = np.mgrid[:h, :h]/h; r = np.random.default_rng(12)
    m = np.zeros((h, h), np.float32)
    for _ in range(230):
        k = abs(r.normal(0, .17)); a = r.uniform(0, 6.283); cx, cy = .5+k*np.cos(a), .5+k*np.sin(a); q = r.uniform(.004, .055)*max(.12, 1-k*2.4)
        m = np.maximum(m, step(-np.hypot(xx-cx, yy-cy), -q*1.25, -q*.8))
    m *= .75+.25*noise(1.2, h, 8); o[:h, :h, :3] = mix((74, 9, 7), (30, 4, 4), noise(1.7, h, 9)); o[:h, :h, 3] = m*238
    st = np.zeros((h, h), np.float32)
    for _ in range(46):
        cx, w, ln = r.uniform(.12, .88), r.uniform(.006, .04), r.uniform(.25, .95); st += np.exp(-((xx-cx-.008*np.sin(yy*19+cx*50))/w)**2)*step(-yy, -ln, -ln*.15)*r.uniform(.2, .6)
    o[:h, h:, :3] = mix((62, 46, 30), (26, 25, 22), noise(1.4, h, 10)); o[:h, h:, 3] = np.clip(st, 0, .85)*step(yy, 0, .03)*step(xx, 0, .1)*step(-xx, -1, -.9)*230
    rr = np.hypot((xx-.5)*1.15, yy-.55)+(noise(2, h, 11)-.5)*.28; o[h:, :h, :3] = (12, 11, 10); o[h:, :h, 3] = step(-rr, -.48, -.12)*215
    im = Image.new('L', (h, h)); d = ImageDraw.Draw(im); ft = font(44)
    for i in range(6):
        for j in range(8):
            x, y = 30+i*78, 24+j*24+(i % 2)*3
            if j < 4 and i*8+j < 38: [d.line([x+k*12, y+j*22, x+k*12+3, y+j*22+34], fill=230, width=4) for k in range(4)]; d.line([x-6, y+j*22+28, x+46, y+j*22+6], fill=230, width=4)
    d.text((h/2, h-150), 'THEY WERE', fill=235, font=ft, anchor='mm'); d.text((h/2, h-92), 'OUR NEIGHBOURS', fill=235, font=ft, anchor='mm')
    a = np.asarray(im.filter(ImageFilter.GaussianBlur(1.2))).astype(np.float32)*step(noise(1.2, h, 13), .25, .5); o[h:, h:, :3] = (196, 192, 180); o[h:, h:, 3] = a
    return o


def vein(b, seed, w): return np.clip(1-np.abs(noise(b, 512, seed)-.5)*w, 0, 1)
SKINS = {   # the mutants
    'bone': lambda: mix((84, 68, 46), (178, 164, 130), step(noise(1.9, 512, 41), .25, .7))*(1-.65*vein(1.6, 42, 26)[..., None]),
    'hide': lambda: mix((92, 66, 60), (176, 142, 128), step(noise(2.0, 512, 43), .2, .8))*(1-.45*vein(1.9, 44, 18)[..., None])+vein(2.0, 45, 14)[..., None]*np.array((16, -10, 4)),
    'crawl': lambda: mix((20, 28, 24), (58, 72, 60), step(noise(1.9, 512, 46), .2, .8))+vein(1.9, 47, 13)[..., None]*np.array((60, 175, 95)),
    'sac': lambda: mix((90, 190, 110), (205, 255, 200), step(noise(1.8, 512, 48), .2, .8)),
    'void': lambda: np.full((16, 16, 3), 5, np.float32)}


def make(name):
    """returns (colour, normal, spec 0..1, gloss 0..1), images 0..255"""
    if name in SCANS:
        s, _, _, tint, sat, sp, nsz = SCANS[name]; c = scan(s, 'Color'); nm = scan(s, 'NormalDX'); ro = scan(s, 'Roughness', 'L')/255; ao = scan(s, 'AmbientOcclusion', 'L'); di = scan(s, 'Displacement', 'L')
        lum = c.mean(-1, keepdims=True); c = lum+(c-lum)*sat
        cav = np.ones_like(ro) if ao is None else ao/255
        if name == 'flesh':
            d = di/255; v = np.clip(1-np.abs(noise(1.9, 1024, 21)-.5)*16, 0, 1); c = mix((96, 26, 24), (188, 104, 88), step(d, .15, .8)); c = c*(1-.4*v[..., None])+np.array((52, 10, 38))*.4*v[..., None]; tint = (1, 1, 1); ro = .28+.3*(1-d)
        c = c*np.array(tint)*(.45+.55*cav)[..., None]
        gl = np.clip(1-ro, 0, 1)
        return c, nm, np.clip(sp*(.35+gl), 0, 1), gl
    if name == 'signs': c = signs()
    elif name == 'board': c = board()
    elif name == 'screen': c = screen()
    elif name in SKINS: c = SKINS[name]()
    else: c = np.full((16, 16, 3), 225, np.float32)
    n = np.zeros_like(c); n[...] = (128, 128, 255); return c, n, np.full(c.shape[:2], .4, np.float32), np.full(c.shape[:2], .5, np.float32)


# ---------------------------------------------------------------- rvmat
RV = 'ambient[] = {%s};\ndiffuse[] = {%s};\nforcedDiffuse[] = {0,0,0,0};\nemmisive[] = {%s};\nspecular[] = {%s};\nspecularPower = %d;\n%sPixelShaderID = "Super";\nVertexShaderID = "Super";\n'
def uvt(src='tex', s=1): return '\tuvSource = "%s";\n\tclass uvTransform\n\t{\n\t\taside[] = {%g,0,0};\n\t\tup[] = {0,%g,0};\n\t\tdir[] = {0,0,0};\n\t\tpos[] = {0,0,0};\n\t};\n' % (src, s, s)


def rvmat(path, name=None, emis='0,0,0,1', spec=.8, power=90, macro=0, flags=''):
    P = 'DFB\\data\\dfb_'; o = RV % ('1,1,1,1', '1,1,1,1', emis, ','.join(['%g' % spec]*3)+',1', power, flags)
    st = [(P+name+'_nohq.paa' if name else '#(argb,8,8,3)color(0.5,0.5,1,1,NOHQ)', uvt()), ('#(argb,8,8,3)color(0.5,0.5,0.5,1,DT)', uvt()),
          (P+'grime_mc.paa' if macro else '#(argb,8,8,3)color(0,0,0,0,MC)', uvt('tex', macro or 1)), (P+'room_as.paa' if macro else '#(argb,8,8,3)color(1,1,1,1,AS)', uvt('tex1')),
          (P+name+'_smdi.paa' if name else '#(argb,8,8,3)color(1,0.4,0.5,1,SMDI)', uvt())]
    for i, (t, u) in enumerate(st, 1): o += 'class Stage%d\n{\n\ttexture = "%s";\n%s};\n' % (i, t, u)
    o += 'class Stage6\n{\n\ttexture = "#(ai,64,64,1)fresnel(1.3,0.7)";\n\tuvSource = "none";\n};\nclass Stage7\n{\n\ttexture = "dz\\data\\data\\env_land_co.paa";\n%s};\n' % uvt()
    open(path, 'w', newline='\r\n').write(o)


GLOW = {'crawl': '0.03,0.26,0.11,1', 'sac': '0.25,1.7,0.7,1'}       # the crawler, a soft green
STRUCTURAL = {'wall', 'wall_b', 'wall_c', 'wall_d', 'ceiling', 'floor', 'plaster_g', 'plaster_r', 'plaster_w', 'plaster_y', 'plaster_m', 'tile', 'metro', 'tile_w', 'floor_t', 'floor_c', 'rock', 'ballast', 'steel', 'plate', 'corr', 'soil', 'diamond'}


def grime(n=1024):
    a, b = noise(2.3, n, 31), noise(1.3, n, 32); o = np.zeros((n, n, 4), np.float32); o[..., :3] = mix((30, 25, 19), (54, 48, 38), b); o[..., 3] = step(a*.8+b*.2, .42, .82)*150; return o


def room_as(n=256):
    u = (np.arange(n)+.5)/n; f = 1-.62*np.exp(-np.minimum(u, 1-u)*11); return f[:, None]*f[None]*255


def dump(png, k, a):
    if png: Image.fromarray(np.clip(a, 0, 255).astype('uint8')).save(os.path.join(png, k+('.png' if a.shape[-1] == 4 else '.jpg')), quality=92)


def small(a, q): return np.asarray(Image.fromarray(np.clip(a, 0, 255).astype('uint8')).resize((q, q), Image.BOX)).astype(np.float32)


def material(job):
    k, out, png = job; p = lambda n: os.path.join(out, 'dfb_'+n)
    c, n, s, g = make(k); paa(c, p(k+'_co.paa')); dump(png, k+'_co', c)
    if k in GLOW: rvmat(p(k+'.rvmat'), emis=GLOW[k], spec=.7, power=120); return
    if k not in SCANS: rvmat(p(k+'.rvmat'), spec=.3, power=60); return
    z = SCANS[k][6]; n = small(n, z); dump(png, k+'_n', n)
    st = np.zeros((z, z, 4), np.float32); st[..., 1] = n[..., 1]; st[..., 2] = n[..., 2]; st[..., 3] = 255-n[..., 0]     # A=1-R, R=1-A
    paa(st, p(k+'_nohq.paa'), swizzle=(5, 4, 2, 3))
    q = np.full((512, 512, 3), 255, np.float32); q[..., 1] = small(s*255, 512); q[..., 2] = small(g*255, 512); paa(q, p(k+'_smdi.paa')); dump(png, k+'_s', q)
    rvmat(p(k+'.rvmat'), k, macro=.19 if k in STRUCTURAL else 0, power=140)


def write(out, png=None):
    """png: also dump plain images for the offline preview"""
    fetch()
    for f in os.listdir(out): os.remove(os.path.join(out, f))
    p = lambda k: os.path.join(out, 'dfb_'+k)
    with multiprocessing.Pool() as pool: pool.map(material, [(k, out, png) for k in list(SCANS)+list(PAINTED)], chunksize=1)
    d = decals(); paa(d, p('decals_ca.paa'), alpha=True); dump(png, 'decals_ca', d); rvmat(p('decals.rvmat'), spec=.35, power=70)
    g = grime(); paa(g, p('grime_mc.paa'), alpha=True); dump(png, 'grime_mc', g)
    a = np.full((256, 256, 3), 255, np.float32); a[..., 1] = a[..., 2] = room_as(); paa(a, p('room_as.paa')); dump(png, 'room_as', np.repeat(room_as()[..., None], 3, 2))
    rvmat(p('glass.rvmat'), spec=1, power=300)
    for k, e in (('lamp_on', '40,37,28,1'), ('red_on', '60,3,2,1'), ('green_on', '4,40,8,1'), ('screen_on', '6,18,10,1'), ('board_on', '1.5,11,3,1'), ('board_idle', '0.5,0.32,0.12,1')): rvmat(p(k+'.rvmat'), emis=e)
    rvmat(p('crawl_off.rvmat'), spec=.7, power=120)       # a dead one
    rvmat(p('flesh_on.rvmat'), 'flesh', emis='2.6,0.22,0.04,1', power=140)      # the Growth, while it roars


if __name__ == '__main__':
    import sys
    write(os.path.join(HERE, '..', 'DFB', 'data'), sys.argv[1] if len(sys.argv) > 1 else None)
