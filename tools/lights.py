"""The lights: the light trailer, the road light, and the flood light, wall lantern, post lamp and path light that one carries. models.py calls it.
+x left, +y up, +z forward, the ground at y = 0. A light's glass is dark in its own model; lp_lit_*.mesh is laid over it while it shines.
Where each shines from and which way is in SHINE, and the same in src/net/lamps.cpp: test/lamps.cpp compares them."""
import math
import numpy as np
import goods, things, trailers
from goods import V, GALV, STEEL, DARK, BLACK, CONC, WHITE, PALE, YELLOW, WOOD
from kit import body, box, joint, ram
from meshkit import Part, write_mesh
from station import done, lift, solid
from towers import GALV2

ON, OFF, IRON, BRASS, BRONZE = (255, 238, 196), (96, 104, 108), (34, 36, 38), (150, 118, 62), (74, 62, 50)
STROKE, MZ, CROSS = 1.75, -.55, 2.86                                            # of each section of the mast; where it stands; its crossbar with the mast down
unit = lambda a: np.array(a, float) / np.linalg.norm(a)
aim = lambda out, down: unit((math.cos(math.radians(down)) * math.sin(math.radians(out)), -math.sin(math.radians(down)), math.cos(math.radians(down)) * math.cos(math.radians(out))))      # degrees to the left, degrees down
SHINE = dict(light_trailer=[((x, 3.03, -.28), aim(a, 30)) for x, a in ((.62, 50.27), (.21, 15.06), (-.21, -15.06), (-.62, -50.27))],
             road_light=[((1.72, 6.66, 0), unit((.1736, -.9848, 0)))], flood_light=[((0, 1.62, .11), aim(0, 20))], wall_lantern=[((0, -.02, .15), unit((0, -.9063, .4226)))],
             post_lamp=[((0, 2.03, 0), V(0, -1, 0))], path_light=[((0, .53, 0), V(0, -1, 0))])

def lamp(p, lit, at, to, w, h, deep=.07, col=DARK):
    """A flat lamp whose glass has its middle at `at` and looks along `to`."""
    z = unit(to); x = unit(np.cross((0, 1, 0), z)) if abs(z[1]) < .99 else V(1, 0, 0); y = np.cross(z, x); f = lambda a, b, c: V(*at) + x * a + y * b + z * c
    def slab(q, a, b, c0, c1, c, taper=1):
        L = [f(s * a * taper, t * b * taper, c0) for s, t in ((-1, -1), (1, -1), (1, 1), (-1, 1))]; R = [f(s * a, t * b, c1) for s, t in ((-1, -1), (1, -1), (1, 1), (-1, 1))]; q.convex([L, R] + [[L[i], L[(i + 1) % 4], R[(i + 1) % 4], R[i]] for i in range(4)], c)
    slab(p, w, h, -deep, -.004, col, .8); slab(p, w * .9, h * .88, -.004, 0, OFF); slab(lit, w * .9, h * .88, .0015, .004, ON)
    for k in range(4): e = (k - 1.5) * w * .35; p.tube(f(e, -h * .6, -deep - .01), f(e, h * .6, -deep - .01), .008, col, 5)      # its cooling ribs
    return f
def moved(q, T):
    """All of a part, by a rotation R and a shift."""
    R, t = T; q.tris = [(*(R @ np.array(a, float) + t for a in k[:3]), k[3], *[[R @ np.array(n, float) for n in m] for m in k[4:]]) for k in q.tris]; return q
def into(p, q): p.tris.extend(q.tris)

