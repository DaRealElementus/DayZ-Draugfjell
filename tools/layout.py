"""Single source of truth for the bunker: areas, openings, doors, machines, furniture, lamps.
Metres, y = 0 is the floor of the settlement, the tram trackbed lies at y = -1.1. Edit here, then run build_assets.py.

   north        FARM - OLD MINE - SHRINE - mine passages            SHAFT - LABS (sealed, 12 m down)
   ============ tram tunnel =====[Hearth]=======[Works]=======[Citadel]=====
   south        HEARTH (homes, commons,   WORKS (turbines, power,  CITADEL (security,
                canteen, school, chapel)  workshop, storage)       medical, armory, map room)
"""
WALL = 0.2                      # each area owns this much wall inside its own rectangle
TRACK = -1.1
# floor levels of the districts
LOW, HIGH, MINE, MID, DEEP = -3.0, 2.0, 4.0, 1.5, -12.0      # homes and turbine hall, citadel, mine and farm, mine passages, labs
# room ids: the first eleven can be powered from the switchboard
HALL, BAR, ARM, WRK, MED, TUR, SEC, STO, LAB, PWR, TRAM, COM = range(12)
WATER, CAVE = -12.6, -16.0        # the flooded cave round the labs: water level and floor
ROOM_NAMES = ['HALLWAY', 'BARRACKS', 'ARMORY', 'WORKSHOP', 'MEDICAL', 'TURBINE HALL', 'SECURITY', 'STORAGE', 'LABS', 'POWER STATION', 'TRAM LINE', 'COMMONS']

AREAS, THEME, FLOOR, SLOPE = {}, {}, {}, {}
def area(name, x0, z0, x1, z1, h, room=HALL, tier=0, theme='conc', y=0.0, slope=None):
    """slope: (axis, from, to, y at from, y at to) - flat outside that stretch"""
    AREAS[name] = (x0, z0, x1, z1, h, room, tier); THEME[name] = theme; FLOOR[name] = y
    if slope: SLOPE[name] = slope

def floor_y(name, x, z):
    if name not in SLOPE: return FLOOR[name]
    ax, a, b, ya, yb = SLOPE[name]; t = ((x if ax == 'x' else z)-a)/(b-a); return ya+(yb-ya)*min(1, max(0, t))

# tram cars come first: they overlap the station track, and the first match wins when the game asks "which area is this"
# one tram, five stops. car0 is where its passengers are during a ride, right below the tunnel: see DFB_Tram.c
STOPS = {'car1': 41, 'car2': 93.5, 'car3': 131, 'car4': 177, 'car5': 211}       # Hearth, Old Mine, Works, Labs, Citadel
CARS = {'car0': 160, **STOPS}
RAIL = 81.55                      # middle of the track
for n, x in CARS.items(): area(n, x-5.5, RAIL-1.3, x+5.5, RAIL+1.3, 2.7, TRAM, 0, 'car', -13.5 if n == 'car0' else 0)
# ---- tram line
for n, a, b in (('t0', -10, 20), ('s1', 20, 60), ('t1a', 60, 85), ('t1b', 101, 110), ('s2', 110, 150), ('t2a', 150, 169), ('t2b', 184.8, 190), ('s3', 190, 230), ('t3', 230, 262)):
    area(n, a, 80, b, 86, 5.6 if n[0] == 't' else 6.4, HALL, 0, 'tunnel', TRACK)
# the two stops without a way in on foot: the tunnel makes room for the platform, people pass on the south side of the tram
for n, p, a, b in (('x1', 'pm', 85, 101), ('x2', 'pl', 169, 184.8)): area(n, a, 77.2, b, 83.2, 5.6, HALL, 0, 'tunnel', TRACK); area(p, a+1, 83.2, b, 86, 3.6, TRAM, 0, 'station')
LONELY = ('pm', 'pl')
for n, a, b in (('p1', 22, 58), ('p2', 112, 148), ('p3', 192, 228)): area(n, a, 70, b, 80, 5.3, TRAM, 1, 'station')
area('r1', 58, 77.2, 65, 80, 4.4, HALL, 0, 'conc', TRACK, ('x', 58.4, 62.8, 0, TRACK)); area('r2w', 105, 77.2, 112, 80, 4.4, HALL, 0, 'conc', TRACK, ('x', 107.2, 111.6, TRACK, 0))
area('r2', 148, 77.2, 155, 80, 4.4, HALL, 0, 'conc', TRACK, ('x', 148.4, 152.8, 0, TRACK)); area('r3', 185, 77.2, 192, 80, 4.4, HALL, 0, 'conc', TRACK, ('x', 187.2, 191.6, TRACK, 0))
# ---- HEARTH: where people lived
area('c1', 38, 52, 41, 70, 2.8, theme='home'); area('commons', 26, 28, 54, 52, 8.0, COM, 1, 'cavern')
area('barracks', 6, 36, 26, 52, 3.8, BAR, 1, 'home'); area('canteen', 54, 36, 74, 52, 3.8, COM, 1, 'canteen'); area('kitchen', 74, 40, 86, 52, 3.4, COM, 1, 'wash')
area('c2', 38, 14, 40.4, 28, 5.7, theme='home', y=LOW, slope=('z', 15.4, 26.8, LOW, 0)); area('c3', 10, 11.6, 72, 14, 2.7, theme='home', y=LOW); area('c4', 7.6, 11.6, 10, 36, 5.7, theme='home', y=LOW, slope=('z', 15, 34, LOW, 0))
for i in range(5): area('home%d' % (i+1), 12+i*10, 3, 20+i*10, 11.6, 2.9, COM, 1, 'cell', LOW)
area('wash', 14, 14, 30, 26, 3.2, COM, 1, 'wash', LOW); area('school', 46, 14, 62, 26, 3.4, COM, 1, 'school', LOW); area('chapel', 64, 14, 80, 31, 6.0, COM, 1, 'chapel', LOW)
# ---- WORKS
area('c5a', 86, 44, 100, 46.4, 4.2, y=-1.5, slope=('x', 87.4, 97.2, 0, -1.5)); area('c5b', 97.6, 30, 100, 44, 4.2, y=LOW, slope=('z', 33, 43, LOW, -1.5)); area('c5c', 100, 30, 108, 32.4, 2.7, y=LOW)
area('turbine', 108, 16, 134, 38, 8.0, TUR, 1, 'plant', LOW); area('c6', 118.8, 38, 121.2, 56, 5.7, y=LOW, slope=('z', 40, 54.4, LOW, 0)); area('c7', 102, 56, 160, 58.4, 2.8); area('c8', 128.8, 58.4, 131.2, 70, 2.8)
area('workshop', 102, 42, 118, 56, 4.0, WRK, 1, 'plant'); area('pumps', 122, 42, 136, 56, 4.0, COM, 1, 'plant'); area('power', 138, 40, 156, 56, 4.4, PWR, 1, 'plant'); area('storage', 106, 58.4, 126, 70, 4.0, STO, 2, 'plant')
area('c10', 160, 36, 162.4, 58.4, 2.7); area('c11', 162.4, 36, 184, 38.4, 4.7, slope=('x', 164, 182, 0, HIGH))
# ---- CITADEL
area('c12', 184, 30, 186.4, 60, 2.7, theme='mil', y=HIGH); area('c13', 186.4, 57.6, 236, 60, 2.8, theme='mil', y=HIGH); area('c14', 208.8, 60, 211.2, 70, 4.8, theme='mil', slope=('z', 60.8, 69.2, HIGH, 0)); area('c15', 186.4, 32, 236, 34.4, 2.8, theme='mil', y=HIGH); area('c16', 233.6, 34.4, 236, 57.6, 2.7, theme='mil', y=HIGH)
area('security', 188, 41, 206, 57.6, 4.0, SEC, 2, 'mil', HIGH); area('medical', 212, 41, 232, 57.6, 3.8, MED, 1, 'med', HIGH); area('armory', 190, 16, 208, 32, 4.0, ARM, 3, 'mil', HIGH); area('maproom', 212, 16, 230, 32, 4.0, COM, 2, 'mil', HIGH)
# ---- LABS, across the tracks behind the blast doors
area('r4', 181.5, 86, 184.5, 93, 3.4, HALL, 0, 'mil'); area('airlock', 179, 93, 187, 99, 3.4, LAB, 0, 'lab')
# the shaft: an open pit, and a ramp that winds down round its four sides
area('sh_s', 158, 99, 190, 102, 7.0, HALL, 0, 'mil', -4, ('x', 162, 180.6, -4, 0)); area('sh_w', 158, 102, 161, 123, 6.0, HALL, 0, 'mil', -7, ('z', 103.4, 119, -4, -7))
area('sh_n', 161, 120, 190, 123, 8.0, HALL, 0, 'mil', DEEP, ('x', 162.4, 186, -7, DEEP)); area('sh_e', 187, 102, 190, 120, 3.0, HALL, 0, 'mil', DEEP); area('pit', 161, 102, 187, 120, 16.0, HALL, 0, 'plant', DEEP)
# the dive dock at the bottom of the shaft; the labs behind it can only be opened from the inside
area('dock', 190, 101, 202, 123, 3.8, LAB, 5, 'plant', DEEP)
area('laba', 202, 101, 228, 123, 5.0, LAB, 4, 'lab', DEEP); area('labb', 228, 101, 250, 123, 7.0, LAB, 0, 'lab', DEEP); area('decon', 250, 105, 262, 119, 3.4, LAB, 4, 'lab', DEEP)
# ---- FLOODED CAVE: a maze under water between the dock and the labs
WET = []
def wet(name, x0, z0, x1, z1, h=3.0, tier=0, slope=None): area(name, x0, z0, x1, z1, h, LAB, tier, 'rock', CAVE, slope); WET.append(name)
wet('dive', 192, 123, 195, 136, 7.0, slope=('z', 124, 135, DEEP, CAVE)); wet('rise', 218, 123, 221, 136, 7.0, slope=('z', 124, 135, DEEP, CAVE))
for n, *r in (('w1', 190, 136, 208, 138.8), ('w2', 204, 138.8, 206.8, 145), ('w3', 190, 145, 216, 147.8), ('w4', 191, 147.8, 193.8, 154), ('w5', 190, 154, 201, 156.8), ('w6', 197, 156.8, 199.8, 163), ('w7', 190, 163, 238, 165.8),
              ('w8', 228, 156.8, 230.8, 163), ('w9', 206, 154, 250, 156.8), ('w10', 246, 150, 248.8, 154), ('w11', 224, 150, 226.8, 154), ('w12', 236, 138.8, 238.8, 142), ('w13', 212, 136, 244, 138.8)): wet(n, *r)