# ---------------------------------------------------------------- the trailer, on the base of the generator's
def trailer(out, mod):
    T = trailers.Trailer('lp_light_trailer', 'Light Trailer, 4 Lamps', 'Four lamps on a mast of 6.5 m with a generator of its own. Let the mast down before you tow it.'); TRK, FY = 1.72, .60; WR = trailers.WR; p = Part('body')
    for s in (1, -1):
        p.cbox((s * .46, FY, .10), (.05, .07, 1.10), DARK, .012, 2); p.cbox((s * TRK / 2, .90, 0), (.15, .020, .52), DARK, .01, 0); p.box((s * .62, .86, 0), (.10, .03, .05), DARK); p.tube((s * .44, FY, 1.15), (s * .05, FY, 2.5), .045, DARK, 10)
        for z in (-.50, .50): p.box((s * TRK / 2, .79, z), (.15, .11, .010), DARK)
        p.box((s * .46, FY, -1.012), (.045, .05, .010), (186, 32, 26)); p.box((s * .46, .485, 0), (.045, .06, .30), DARK); p.tube((s * .53, .60, 1.08), (s * .53, .63, 1.08), .045, STEEL, 12); p.tube((s * .53, .60, -.94), (s * .53, .63, -.94), .045, STEEL, 12)
    for z in (-.95, 0., 1.10): p.cbox((0, FY, z), (.42, .05, .045), DARK, .01, 0)
    p.box((0, .68, .10), (.50, .012, 1.05), DARK)
    Y, HZ, CZ = .692, .68, .42; p.cbox((0, Y + .40, CZ), (.46, .40, HZ), YELLOW, .05, 2)                                   # the little generator under its hood
    for s in (1, -1): [p.box((s * .465, Y + .22 + k * .08, CZ + .30), (.012, .018, .26), DARK) for k in range(6)]
    p.tube((-.25, Y + .78, CZ + .45), (-.25, Y + 1.0, CZ + .45), .035, STEEL, 10); p.tube((.22, Y + .79, CZ - .1), (.22, Y + .85, CZ - .1), .06, (186, 32, 26), 12)
    p.box((.465, Y + .50, CZ - .36), (.012, .18, .20), DARK); p.box((.480, Y + .60, CZ - .42), (.005, .05, .08), (120, 200, 150)); [p.tube((.476, Y + .48, CZ - .42 + .09 * k), (.492, Y + .48, CZ - .42 + .09 * k), .022, c, 10) for k, c in enumerate(((70, 190, 90), (186, 32, 26)))]
    T.point('start', (.492, Y + .50, CZ - .38), 'its start button: the generator and the four lamps together')
    p.box((0, 1.60, MZ), (.075, .98, .075), GALV); p.box((0, .70, MZ), (.16, .012, .16), DARK); [p.tube((s * .42, .70, MZ + .02), (s * .07, 1.75, MZ), .022, GALV2, 8) for s in (1, -1)]      # the mast's foot, and the winch on it
    p.cbox((.125, 1.15, MZ), (.05, .09, .08), DARK, .01, 0); p.tube((.17, 1.15, MZ), (.235, 1.15, MZ), .016, STEEL, 8); p.tube((.235, 1.15, MZ), (.235, 1.33, MZ - .02), .012, STEEL, 8); p.tube((.235, 1.33, MZ - .02), (.33, 1.33, MZ - .02), .017, BLACK, 10)
    T.point('winch', (.25, 1.25, MZ), 'the crank of its winch: mast up and down')
    a = Part('mast_a', (0, 1.6, MZ), 'body'); a.box((0, 1.68, MZ), (.058, 1.02, .058), STEEL)
    b = Part('mast_b', (0, 1.6, MZ), 'mast_a'); b.box((0, 1.76, MZ), (.042, 1.04, .042), GALV); b.cbox((0, CROSS, MZ), (.80, .04, .04), DARK, .01, 0); lit = Part('body')
    for at, to in SHINE['light_trailer']:
        f = lamp(b, lit, at, to, .17, .13); x = at[0]; c = f(0, 0, -.085); b.tube((x, CROSS + .03, MZ), (x, CROSS + .17, MZ + .02), .018, DARK, 8); b.tube((x, CROSS + .17, MZ + .02), c, .018, DARK, 8)
    write_mesh(f'{mod}/lp_lit_trailer.mesh', [lit])
    T.points.update({'shine_%d' % i: ('mast_b', V(*at), 'a lamp shines from here') for i, (at, _) in enumerate(SHINE['light_trailer'], 1)}); T.info.update(mast_stroke=STROKE)
    p.tube((-TRK / 2 + .05, WR, 0), (TRK / 2 - .05, WR, 0), .045, BLACK, 12); p.cbox((0, .58, 2.80), (.05, .05, .60), DARK, .01, 2); p.tube((-.025, .56, 3.40), (.025, .56, 3.40), .075, STEEL, 16); j = trailers.jack(p, 2.72)
    sh = [box((.46, .40, HZ), (0, Y + .40, CZ)), box((.075, .98, .075), (0, 1.60, MZ))] + [box((.05, .07, 1.10), (s * .46, FY, .10)) for s in (1, -1)] + [box((.42, .05, .045), (0, FY, z)) for z in (-.95, 1.10)] + [box((.055, .055, .90), (0, .60, 2.45))] + [box((.15, .02, .52), (s * TRK / 2, .90, 0)) for s in (1, -1)]
    M = body('mast_a', 40, [box((.055, 1.02, .055), (0, 1.68, MZ))], (0, 1.6, MZ)) + body('mast_b', 65, [box((.04, 1.04, .04), (0, 1.76, MZ)), box((.80, .12, .14), (0, CROSS + .14, MZ + .14))], (0, 1.6, MZ))
    for n, up in (('mast_a', 'frame'), ('mast_b', 'mast_a')): M += joint(n, 'slider', up, n, (0, 1.6, MZ), (0, 1, 0), 0, STROKE) + ram(n, .22, 12000, deg=False)
    return trailers.finish(out, T, [p, j, a, b, trailers.tyre('wheel_r', -TRK / 2), trailers.tyre('wheel_l', TRK / 2)], ('wheel_r', 'wheel_l'), 1150, (0, .88, .16), 850, sh, 3.40, 2.72, TRK, (('axle', 0),), 360, 2600, ((.53, .64, 1.08), (.53, .64, -.94)), '[0.96, 0.77, 0.16]', M)