wet('outpost', 222, 142, 250, 150, 3.2, 5)          # a guard post that drowned with its men
# dead ends that rise above the water: a breath of air and a spare tank
wet('air1', 210, 147.8, 213.2, 153.6, 7.0, slope=('z', 148.4, 153, CAVE, -13.8)); wet('air2', 214, 157.2, 217.2, 163, 7.0, slope=('z', 157.8, 162.4, -13.8, CAVE)); wet('air3', 244, 136, 250, 138.8, 7.0, slope=('x', 244.8, 249.4, CAVE, -13.8))
AIR = [('air1', 211.6, 152.6), ('air2', 215.6, 158.2), ('air3', 249, 137.4)]
# ---- GARRISON: the soldiers' half of the citadel, with a back way up from the turbine hall
area('gk', 134, 33.6, 152, 36, 7.7, theme='mil', y=LOW, slope=('x', 135, 151, LOW, HIGH)); area('guard', 170, 24.6, 184, 36, 3.4, HALL, 5, 'mil', HIGH); area('g1', 136, 22, 184, 24.6, 2.8, HALL, 5, 'mil', HIGH)
area('quarters', 152, 24.6, 170, 36, 3.4, ARM, 5, 'mil', HIGH); area('opsroom', 136, 24.6, 152, 33.6, 3.6, ARM, 5, 'mil', HIGH); area('ordnance', 136, 10.6, 152, 22, 3.8, ARM, 5, 'mil', HIGH)
area('killhouse', 152, 10.6, 172, 22, 4.4, ARM, 5, 'mil', HIGH); area('brig', 172, 10.6, 184, 22, 3.2, ARM, 5, 'mil', HIGH); area('range', 136, 3, 184, 10.6, 3.4, HALL, 5, 'mil', HIGH)
# ---- OLD MINE, farm and helipad: only the tram goes there
area('m1', 92, 86, 95, 100, 4.6, theme='rock', slope=('z', 87.6, 98.4, 0, MID)); area('m2', 60, 100, 95, 103, 5.5, theme='rock', y=MID, slope=('x', 78, 91.6, MINE, MID)); area('m5', 95, 100, 122, 102.8, 2.9, theme='rock', y=MID)
area('mine', 36, 94, 60, 116, 7.0, COM, 1, 'rock', MINE); area('shrine', 64, 103, 80, 117, 4.6, COM, 1, 'rock', MINE); area('farm', 10, 96, 36, 118, 4.5, COM, 1, 'farm', MINE)

# ---- HELIPAD: an old launch silo with a steel roof, north of the works
area('pad', 98, 102.8, 126, 123, 12.0, COM, 2, 'plant', MID)
PITS = {'turbine': (117, 20, 125, 28, 6.5, (120, 24.9, 122, 28))}      # hole in the floor (x0, z0, x1, z1), depth, and the walkway across it
SILO = {'pad': (106.5, 107.5, 118.5, 118.5, 9.0)}     # opening in the ceiling (x0, z0, x1, z1) and how far the silo goes up
WRECK = (103.5, 109.5, 120.5, 116.5)                  # kept free of furniture: the helicopter comes down here