# ---------------------------------------------------------------- the road light: the road runs along z, its arm goes out to +x
def road(out, mod):
    T = things.Thing('lp_road_light', 'Road Light with Its Own Pole, 7 m', 'Stands on its own concrete foot. A service cable brings the power, and another takes it on to the next one.'); p, lit, sh = Part('body'), Part('body'), []; H = 6.55
    solid(p, sh, (0, .15, 0), (.55, .15, .55), CONC, .03, 0); p.box((0, .312, 0), (.20, .012, .20), GALV2); [p.tube((x, .32, z), (x, .36, z), .018, STEEL, 6) for x in (-.15, .15) for z in (-.15, .15)]
    p.tube((0, .32, 0), (0, H, 0), .095, BRONZE, 16, .055); sh.append((V(.08, 3.1, .08), V(0, 3.42, 0))); p.tube((0, H, 0), (0, H + .05, 0), .062, DARK, 12)
    for y, r in ((H - .12, .030), (H - .62, .022)): p.tube((0, y, 0), (1.40, H + .24 if r > .025 else H + .10, 0) if r > .025 else (.95, H + .05, 0), r, BRONZE, 10)      # a straight arm with a stay under it, not the bent one of a light that hangs on a wood pole
    sh.append((V(.72, .10, .06), V(.75, H + .08, 0)))
    at, to = SHINE['road_light'][0]; z = unit(to); x = V(0, 0, 1); y = np.cross(z, x); f = lambda a, b, c: V(*at) + x * a + y * b + z * c      # the head, long along the arm
    def slab(q, a, b, c0, c1, c, k=1): L = [f(s * a * k, t * b * k, c0) for s, t in ((-1, -1), (1, -1), (1, 1), (-1, 1))]; R = [f(s * a, t * b, c1) for s, t in ((-1, -1), (1, -1), (1, 1), (-1, 1))]; q.convex([L, R] + [[L[i], L[(i + 1) % 4], R[(i + 1) % 4], R[i]] for i in range(4)], c)
    slab(p, .14, .36, -.10, -.004, BRONZE, .92); slab(p, .115, .27, -.004, 0, OFF); slab(lit, .115, .27, .0015, .004, ON); write_mesh(f'{mod}/lp_lit_road.mesh', [lit])
    p.tube((0, 5.82, 0), (0, 5.98, 0), .085, DARK, 14); T.point('service', (0, 5.90, 0), 'its service cables are tied here, all of them')
    p.box((-.088, .95, 0), (.012, .13, .055), GALV2); p.box((-.101, .98, 0), (.003, .03, .025), YELLOW); T.point('meter', (-.105, .95, 0), 'its hand hole, with the switch')
    T.point('shine_1', at, 'it shines from here'); p.tube((-.085, 1.90, 0), (-.13, 1.90, 0), .016, STEEL, 8); E = lift(p, T, (-.17, 1.90, 0), .07)      # low, where one reaches it from the ground: its weight is all in its foot
    return done(out, T, p, 980, (.05, .70, 0), (.55, 2.0, .55), sh, E)