# (area a, area b, x, z, axis the opening faces, width, kind)
#   open = no door, door = normal, tram = sliding car door, airlock/containment/decon = opened by the quest
PORTALS = [(p, c, STOPS[c], z, 'z', 1.4, 'tram') for p, c, z in (('p1', 'car1', 80), ('pm', 'car2', 83.2), ('p2', 'car3', 80), ('pl', 'car4', 83.2), ('p3', 'car5', 80))]
TUBE = [('t0', 's1', 20), ('s1', 't1a', 60), ('t1b', 's2', 110), ('s2', 't2a', 150), ('t2b', 's3', 190), ('s3', 't3', 230)]
NECK = [('t1a', 'x1', 85), ('x1', 't1b', 101), ('t2a', 'x2', 169), ('x2', 't2b', 184.8)]
PORTALS += [(a, b, x, 84.2, 'x', 2.8, 'open') for a, b, x in TUBE]+[(a, b, x, 81.6, 'x', 2.6, 'open') for a, b, x in NECK]
PORTALS += [
    ('p1', 'r1', 58, 78.6, 'x', 2.0, 'open'), ('r1', 't1a', 64, 80, 'z', 1.5, 'open'), ('p2', 'r2w', 112, 78.6, 'x', 2.0, 'open'), ('r2w', 't1b', 106, 80, 'z', 1.5, 'open'),
    ('p2', 'r2', 148, 78.6, 'x', 2.0, 'open'), ('r2', 't2a', 154, 80, 'z', 1.5, 'open'), ('p3', 'r3', 192, 78.6, 'x', 2.0, 'open'), ('r3', 't2b', 186, 80, 'z', 1.5, 'open'),
    # hearth
    ('p1', 'c1', 39.5, 70, 'z', 2.0, 'open'), ('c1', 'commons', 39.5, 52, 'z', 2.0, 'open'), ('commons', 'barracks', 26, 44, 'x', 1.6, 'door'), ('commons', 'canteen', 54, 44, 'x', 2.4, 'open'), ('canteen', 'kitchen', 74, 46, 'x', 1.6, 'open'),
    ('commons', 'c2', 39.2, 28, 'z', 1.6, 'open'), ('c2', 'c3', 39.2, 14, 'z', 1.6, 'open'), ('c3', 'c4', 10, 12.8, 'x', 1.6, 'open'), ('c4', 'barracks', 8.8, 36, 'z', 1.6, 'door'),
    *[('c3', 'home%d' % (i+1), 16+i*10, 11.6, 'z', 1.3, 'open') for i in range(5)], ('c3', 'wash', 22, 14, 'z', 1.5, 'open'), ('c3', 'school', 54, 14, 'z', 1.5, 'open'), ('c3', 'chapel', 68, 14, 'z', 1.8, 'open'),
    # works
    ('kitchen', 'c5a', 86, 45.2, 'x', 1.6, 'open'), ('c5a', 'c5b', 98.8, 44, 'z', 1.6, 'open'), ('c5b', 'c5c', 100, 31.2, 'x', 1.6, 'open'), ('c5c', 'turbine', 108, 31.2, 'x', 1.6, 'door'),
    ('turbine', 'c6', 120, 38, 'z', 1.6, 'door'), ('c6', 'c7', 120, 56, 'z', 1.6, 'open'), ('c7', 'c8', 130, 58.4, 'z', 1.6, 'open'), ('c8', 'p2', 130, 70, 'z', 1.6, 'open'),
    ('c7', 'workshop', 110, 56, 'z', 1.6, 'door'), ('c7', 'pumps', 127, 56, 'z', 1.6, 'open'), ('c7', 'power', 147, 56, 'z', 1.6, 'door'), ('c7', 'storage', 113, 58.4, 'z', 1.6, 'door'),
    ('c7', 'c10', 160, 57.2, 'x', 1.6, 'open'), ('c10', 'c11', 162.4, 37.2, 'x', 1.6, 'open'), ('c11', 'c12', 184, 37.2, 'x', 1.6, 'open'),
    # citadel
    ('c12', 'c13', 186.4, 58.8, 'x', 1.6, 'open'), ('c13', 'c14', 210, 60, 'z', 1.6, 'open'), ('c14', 'p3', 210, 70, 'z', 1.6, 'open'), ('c12', 'c15', 186.4, 33.2, 'x', 1.6, 'open'), ('c15', 'c16', 234.8, 34.4, 'z', 1.6, 'open'), ('c13', 'c16', 234.8, 57.6, 'z', 1.6, 'open'),
    ('c13', 'security', 197, 57.6, 'z', 1.6, 'door'), ('c13', 'medical', 222, 57.6, 'z', 1.6, 'door'), ('c15', 'armory', 200, 32, 'z', 1.6, 'door'), ('c15', 'maproom', 220, 32, 'z', 1.6, 'door'),
    # labs
    ('pl', 'r4', 183, 86, 'z', 2.0, 'open'), ('r4', 'airlock', 183, 93, 'z', 1.6, 'airlock'), ('airlock', 'sh_s', 183, 99, 'z', 1.6, 'airlock'), ('sh_s', 'sh_w', 159.5, 102, 'z', 2.0, 'open'), ('sh_w', 'sh_n', 161, 121.5, 'x', 2.0, 'open'), ('sh_n', 'sh_e', 188.5, 120, 'z', 2.0, 'open'), ('sh_e', 'pit', 187, 106, 'x', 3.0, 'open'), ('sh_e', 'pit', 187, 116, 'x', 3.0, 'open'), ('sh_e', 'dock', 190, 112, 'x', 1.6, 'open'), ('dock', 'laba', 202, 112, 'x', 1.6, 'floodgate'), ('laba', 'labb', 228, 112, 'x', 1.6, 'containment'), ('labb', 'decon', 250, 112, 'x', 1.6, 'decon'),
    # flooded cave
    ('dock', 'dive', 193.5, 123, 'z', 2.0, 'open'), ('dive', 'w1', 193.5, 136, 'z', 2.0, 'open'), ('w1', 'w2', 205.4, 138.8, 'z', 2.0, 'open'), ('w2', 'w3', 205.4, 145, 'z', 2.0, 'open'), ('w3', 'w4', 192.4, 147.8, 'z', 2.0, 'open'), ('w4', 'w5', 192.4, 154, 'z', 2.0, 'open'), ('w5', 'w6', 198.4, 156.8, 'z', 2.0, 'open'), ('w6', 'w7', 198.4, 163, 'z', 2.0, 'open'),
    ('w7', 'w8', 229.4, 163, 'z', 2.0, 'open'), ('w8', 'w9', 229.4, 156.8, 'z', 2.0, 'open'), ('w9', 'w10', 247.4, 154, 'z', 2.0, 'open'), ('w10', 'outpost', 247.4, 150, 'z', 2.0, 'open'), ('w9', 'w11', 225.4, 154, 'z', 2.0, 'open'), ('w11', 'outpost', 225.4, 150, 'z', 2.0, 'open'), ('outpost', 'w12', 237.4, 142, 'z', 2.0, 'open'), ('w12', 'w13', 237.4, 138.8, 'z', 2.0, 'open'), ('w13', 'rise', 219.5, 136, 'z', 2.0, 'open'), ('rise', 'laba', 219.5, 123, 'z', 1.8, 'open'),
    ('w3', 'air1', 211.6, 147.8, 'z', 2.0, 'open'), ('w7', 'air2', 215.6, 163, 'z', 2.0, 'open'), ('w13', 'air3', 244, 137.4, 'x', 2.0, 'open'),
    # garrison
    ('c12', 'guard', 184, 33, 'x', 1.6, 'open'), ('guard', 'g1', 180, 24.6, 'z', 1.6, 'open'), ('g1', 'quarters', 163, 24.6, 'z', 1.6, 'door'), ('g1', 'opsroom', 144, 24.6, 'z', 1.6, 'door'), ('g1', 'ordnance', 146, 22, 'z', 1.6, 'door'), ('g1', 'killhouse', 158, 22, 'z', 1.6, 'open'), ('g1', 'brig', 178, 22, 'z', 1.6, 'open'),
    ('killhouse', 'range', 168, 10.6, 'z', 1.6, 'open'), ('ordnance', 'range', 140, 10.6, 'z', 1.6, 'open'), ('turbine', 'gk', 134, 34.8, 'x', 1.6, 'door'), ('gk', 'quarters', 152, 34.8, 'x', 1.6, 'open'),
    # mine loop
    ('pm', 'm1', 93.5, 86, 'z', 2.0, 'open'), ('m1', 'm2', 95-1.5, 100, 'z', 2.2, 'open'), ('m1', 'm5', 94.0, 100, 'z', .01, 'skip'), ('m2', 'm5', 95, 101.4, 'x', 2.0, 'open'), ('m2', 'mine', 60, 101.5, 'x', 2.2, 'open'), ('m2', 'shrine', 72, 103, 'z', 2.0, 'open'),
    ('m5', 'pad', 112, 102.8, 'z', 2.6, 'open'),
    ('mine', 'farm', 36, 106, 'x', 2.0, 'open'),
]
PORTALS = [p for p in PORTALS if p[6] != 'skip']
# walls that are left out over a stretch: (area a, area b, axis, coordinate, from, to, bottom, top) in world heights
CUTS = [(a, b, 'x', x, 80.2, 85.6, TRACK, 3.9) for a, b, x in TUBE]+[(a, b, 'x', x, 80.2, 83.0, TRACK, 3.9) for a, b, x in NECK]
CUTS += [(p, x, 'z', 83.2, STOPS[c]-.7, STOPS[c]+.7, 0, 2.1) for p, x, c in (('pm', 'x1', 'car2'), ('pl', 'x2', 'car4'))]      # the gates
CUTS += [(p, s, 'z', 80, a, b, 0, 3.4) for p, s, a, b in (('p1', 's1', 22.6, 57.4), ('p2', 's2', 112.6, 147.4), ('p3', 's3', 192.6, 227.4))]
# the ramp looks out over the pit: the parapet steps down with the floor
for n, ax, co, a, b, st in (('sh_s', 'z', 102, 162.5, 186.5, 3.0), ('sh_w', 'x', 161, 103.5, 118.5, 3.0), ('sh_n', 'z', 120, 162.5, 183.5, 3.0)):
    u = a
    while u < b-.01:
        f = max(floor_y(n, *((v, co) if ax == 'z' else (co, v))) for v in (u, u+st)); CUTS.append((n, 'pit', ax, co, u+.15, u+st-.15, round(f+1.0, 3), round(f+2.45, 3))); u += st