# ---------------------------------------------------------------- those one carries. Each stands on its foot at 0; the lantern has the middle of its back at 0, on the wall
def flood(p, lit):
    at, to = SHINE['flood_light'][0]; top = V(0, 1.42, 0); f = lamp(p, lit, at, to, .19, .14, .08, YELLOW)
    p.tube((0, .55, 0), top, .022, STEEL, 10); p.tube((0, .50, 0), (0, .62, 0), .036, DARK, 12); p.tube((0, .95, 0), (0, 1.03, 0), .032, DARK, 12); p.tube((0, 1.40, 0), (0, 1.46, 0), .030, DARK, 12)
    for k in range(3): a = math.radians(90 + 120 * k); foot = V(.44 * math.cos(a), .016, .44 * math.sin(a)); p.tube((0, 1.0, 0), foot, .014, DARK, 8); p.tube((0, .56, 0), V(0, 1.0, 0) + (foot - V(0, 1.0, 0)) * .55, .010, DARK, 6); p.tube(foot - V(0, .016, 0), foot + V(0, .016, 0), .024, BLACK, 8)
    for s in (1, -1): p.tube((s * .215, 1.46, 0), f(s * .215, 0, -.03), .011, DARK, 6); p.tube(f(s * .215, 0, -.03), f(s * .18, 0, -.03), .013, DARK, 6)
    p.tube((-.215, 1.46, 0), (.215, 1.46, 0), .011, DARK, 6)
def flood_folded(p):
    """Its legs laid along its stand, 1 m long along x, 0 in its middle."""
    q, lit = Part('body'), Part('body'); lamp(q, lit, (-.32, 0, .085), (0, 0, 1), .19, .145, .08, YELLOW); into(p, q); p.tube((-.16, .0, -.05), (.50, .0, -.05), .022, STEEL, 10)
    for k in range(3): y, z = ((.045, -.05), (-.045, -.05), (0, -.10))[k]; p.tube((-.10, y, z), (.50, y, z), .014, DARK, 8); p.tube((.485, y, z), (.52, y, z), .024, BLACK, 8)
    p.box((-.15, 0, -.03), (.035, .05, .035), DARK)                            # it holds the lamp on the stand
    for x in (-.10, .20): p.box((x, 0, -.055), (.02, .075, .075), DARK)
def lantern(p, lit):
    p.cbox((0, .02, .010), (.055, .15, .010), IRON, .02, 2); p.tube((0, .12, .02), (0, .155, .10), .010, IRON, 8); p.tube((0, .155, .10), (0, .15, .15), .010, IRON, 8); shade(p, lit, V(0, -.02, .15), .075, .085)
    p.tube((0, -.07, .02), (0, -.09, .06), .008, IRON, 6)