WINDOWS = []
# station: (model, area, x, z, yaw, kind, index)
CELL = (137.5, 6.8, 90)     # the colonel's chamber at the end of the range, x z yaw
STATIONS = [
    ('turbine', 'turbine', 121, 24, 0, 'GENERATOR', 0), ('generator', 'workshop', 104.6, 44.4, 0, 'GENERATOR', 1), ('generator', 'storage', 123.4, 61, 270, 'GENERATOR', 2),
    *[('zone%d' % r, 'power', 147, 47, 0, 'BREAKER', r) for r in (BAR, ARM, WRK, MED, TUR, SEC, STO, LAB, PWR, TRAM, COM)],      # the rooms on the touch screen, see BOARD
    *[('gridslot%d' % (i+1), 'power', 147, 47, 0, 'BREAKER', 12+i) for i in range(4)],      # its line lamps, the fourth for the garrison's batteries
    ('console', 'security', 197, 42.4, 0, 'CONSOLE', 0), ('centrifuge', 'medical', 222, 41.9, 0, 'CENTRIFUGE', 0), ('encoder', 'workshop', 112, 42.6, 0, 'ENCODER', 0),
    ('reader', 'r4', 184.3, 92.2, 270, 'READER', 0),
    ('valve', 'laba', 202.2, 105, 90, 'VALVE', 0), ('valve', 'laba', 202.2, 119, 90, 'VALVE', 1), ('valve', 'laba', 216, 122.8, 180, 'VALVE', 2),
    ('incinerator', 'labb', 239, 121.6, 180, 'INCINERATOR', 0),
    ('locker', 'decon', 254, 118.3, 180, 'LOCKER', 0), ('locker', 'decon', 255.4, 118.3, 180, 'LOCKER', 1),
    # radiation suits for the canister: 10 and up
    ('locker', 'mine', 55.4, 94.3, 0, 'LOCKER', 10), ('locker', 'turbine', 123.6, 16.3, 0, 'LOCKER', 11), ('locker', 'p1', 36.4, 70.3, 0, 'LOCKER', 12),
    ('lever', 'decon', 261.8, 112, 270, 'EXIT', 0),
    ('radioset', 'maproom', 221, 16.3, 0, 'RADIO', 0), ('roofswitch', 'pad', 98.2, 108, 90, 'ROOF', 0), ('vent', 'pumps', 135.8, 47.6, 270, 'VENT', 0), ('cask', 'turbine', 130.4, 17, 0, 'CASK', 0),
    ('maskbox', 'pad', 98.2, 105, 90, 'MASKS', 0), ('maskbox', 'p2', 126.4, 70.2, 0, 'MASKS', 1),
    # and where the air is clean, so that nobody has to go in without one
    ('maskbox', 'barracks', 25.8, 41.2, 270, 'MASKS', 2), ('maskbox', 'p1', 43, 70.2, 0, 'MASKS', 3), ('maskbox', 'c7', 126.6, 58.2, 180, 'MASKS', 4),
    ('maskbox', 'power', 150.4, 55.8, 180, 'MASKS', 5), ('maskbox', 'turbine', 133.8, 27, 270, 'MASKS', 6), ('maskbox', 'mine', 59.8, 104.6, 270, 'MASKS', 7), ('maskbox', 'p3', 214, 70.2, 0, 'MASKS', 8),
    ('breach', 'pad', 104, 122.8, 180, 'BREACH', 0), ('breach', 's2', 119, 85.8, 180, 'BREACH', 1), ('breach', 'p2', 134.6, 70.2, 0, 'BREACH', 2),
    *[('commander', 'opsroom', 141.6+2.4*i, 33.3, 180, 'COMMAND', i) for i in range(3)],      # the colonel's key fits all three, once: see DFB_Order
    ('nvgcase', 'ordnance', 136.3, 18, 90, 'NVG', 0), ('divelocker', 'dock', 190.3, 118.6, 90, 'DIVELOCKER', 0), ('compressor', 'dock', 190.3, 105, 90, 'COMPRESSOR', 0), ('floodlever', 'laba', 202.25, 114.4, 90, 'FLOODGATE', 0),
    ('cellpanel', 'range', 141, 3.3, 0, 'CELL', 0),
    # what is left of Project Draug, the texts are in DFB_Files.c
    *[('dossier', a, x, z, y, 'DOSSIER', i) for i, (a, x, z, y) in enumerate((('medical', 224, 57.3, 180), ('barracks', 6.3, 42.5, 90), ('armory', 201, 16.3, 0), ('security', 201.5, 41.3, 0), ('quarters', 158, 24.9, 0), ('range', 143.5, 10.3, 180), ('laba', 208.5, 101.3, 0), ('labb', 249.7, 114, 270)))],
    # calls the tram; index = 10 + stop. The five buttons inside it come and go with it, see DFB_Tram.Park
    *[('tramcall', p, STOPS[c]+dx, z, 180, 'TRAM', 10+i) for i, (p, c, dx, z) in enumerate((('p1', 'car1', 2.1, 79), ('pm', 'car2', 2.1, 85.7), ('p2', 'car3', 2.1, 79), ('pl', 'car4', 2.1, 85.7), ('p3', 'car5', 2.1, 79)))],
]
# furniture: (kind, area, x, z, yaw). Front of every piece is +Z at yaw 0.
P = PROPS = []
def put(ar, *items): P.extend((k, ar, x, z, y) for k, x, z, y in items)
def row(ar, kind, xs, zs, yaw): P.extend((kind, ar, x, z, yaw) for x in xs for z in zs)
row('barracks', 'bunk', (9.6, 12.4, 15.2, 18.0, 20.8), (50.6,), 180); row('barracks', 'bunk', (13, 15.8, 18.6, 21.4), (37.4,), 0)
put('barracks', ('table', 15, 44, 0), ('stool', 14, 45.1, 20), ('stool', 16.2, 43, 200), ('stove', 7.2, 44.5, 90), ('shelf', 6.6, 48.5, 90), ('lockers', 24, 37, 0), ('laundry', 19.5, 45.5, 0), ('crate', 24.6, 50.6, 200), ('rug', 15, 44, 0), *[('screen', x, 49.8, 90) for x in (8.2, 11, 13.8, 16.6, 19.4, 22.2)], *[('screen', x, 38.3, 90) for x in (11.6, 14.4, 17.2, 20)], ('table', 11, 43, 90), ('mess', 21.6, 42.4, 90), ('laundry', 10, 46.9, 0))
put('commons', *[('shack' if i % 2 else 'loft', x, 49.6, 180) for i, x in enumerate((29.2, 34.6, 44.6, 50.2))], *[('loft' if i % 2 else 'shack', x, 30.4, 0) for i, x in enumerate((29.4, 34.9, 43.9, 49.5))],
    ('loft', 29.7, 38.2, 90), ('loft', 50.4, 38.2, 270), ('hearthfire', 40, 39.6, 0), ('bench', 40, 42.6, 180), ('bench', 37, 39.6, 90), ('bench', 43, 39.6, 270), ('watertank', 34.6, 36.4, 90), ('stall', 45.6, 36, 300), ('stall', 34.4, 41.4, 60), ('stall', 46, 41.8, 215),
    ('barrel', 38.2, 51, 0), ('barrel', 41.2, 50.6, 0), ('sandbags', 41.6, 46.6, 0), ('laundry', 39.8, 33.4, 0), ('laundry', 33.6, 45.4, 90), ('lightline', 40, 40, 0), ('lightline', 40, 40, 90), ('crate', 52.6, 34.4, 260), ('crate', 27.2, 34.2, 95), ('pram', 47.4, 45.6, 200), ('barrel', 36.9, 29, 0))
for z in (40, 44.8, 49): row('canteen', 'mess', (58.6, 64, 69.4), (z,), 0)
put('canteen', ('counter', 69, 37.4, 0), ('shelf', 56.6, 36.6, 0), ('crate', 72.4, 50.8, 190))
put('kitchen', ('stove', 77, 51, 180), ('stove', 79, 51, 180), ('counter', 82.6, 51, 180), ('sinkrow', 80, 40.7, 0), ('shelf', 74.7, 42, 90), ('table', 80.4, 46, 0), ('barrel', 85.2, 41, 0), ('barrel', 85.3, 42, 0))
for i in range(5):
    x = 16+i*10; flip = i % 2
    put('home%d' % (i+1), ('bunk' if i in (0, 3) else 'bed', x-3 if flip else x+3, 4.6, 0), ('bed', x+1.2 if flip else x-1.2, 4.6, 0), ('stove', x+3.2 if flip else x-3.2, 5, 90 if not flip else 270), ('smalltable', x-.2, 8, 15*i), ('stool', x+1, 8.4, 40), ('shelf', x-3.4 if flip else x+3.4, 9, 90 if flip else 270), ('rug', x, 7.8, 90), ('curtain', x, 11.2, 180), ('crate', x+2.9 if flip else x-2.9, 10.6, 170))