def shade(p, lit, c, r, h):
    """A lantern of four panes with a roof, its light in the middle at c."""
    ring = lambda y, k: [c + V(sx * k, y, sz * k) for sx, sz in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
    def taper(q, y0, k0, y1, k1, col): A, B = ring(y0, k0), ring(y1, k1); q.convex([A, B] + [[A[i], A[(i + 1) % 4], B[(i + 1) % 4], B[i]] for i in range(4)], col)
    taper(p, -h, r * .70, h, r, OFF); taper(lit, -h + .002, r * .70 + .0025, h - .002, r + .0025, ON)
    for sx, sz in ((-1, -1), (1, -1), (1, 1), (-1, 1)): p.tube(c + V(sx * r * .72, -h, sz * r * .72), c + V(sx * r * 1.03, h, sz * r * 1.03), .0075, IRON, 6)
    taper(p, -h - .016, r * .60, -h, r * .82, IRON); taper(p, h, r * 1.28, h + .012, r * 1.28, IRON); taper(p, h + .012, r * 1.18, h + .07, r * .25, IRON); p.tube(c + V(0, h + .06, 0), c + V(0, h + .10, 0), .012, BRASS, 8)
def post_lamp(p, lit):
    p.cbox((0, .012, 0), (.10, .012, .10), IRON, .01, 1); p.tube((0, .02, 0), (0, .16, 0), .060, IRON, 14, .048); p.tube((0, .16, 0), (0, 1.86, 0), .038, IRON, 14); p.tube((0, .95, 0), (0, .985, 0), .050, IRON, 14); p.tube((0, 1.84, 0), (0, 1.90, 0), .040, IRON, 14, .065)
    p.box((.040, 1.10, 0), (.008, .035, .022), DARK); shade(p, lit, V(0, 2.03, 0), .100, .100)
def path_light(p, lit):
    p.tube((0, 0, 0), (0, .46, 0), .018, IRON, 10); p.tube((0, 0, 0), (0, .02, 0), .05, IRON, 12); p.tube((0, .46, 0), (0, .475, 0), .030, IRON, 12); p.tube((0, .475, 0), (0, .565, 0), .034, OFF, 14); lit.tube((0, .478, 0), (0, .562, 0), .0365, ON, 14)
    p.tube((0, .565, 0), (0, .575, 0), .112, IRON, 20); p.tube((0, .575, 0), (0, .615, 0), .112, IRON, 20, .03); p.tube((0, .5735, 0), (0, .5765, 0), .1125, BRASS, 20)
HALF = dict(flood=(.5203, .1553, .1403), lantern=(.1153, .1953, .1403), post=(1.1053, .1103, .1103), path=(.1153, .3153, .1153))      # as src/goods.cpp has them
def carried(name):
    """As one carries it: 0 is the middle of its box."""
    q, lit = Part('body'), Part('body'); I = np.eye(3)
    if name == 'flood': flood_folded(q); return q
    if name == 'post': post_lamp(q, lit); return moved(q, (np.array([[0, 1, 0], [-1, 0, 0], [0, 0, 1.]]), V(-1.10, 0, 0)))
    if name == 'lantern': lantern(q, lit); return moved(q, (I, V(0, 0, -.125)))
    path_light(q, lit); return moved(q, (I, V(0, -.3075, 0)))

def crate(out, item, title, about, name, half, kg, spots, each, what):
    p = Part('body'); T = things.Thing(item, title, about); y = things.pallet(p, *half); H = V(*HALF[name]); turned = np.array([[0, 0, 1], [0, 1, 0], [-1, 0, 0.]]); hold = []
    for i, (x, z, lay, up) in enumerate(spots, 1):
        at = V(x, y + H[1] + .006 + up, z); into(p, moved(carried(name), (turned if lay else np.eye(3), at))); T.point('piece_%d' % i, (x, y + up, z), 'middle of %s, at its foot' % what); hold.append((V(H[2], H[1], H[0]) if lay else H, at))
    top = max(a[1] + b[1] for b, a in hold); p.box((0, top + .012, 0), (half[0] * .7, .012, .05), WOOD); E = V(0, top + .06, 0); goods.eye(p, E, .05)
    for s in (1, -1): p.box((s * half[0] * .7, (y + top) / 2, 0), (.012, (top - y) / 2, .03), WOOD)
    T.info.update(count=each); return things.write(out, T, p, kg, (0, y + .4 * (top - y), 0), (half[0], .5 * top, half[1]), [(V(half[0], .052, half[1]), V(0, .052, 0))] + hold, [('lifting eye', 'left', E)])
def make(out, mod):
    for n, f in (('flood', flood), ('lantern', lantern), ('post', post_lamp), ('path', path_light)):
        p, lit = Part('body'), Part('body'); f(p, lit); write_mesh(f'{mod}/lp_lamp_{n}.mesh', [p]); write_mesh(f'{mod}/lp_lit_{n}.mesh', [lit]); write_mesh(f'{mod}/lp_lamp_{n}_carried.mesh', [carried(n)])
    return [trailer(out, mod), road(out, mod),
            crate(out, 'lp_flood_lights', 'Flood Lights, 2 on Stands', 'For a job site. Each plugs in to a generator, a power hookup or an outlet within 15 m.', 'flood', (.56, .36), 52, [(0, .165, False, 0), (0, -.165, False, 0)], 2, 'a flood light, folded'),
            crate(out, 'lp_wall_lanterns', 'Wall Lanterns, 2', 'For the outside wall of a building, beside the door.', 'lantern', (.34, .24), 22, [(.14, 0, False, 0), (-.14, 0, False, 0)], 2, 'a wall lantern'),
            crate(out, 'lp_post_lamps', 'Post Lamps, 2', 'For a driveway or a yard, 2.2 m high.', 'post', (1.12, .30), 68, [(0, .13, False, 0), (0, -.13, False, 0)], 2, 'a post lamp, lying'),
            crate(out, 'lp_path_lights', 'Path Lights, 4', 'Low lights for along a path. Each takes its power on to the next one.', 'path', (.32, .32), 30, [(.14, .14, False, 0), (-.14, .14, False, 0), (.14, -.14, False, 0), (-.14, -.14, False, 0)], 4, 'a path light')]
def figures():
    row = lambda a: '[' + ', '.join('%.5g' % (round(float(x), 5) + 0) for x in a) + ']'
    return '\n[lights]                      # where each shines from and which way, one after the other. src/net/lamps.cpp has the same\n' + ''.join('%s = [%s]\n' % (n, ', '.join(row(a) for pair in v for a in pair)) for n, v in SHINE.items())