put('c3', ('laundry', 30, 12.8, 90), ('barrel', 45.6, 13.4, 0), ('crate', 71, 12.6, 90), ('pram', 34.4, 13.2, 60), ('barrel', 12.4, 13.4, 0)); put('c1', ('crate', 38.7, 60, 90), ('barrel', 40.5, 56, 0), ('sandbags', 38.45, 66, 90)); put('c4', ('crate', 8.1, 13, 90))
put('wash', ('sinkrow', 18, 25.2, 180), ('sinkrow', 25, 25.2, 180), ('stalls', 16.5, 14.8, 0), ('bench', 27.6, 20, 270), ('watertank', 15.6, 22, 90)); row('wash', 'shower', (29.2,), (16.4, 18), 270)
row('school', 'desk', (50, 53, 56), (18.6, 21.2), 0); put('school', ('blackboard', 53, 25.6, 180), ('table', 53, 24.2, 180), ('shelf', 46.7, 18, 90), ('shelf', 46.7, 21, 90), ('rug', 59.6, 22, 0), ('crate', 60.8, 24.6, 210))
for z in (18.5, 20.7, 22.9, 25.1): row('chapel', 'pew', (69, 75.4), (z,), 0)
put('chapel', ('altar', 72.2, 29, 180), ('shelf', 64.7, 28, 90), ('crate', 79, 16, 300))
put('turbine', ('sparerunner', 121, 33.6, 20), ('turbinepit', 121, 24, 0), ('crate', 109.6, 18, 80), ('crate', 129.4, 36.8, 200), ('shelf', 133.3, 20, 270), ('shelf', 133.3, 23, 270), ('table', 112, 37, 180), ('barrel', 109, 35.6, 0), ('barrel', 109.3, 36.7, 0), ('watertank', 131, 30, 270), ('crate', 115, 20.6, 15), ('crate', 115.2, 18.4, 100), ('barrel', 126, 18, 0), ('barrel', 126.8, 18.5, 0), ('pump', 113.6, 23, 90), ('switchgear', 128.6, 37.4, 180), ('switchgear', 131.2, 37.4, 180), ('table', 128, 29.4, 90), ('ductrun', 121, 17, 0), ('gantry', 121, 24, 0))
put('workshop', ('table', 106, 55, 180), ('table', 114.8, 55, 180), ('shelf', 117.4, 45, 270), ('shelf', 117.4, 48, 270), ('crate', 103.4, 52, 90), ('lathe', 110, 48.6, 0), ('barrel', 116.8, 51.4, 0), ('lockers', 108, 42.6, 0))
put('pumps', ('watertank', 124.4, 45, 90), ('watertank', 124.4, 50, 90), ('watertank', 133.6, 45, 270), ('pump', 129, 44, 0), ('pump', 129, 48, 0), ('crate', 134.6, 54.6, 200), ('shelf', 135.4, 50, 270))
put('power', ('gridboard', 147, 47, 0), ('table', 147, 41, 0), ('shelf', 155.4, 45, 270), ('switchgear', 153.4, 50, 270), ('switchgear', 153.4, 53, 270), ('crate', 151, 41.2, 10), ('stool', 146, 42.4, 30), ('switchgear', 138.7, 43.6, 90), ('switchgear', 138.7, 46.6, 90), ('switchgear', 138.7, 49.6, 90), ('barrel', 139, 55, 0), ('crate', 155, 41.6, 250))
row('storage', 'shelf', (109, 111.6), (69.4,), 180); row('storage', 'shelf', (117, 119.6), (64.4,), 0); put('storage', ('crate', 124.8, 68.8, 200), ('crate', 123, 69.2, 170), ('crate', 107.4, 60, 80), ('barrel', 121, 69.2, 0), ('barrel', 120, 69.2, 0), ('shelf', 106.6, 65, 90))
put('c5a', ('barrel', 98.2, 45.9, 0)); put('c7', ('crate', 104, 57.8, 90), ('barrel', 136.6, 56.6, 0), ('crate', 154, 56.8, 90)); put('c10', ('crate', 160.6, 46, 90))
put('security', ('shelf', 188.7, 46, 90), ('shelf', 188.7, 49, 90), ('lockers', 204.6, 45, 270), ('lockers', 204.6, 48.4, 270), ('table', 196, 49.6, 0), ('stool', 195, 50.8, 0), ('crate', 204.6, 56.2, 220), ('cage', 191, 54, 0))
row('medical', 'bed', (214.5, 217, 226.8, 229.4), (55.6,), 180); put('medical', ('shelf', 212.7, 45, 90), ('shelf', 212.7, 48, 90), ('shelf', 231.3, 48, 270), ('table', 222, 49, 0), ('operating', 226, 45.6, 0), ('sinkrow', 217, 41.7, 0), ('lockers', 230.6, 44, 270))
row('armory', 'gunrack', (190.7,), (19, 22, 25), 90); row('armory', 'gunrack', (207.3,), (19, 22, 25), 270); put('armory', ('shelf', 195, 16.6, 0), ('shelf', 199, 16.6, 0), ('shelf', 203, 16.6, 0), ('crate', 191.4, 30.4, 80), ('crate', 206.6, 30.4, 280), ('table', 199, 23, 0), ('crate', 198, 26, 0))
put('maproom', ('maptable', 221, 24, 0), ('shelf', 212.7, 22, 90), ('shelf', 229.3, 22, 270), ('lockers', 214, 17, 0), ('table', 226.6, 30.6, 180), ('stool', 219, 26.2, 10), ('stool', 223.4, 26, 50))
for p, x in (('p1', 40), ('p2', 130), ('p3', 210)): put(p, ('bench', x-9, 71, 0), ('bench', x+9, 71, 0), ('kiosk', x-14.6, 72, 0), ('crate', x+15.6, 71.4, 10), ('barrel', x+14, 71, 0)); row(p, 'column', (x-12, x-6, x+6, x+12), (74.6,), 0)
put('p1', ('sandbags', 30, 77.8, 0), ('bed', 47, 71.8, 90), ('bed', 49.4, 74.4, 0)); put('p3', ('sandbags', 204, 77.6, 0), ('sandbags', 216, 77.6, 0)); put('p2', ('sandbags', 138, 77.6, 0))
put('t0', ('collapse', -6.6, 83, 90)); put('t3', ('collapse', 258.6, 83, 270), ('wreck', 243, 81.6, 0)); put('t2a', ('barrel', 157, 85.3, 0))
put('farm', *[('planter', x, z, 0) for x in (16, 23, 30) for z in (101, 105, 109, 113)], ('watertank', 12, 116, 90), ('barrel', 34.6, 97.2, 0), ('table', 26, 97, 0), ('shelf', 20.6, 117.3, 180), ('crate', 34.4, 116.4, 220))
put('mine', ('minecart', 48, 106, 70), ('minecart', 42, 111, 15), ('timber', 48, 100, 15), ('timber', 56, 103, 90), ('timber', 46, 111, 40), ('rubble', 52, 97, 0), ('rubble', 40, 104, 40), ('watertank', 57.6, 109.4, 0), ('timber', 44, 104, 0), ('timber', 52, 108, 0), ('rubble', 57, 113, 0), ('rubble', 38.6, 97, 0), ('crate', 58, 96, 40), ('shelf', 50, 115.3, 180), ('barrel', 39, 114.6, 0)); put('shrine', ('graves', 72, 112, 0), ('altar', 72, 115.6, 180), ('bench', 66, 107, 90))
row('m2', 'timber', (63, 68, 75), (101.5,), 90)
put('pit', ('lift', 174, 111, 0), ('crate', 165, 105, 20), ('crate', 166.4, 104.6, 80), ('barrel', 170, 118.6, 0), ('barrel', 170.8, 118.9, 0), ('pump', 164, 116, 90), ('minecart', 181, 108, 30), ('sandbags', 182, 113, 80), ('rubble', 179, 117.6, 0), ('crate', 177.6, 104, 100), ('cage', 168, 111, 0)); row('m5', 'timber', (99, 107, 118), (101.4,), 90)
put('laba', ('tank', 207, 107, 0), ('tank', 207, 112, 0), ('tank', 207, 117, 0), ('tank', 222, 119, 0), ('table', 214, 107.5, 90), ('table', 214, 115, 90), ('shelf', 220, 101.6, 0), ('shelf', 217.5, 101.6, 0), ('shelf', 227.4, 117, 270), ('crate', 226.6, 121.6, 210), ('operating', 218, 111, 40), ('cage', 205, 121.6, 0), ('table', 211, 103, 0), ('table', 220.6, 107, 90), ('shelf', 214, 119, 0), ('shelf', 214, 118.4, 180), ('shelf', 210.4, 110.8, 90), ('lockers', 204, 101.6, 0), ('barrel', 227.2, 107, 0), ('barrel', 227.2, 108, 0))
put('labb', ('growth', 234.4, 119.6, 0), ('growth', 244.4, 120.6, 60), ('growth', 230.6, 116, 0), ('tank', 233, 104, 0), ('tank', 245, 116, 0), ('table', 238, 103, 0), ('operating', 242, 106, 60), ('lockers', 248.8, 118, 270), ('growth', 248, 104, 0), ('cage', 231, 104.4, 0)); put('decon', ('shelf', 258.5, 105.6, 0), ('shelf', 261.4, 107.6, 270), ('crate', 252, 106.4, 20), ('shower', 258.4, 117.6, 180))
# second pass: break the big rooms up into aisles and corners
put('security', ('shelf', 200.6, 51.6, 90), ('shelf', 201.3, 51.6, 270), ('shelf', 192, 47, 0), ('shelf', 192, 46.4, 180), ('table', 201.4, 44, 90), ('sandbags', 199.8, 55, 60), ('crate', 189, 43, 90), ('crate', 193.6, 43, 10), ('barrel', 205.4, 53.6, 0), ('radio', 204, 41.8, 0))
put('armory', *[(k, x, z, y) for x in (194.4, 203.6) for k, z, y in (('shelf', 21, 90), ('shelf', 25.4, 90))], *[(k, x, z, y) for x in (195, 204.2) for k, z, y in (('shelf', 21, 270), ('shelf', 25.4, 270))], ('crate', 199, 20.4, 5), ('crate', 201.2, 29.4, 15), ('crate', 196.4, 29.8, 170), ('barrel', 193.4, 30.8, 0), ('sandbags', 203.6, 29.4, 0))
put('maproom', ('radio', 216.6, 16.8, 0), ('table', 214.6, 27, 90), ('screen', 216.2, 28.8, 0), ('shelf', 227, 18.6, 0), ('crate', 228.8, 28, 90), ('bed', 213, 30, 0), ('crate', 217, 30.8, 180), ('blackboard', 226, 16.6, 0), ('barrel', 229.2, 25, 0))
put('medical', *[('screen', x, 55.4, 90) for x in (215.75, 218.4, 225.6, 228.1)], *[('bed', x, z, 0) for x in (215.4, 218) for z in (51.6,)], ('screen', 216.7, 51.4, 90), ('screen', 226, 48.4, 0), ('bed', 228.8, 50.4, 90), ('table', 219.4, 46.4, 90), ('crate', 213, 42, 80), ('operating', 229, 46.6, 20), ('stool', 224.6, 46.6, 0))
put('wash', ('stalls', 21.4, 17.6, 180), ('screen', 25.2, 21.6, 90), ('laundry', 20.4, 21.8, 0), ('barrel', 28.4, 25, 0), ('crate', 15.4, 18.6, 90), ('bench', 23.6, 22.6, 90))
put('chapel', ('bed', 65.2, 22, 0), ('barrel', 79, 29.6, 0), ('stove', 79.4, 24, 270), ('rug', 72.2, 26.6, 0)); put('school', ('screen', 58.6, 24, 90), ('stove', 61.2, 17.4, 270), ('crate', 47, 25, 80), ('pram', 48.6, 15.4, 40), ('desk', 50, 23.6, 10))
put('storage', ('shelf', 109, 65.2, 0), ('shelf', 109, 64.6, 180), ('shelf', 114.4, 66, 90), ('crate', 116.4, 60.2, 0), ('crate', 118.4, 60.4, 30)); put('workshop', ('shelf', 113.8, 49.4, 90), ('crate', 106.6, 51.4, 30), ('minecart', 113.4, 53, 80), ('barrel', 103, 54.8, 0))
put('laba', ('screen', 211.4, 119.6, 90), ('growth', 226, 113.6, 0))
put('p1', ('shack', 53, 73.4, 270)); put('p2', ('shack', 115.6, 72.4, 0), ('laundry', 121, 73.4, 0), ('bed', 146.4, 72, 0)); put('p3', ('screen', 196, 73, 0), ('bed', 196.4, 71.6, 90), ('crate', 222, 72, 10))
put('pad', ('helipad', 112, 113, 0), ('watertank', 124.6, 111, 270), ('watertank', 99.4, 121.6, 90), ('crate', 106, 121.8, 15), ('barrel', 107.6, 122.2, 0), ('barrel', 108.3, 121.9, 0), ('crate', 114.6, 121.9, 80), ('crate', 115.8, 122, 95), ('barrel', 99.2, 111, 0), ('crate', 99.4, 112, 10), ('crate', 124.4, 105, 260), ('crate', 124.6, 107, 80), ('barrel', 124.8, 119, 0), ('barrel', 124.9, 120, 0), ('barrel', 124.2, 119.6, 0), ('shelf', 119, 122.4, 180), ('shelf', 121.6, 122.4, 180), ('sandbags', 107, 104.6, 0), ('sandbags', 117, 104.6, 0), ('lockers', 99, 119, 90), ('table', 101, 103.8, 0), ('cage', 123, 114.6, 0), ('pump', 100.4, 114, 90))
# garrison
put('guard', ('sandbags', 181.4, 30.4, 90), ('sandbags', 181.4, 35.2, 60), ('table', 173, 34.8, 180), ('lockers', 170.8, 31, 90), ('crate', 171, 27, 80), ('barrel', 183.2, 26, 0), ('barrel', 183.2, 26.9, 0), ('ammostack', 176, 35.2, 180), ('stool', 173.4, 33.4, 20), ('sandbags', 175.4, 29.4, 90))
row('quarters', 'bunk', (156.4, 159.4), (25.9,), 0); row('quarters', 'bunk', (166.4, 169-.6), (25.9,), 0); row('quarters', 'bunk', (156.6, 159.6, 162.6, 165.6, 168.4), (34.6,), 180)
put('quarters', ('table', 160, 30.2, 0), ('stool', 159, 31.3, 0), ('stool', 161.2, 29.2, 180), ('lockers', 152.7, 28, 90), ('lockers', 152.7, 30.4, 90), ('crate', 169, 30.6, 270), ('stove', 165, 30.2, 0))
put('opsroom', ('maptable', 144, 29.4, 0), ('radio', 138.6, 25.6, 0), ('shelf', 136.7, 29, 90), ('shelf', 151.3, 27, 270), ('lockers', 151.3, 30.6, 270), ('table', 149.4, 32.6, 180), ('stool', 141.4, 30.2, 30), ('stool', 146.6, 28.4, 200), ('crate', 137.2, 32.4, 100))
row('ordnance', 'gunrack', (151.3,), (13, 16, 19), 270); put('ordnance', ('ammostack', 138, 12, 90), ('ammostack', 137, 14.6, 90), ('ammostack', 143.4, 15.4, 0), ('ammostack', 146, 15.4, 0), ('shelf', 144.6, 11.3, 0), ('shelf', 147.4, 11.3, 0), ('crate', 142, 21, 10), ('crate', 150.6, 21, 200), ('table', 144.6, 18.6, 0), ('barrel', 137, 21.2, 0), ('barrel', 138, 21.3, 0))
put('killhouse', *[('screen', x, z, y) for x, z, y in ((155, 19.6, 90), (155, 17.4, 90), (156.2, 16.2, 0), (160, 19, 0), (161.2, 20.4, 90), (162, 14.4, 90), (162, 12.2, 90), (164, 17.6, 0), (166, 17.6, 0), (166.9, 15.2, 90), (158.4, 13.4, 0))], ('target', 153.6, 12, 45), ('target', 160.6, 11.6, 0), ('target', 170.8, 20.8, 215), ('target', 164.6, 20.8, 180), ('sandbags', 169.6, 13.6, 0), ('barrel', 159.4, 16.4, 0), ('crate', 153.2, 14.8, 90), ('shelf', 171.3, 17, 270))
put('brig', ('cage', 174.4, 13.4, 0), ('cage', 181.4, 13.4, 0), ('cage', 174.4, 18.4, 0), ('bed', 183, 19, 0), ('table', 178, 12, 0), ('lockers', 178, 11.1, 0), ('sandbags', 181.6, 16.9, 0))
put('range', ('cell', *CELL), ('target', 146, 4.2, 90), ('target', 147, 8.8, 90), ('target', 151, 6.6, 90), ('sandbags', 149.4, 5.4, 90), ('sandbags', 156, 7.4, 90), ('sandbags', 164.6, 5, 90), ('ammostack', 159.6, 4, 0), ('crate', 153.6, 9.6, 180), ('ammostack', 170.4, 4.1, 0)); row('range', 'counter', (173.6,), (5.2, 8.6), 90); put('range', ('ammostack', 182.6, 4.4, 270), ('shelf', 183.3, 8, 270), ('gunrack', 178, 3.7, 0), ('crate', 176, 9.8, 180), ('bench', 180, 10, 180))
# dive dock and the drowned post
put('dock', ('wetrack', 196.4, 101.9, 0), ('bench', 197.6, 119.4, 90), ('table', 200.4, 105, 270), ('crate', 201, 118, 260), ('barrel', 191.2, 122, 0), ('pump', 198.6, 121.6, 180), ('sandbags', 199.4, 114.6, 0), ('shelf', 201.3, 108, 270), ('lockers', 200.4, 101.8, 0), ('barrel', 200.8, 122, 0))
put('outpost', ('sandbags', 228, 146, 90), ('sandbags', 243, 146.6, 90), ('gunrack', 232, 149.3, 180), ('ammostack', 236, 149, 180), ('shelf', 240, 149.3, 180), ('lockers', 249.3, 144, 270), ('table', 232, 143, 0), ('crate', 223, 143.4, 40), ('barrel', 243.4, 143, 0), ('cage', 246, 145, 0), ('crate', 228.6, 143, 100), ('rubble', 241, 143.6, 0))
put('w7', ('rubble', 236.6, 164.2, 0)); put('w9', ('timber', 215, 155.4, 90), ('timber', 238, 155.4, 90)); put('w3', ('timber', 198, 146.4, 90)); put('w13', ('timber', 228, 137.4, 90))
# signs: (atlas number, area, x, height above the floor, z, yaw)
SIGNS = [(0, 'p1', 33, 2.5, 70.23, 0), (0, 'p1', 50, 2.5, 70.23, 0), (1, 'p2', 122, 2.5, 70.23, 0), (1, 'p2', 140, 2.5, 70.23, 0), (2, 'p3', 201, 2.5, 70.23, 0), (2, 'p3', 219, 2.5, 70.23, 0), (10, 'p1', 27, 2.5, 70.23, 0), (4, 'c1', 38.23, 1.9, 64, 90), (5, 'pumps', 129, 2.6, 42.23, 0), (5, 'commons', 26.23, 3.2, 40, 90), (6, 'c3', 27, 1.95, 13.77, 180), (7, 'commons', 45, 3.2, 28.23, 0), (8, 'c7', 150, 1.95, 56.23, 0), (9, 'c6', 119.03, 1.9, 42, 90), (11, 'r4', 181.73, 1.7, 91, 90), (3, 'pl', 179.6, 2.3, 85.77, 180), (3, 'pl', 173, 2.3, 85.77, 180), (15, 'pm', 97.6, 2.3, 85.77, 180), (15, 'pm', 89.6, 2.3, 85.77, 180), (12, 'canteen', 64, 2.6, 36.23, 0), (13, 'c13', 226, 1.95, 57.83, 0), (14, 'c15', 204, 1.95, 32.23, 0), (6, 'barracks', 18, 2.8, 36.23, 0), (7, 'chapel', 72, 4.4, 30.77, 180)]
# lamps: (area, x, z) hung from the ceiling
LAMPS = [('barracks', 12, 44), ('barracks', 20, 44), ('commons', 33, 34), ('commons', 47, 34), ('commons', 33, 46), ('commons', 47, 46), ('canteen', 60, 44), ('canteen', 68, 44), ('kitchen', 80, 46), ('wash', 22, 20), ('school', 54, 20), ('chapel', 72, 22),
         *[('home%d' % (i+1), 16+i*10, 7) for i in range(5)], ('turbine', 114, 27), ('turbine', 128, 27), ('workshop', 107, 49), ('workshop', 114, 49), ('pumps', 129, 50), ('power', 147, 50.5), ('storage', 111, 64), ('storage', 121, 64),
         ('security', 193, 49), ('security', 201, 49), ('medical', 217, 49), ('medical', 227, 49), ('armory', 195, 24), ('armory', 203, 24), ('maproom', 221, 24), ('farm', 19, 107), ('farm', 28, 107), ('mine', 48, 105), ('shrine', 72, 110),
         *[(p, x+d, 76) for p, x in (('p1', 40), ('p2', 130), ('p3', 210)) for d in (-9, 9)], ('car0', CARS['car0'], RAIL), ('pm', 90, 84.6), ('pm', 97.4, 84.6), ('pl', 173.4, 84.6), ('pl', 181, 84.6),
         ('pad', 102, 106), ('pad', 122, 106), ('pad', 102, 120), ('pad', 122, 120), ('airlock', 183, 96), ('laba', 210, 109), ('laba', 220, 115), ('labb', 235, 112), ('labb', 244, 112), ('decon', 256, 112), ('dock', 196, 106), ('dock', 196, 117),
         ('quarters', 157, 30), ('quarters', 165, 30), ('opsroom', 144, 29), ('ordnance', 144, 16), ('killhouse', 157, 16), ('killhouse', 167, 16), ('brig', 178, 16)]
START = [('barracks', 11, 41), ('barracks', 19, 41), ('barracks', 11, 47.4), ('barracks', 22.6, 47.4), ('barracks', 17.6, 47.4), ('barracks', 23.4, 41)]
QUEST_SPOTS = {   # where parts can turn up; one is picked at random: (furniture, area, nth of that kind in the area)
    'DFB_TurbineShaft': [('table', 'workshop', 0), ('shelf', 'storage', 0), ('minecart', 'mine', 0)],
    'DFB_TurbineBlades': [('mess', 'canteen', 1), ('mess', 'canteen', 4), ('altar', 'chapel', 0), ('table', 'farm', 0)],
    'DFB_IgnitionCoil': [('shelf', 'workshop', 1), ('shelf', 'turbine', 0), ('smalltable', 'home4', 0)],
    'DFB_CableSpool': [('shelf', 'storage', 3), ('table', 'power', 0), ('table', 'school', 0)],
    'DFB_RadioTube': [('desk', 'school', 0), ('altar', 'shrine', 0), ('table', 'security', 0)],
    'DFB_SteelPlate': [('table', 'workshop', 1), ('table', 'turbine', 0), ('shelf', 'storage', 1), ('table', 'pad', 0)],
    'DFB_SampleVial': [('shelf', 'medical', 0), ('shelf', 'medical', 2)],
}
# ---- intro copy: separate site, INTRO_SLOTS copies side by side along Z
INTRO_AREAS = {
    'i_ready': (0, 0, 10, 6, 3.0, HALL, 0), 'i_walk': (10, 0, 40, 4, 3.0, HALL, 0), 'i_check': (40, 0, 52, 11, 3.6, HALL, 0),
    'i_pen': (-6, 6, 17, 11, 3.0, HALL, 0), 'i_run': (17, 4, 40, 11, 3.0, HALL, 0),
}
for n in INTRO_AREAS: THEME[n] = 'mil'; FLOOR[n] = 0.0
INTRO_PORTALS = [('i_ready', 'i_walk', 10, 2, 'x', 1.6, 'door'), ('i_walk', 'i_check', 40, 2, 'x', 3.4, 'open'),
                 ('i_pen', 'i_run', 17, 8.5, 'x', 4.0, 'open'), ('i_run', 'i_check', 40, 8.5, 'x', 1.6, 'horde')]
INTRO_WINDOWS = [('i_walk', 'i_run', 4, 19.0, 37.0)]   # security glass along z=4, x range
INTRO_LAMPS = [('i_ready', 5, 3), ('i_walk', 15, 2), ('i_walk', 25, 2), ('i_walk', 35, 2), ('i_run', 21, 8), ('i_run', 29, 8), ('i_run', 36, 8), ('i_check', 46, 5.5)]
INTRO_BEACONS = [('i_walk', 20, 2), ('i_walk', 38, 2), ('i_run', 25, 8), ('i_run', 33, 8), ('i_check', 42, 9.5), ('i_check', 50, 2)]
INTRO_PROPS = [('bunk', 'i_ready', 1.4, 3.8, 0), ('gunrack', 'i_ready', 5, 5.5, 180), ('crate', 'i_ready', 8.4, 5, 200), ('lockers', 'i_ready', 2, .6, 0), ('crate', 'i_check', 50.6, 9.6, 220), ('table', 'i_check', 47, 1.1, 0), ('sandbags', 'i_check', 45, 7, 270), ('barrel', 'i_check', 51.2, 5, 0)]
# the touch screen in the power station: width, height, height above the floor, metres of screen per metre of bunker, and where the map starts on it
BOARD = (3.5, 1.75, .62, .0123, .14)
SLOTS = (2.88, 3.02, 3.16, 3.30)      # left edges of the line lamps
def on_board(x, z):
    """map -> screen, from the lower left corner as the viewer sees it"""
    return BOARD[0]/2+(x-126)*BOARD[3], BOARD[4]+(z-3)*BOARD[3]
def zone(r):
    """the rooms of one circuit as they are drawn on the screen"""
    o = [(n, a[:4]) for n, a in AREAS.items() if a[5] == r and n not in CARS and n not in WET and n not in LONELY]
    return o+[('tunnel', (-10, 80, 262, 86))] if r == TRAM else o
INTRO_SIGNS = [(11, 'i_ready', 6.5, 2.1, .23, 0), (2, 'i_check', 46, 2.4, 10.77, 180)]
INTRO_START = ('i_ready', 4.5, 1.8)
INTRO_SLOTS, INTRO_PITCH = 3, 24.0


def check():
    """layout sanity: openings lie on a shared wall, nothing overlaps, everything is reachable, furniture is inside and off the walking lines"""
    bad = []
    for A, PO, PR, ST in ((AREAS, PORTALS, PROPS, STATIONS), (INTRO_AREAS, INTRO_PORTALS, INTRO_PROPS, [])):
        E = 1e-6; adj = {n: set() for n in A}
        for a, b, x, z, ax, w, k in PO:
            adj[a].add(b); adj[b].add(a)
            if k != 'tram' and abs(floor_y(a, x, z)-floor_y(b, x, z)) > .02: bad.append(('step in the opening', a, b, floor_y(a, x, z), floor_y(b, x, z)))
            for n in (a, b):
                if n in CARS: continue
                r = A[n]
                on, lo, hi, c = ((abs(x-r[0]) < E or abs(x-r[2]) < E), r[1], r[3], z) if ax == 'x' else ((abs(z-r[1]) < E or abs(z-r[3]) < E), r[0], r[2], x)
                if not on or c-w/2 < lo+WALL-.01 or c+w/2 > hi-WALL+.01: bad.append(('opening off the wall', a, b, n))
        N = [n for n in A if n not in CARS]
        for i, a in enumerate(N):
            for b in N[i+1:]:
                p, q = A[a], A[b]
                if min(p[2], q[2])-max(p[0], q[0]) > E and min(p[3], q[3])-max(p[1], q[1]) > E: bad.append(('overlap', a, b))
        seen, st = set(), [next(iter(N))]
        while st:
            n = st.pop()
            if n not in seen: seen.add(n); st += adj[n]
        if A is AREAS:          # on foot: neither the mine nor the labs. With the tram: everything
            bad += [('no tram needed', n) for n in ('pm', 'mine', 'farm', 'shrine', 'pad', 'pl', 'r4', 'dock') if n in seen]
            st = list(STOPS)
            while st:
                n = st.pop()
                if n not in seen or n in STOPS: st += [q for q in adj[n] if q not in seen]; seen.add(n)
            seen.add('car0')
        bad += [('unreachable', n) for n in A if n not in seen]
        for k, a, x, z, *_ in list(PR)+[(s[0], s[1], s[2], s[3]) for s in ST]:
            r = A[a]
            if not (r[0]+.1 <= x <= r[2]-.1 and r[1]+.1 <= z <= r[3]-.1): bad.append(('outside its room', k, a, x, z))
    return bad


if __name__ == '__main__':
    print(check()); A = [a for n, a in AREAS.items() if n not in CARS]
    print(len(AREAS), 'areas', len(PORTALS), 'openings', len(PROPS), 'props; floor area', round(sum((a[2]-a[0])*(a[3]-a[1]) for a in A)), 'm2; x', min(a[0] for a in A), max(a[2] for a in A), 'z', min(a[1] for a in A), max(a[3] for a in A))
