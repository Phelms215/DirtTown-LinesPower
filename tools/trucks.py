"""The four trucks: the light bucket truck, the two crane trucks and the cherry picker. None has a script: the mod's own code reads
their levers and drives their rams by name. Names mean the same on every truck. models.py calls it.

Zero of every joint is the truck stowed for driving. Hinges that raise something forward or back all turn about x, so a bucket is
level when `level` makes up for what the booms do: `level_from` in figures.toml has the signs."""
import math, tomllib
from meshkit import Part, write_mesh
from kit import *
import heavy
V = lambda *a: np.array(a, float)
PAD = (.36, .03, .42)                                                           # half a foot: small ones sink into plain dirt under such a truck
LX, LY, LEAN, STROKE = 1.28, .47, .35, .88                                       # a foot's place stowed, how far a leg leans out, how far it goes down
LDIR = (LEAN, -math.sqrt(1 - LEAN ** 2))
UP, IN = (0, 1, 0), (1, 0, 0)

class Truck:
    """Gathers the parts, the item's text and the figures of one truck."""
    def __init__(self, item, title):
        self.item, self.title, self.parts, self.M, self.rams, self.keys = item, title, [], '', '', ''
        self.points, self.info, self.eyes, self.boom, self.guard = {}, {}, [], None, {}
    def part(self, *a, **k): p = Part(*a, **k); self.parts.append(p); return p
    def point(self, name, body, at, note): self.points[name] = (body, V(*at), note)
    def joint(self, name, kind, parent, child, at, axis, lo=None, hi=None, rate=None, force=0, inertia=None):
        self.M += joint(name, kind, parent, child, at, axis, lo, hi)
        if rate: self.rams += ram(name, rate, force, inertia, kind == 'hinge')
    def key(self, *a, **k): self.keys += control(*a, **k)
    def legs(self, places, mass, force, side_z=()):
        for n, (s, z) in places.items():
            foot = V(s * LX, LY, z); up = -V(s * LDIR[0], LDIR[1], 0); p = self.part('leg_' + n, foot, 'body')
            p.tube(foot + (0, .06, 0), foot + up * 1.02, .075, STEEL, 14); p.cbox(foot + (0, .03, 0), PAD, YELLOW, .01, 1); p.cbox(foot + (0, .09, 0), (.10, .05, .10), DARK, .02, 1)
            self.M += body('leg_' + n, mass, [box(PAD, (s * LX, LY + .03, z)), box((.07, .38, .07), (s * (LX - .15), LY + .52, z))], foot, 'bears = true\n')
            self.joint('leg_' + n, 'slider', 'chassis', 'leg_' + n, foot, (s * LDIR[0], LDIR[1], 0), 0, STROKE, .30, force)
        self.info['leg_stroke_to_ground'] = LY / -LDIR[1]
    def finish(self, out, rear, wheels, axles, rows, big):
        speck = lambda name, at, parent: self.part(name, at, parent).box(at, (.00001,) * 3, BLACK)
        O = np.array(CAB); speck('cab_seat', O - (0, .52, 0), 'body'); speck('cab_wheel', O + (0, .687, .332), 'body')
        for k, e in (('axis', (0, -.045, .107)), ('grip_l', (.177, .097, .041)), ('grip_r', (-.177, .097, .041))): speck('cab_wheel_' + k, O + (0, .687, .332) + np.array(e), 'cab_wheel')
        write_mesh(f'{out}/{self.item}.mesh', self.parts)
        eyes = [('chassis', 'front', (x, 1.0, 5.24), IN, '') for x in (.55, -.55)] + [('chassis', 'rear', (x, .80, rear - .22), IN, '') for x in (.55, -.55)] + self.eyes
        M = self.M + self.rams + running(rows, axles, big) + DRIVING + self.keys + hitch(rear - .26 if big else rear - .37)
        M += ''.join('[[recovery]]\nbody = "%s"\nside = "%s"\nat = %s\nthrough = %s\n%s\n' % (b, s, vec(at), vec(t), 'drawn = false\nname = "%s"\n' % n if n else '') for b, s, at, t, n in eyes)
        for kind, x, y, z, aim in [('', 1.22, 1.52, 4.98, '[0.0, -0.12, 1.0]'), ('tail', 1.36, 1.12, rear - .07, '[0.0, -0.15, -1.0]'), ('backup', 1.16, 1.12, rear - .07, '[0.0, -0.3, -1.0]')]:
            for s in (1, -1): M += '[[lamp]]\n%spart = "body"\nat = %s\naim = %s\n\n' % ('kind = "%s"\n' % kind if kind else '', vec((s * x, y, z)), aim)
        eye = (CAB[0], CAB[1] + 1.016, CAB[2])
        text = HEAD.replace('@', self.item) % self.title + M + VOICES + SEAT_ROW % ('chassis', vec(eye)) + DRIVER + '[[passenger_seat]]\nbody = "chassis"\nat = %s\n\n' % vec((-CAB[0], eye[1] - .72, CAB[2]))
        save(out, self.item, text, wheels, '[[pinned_ram]]\nbarrel = "lift_barrel"\nrod = "lift_rod"\nframe = 1\nup = "x"\n')

def save(out, item, text, wheels, extra=''):
    D = tomllib.loads(text)                                                     # it must read, and stay within what the game allows
    for q in D['body']: assert len(q['shape']) <= 60 and 5 <= q['mass'] <= 100000, (item, q['name'])
    assert len(D.get('control', [])) <= 32 and len(D.get('joint', [])) <= 32 and 'scripts' not in D, item
    for r in D.get('ram', []): assert .001 <= r.get('rate', 1) <= 10 and r['pump'] == 'hand', (item, r)
    names = [r['name'] for r in D.get('joint', [])]; assert len(set(names)) == len(names), item
    used = [k.strip() for c in D.get('control', []) for k in c['key'].split(' / ')]; assert len(set(used)) == len(used), (item, used)
    assert not set(used) & {'F', 'E', 'R', 'U', 'G', 'T', 'Tab', 'F1', 'F2', 'F3', 'F6', 'M', 'Home', 'F7'}, item                  # the game's own and other mods'
    open(f'{out}/{item}.toml', 'w').write(text)
    open(f'{out}/{item}_rig.toml', 'w').write(''.join('[[road_wheel]]\npart = "%s"\nwheel = %d\n\n' % (n, i) for i, n in enumerate(wheels)) + extra)

def tool_hook(k, at, out):
    """A steel hook on the wall of a bucket. at: on the wall, out: away from it. Gives where a tool's loop hangs."""
    a, w = V(*at), V(*out); k.box(a + .006 * w, (.006 + .022 * abs(w[2]), .038, .006 + .022 * abs(w[0])), DARK)
    k.tube(a, a + .075 * w, .009, STEEL, 8); k.tube(a + .070 * w, a + .085 * w + (0, .045, 0), .009, STEEL, 8); return a + .045 * w + (0, .009, 0)

def bucket(T, k, mid, hx, hz, floor, rim, hooks, levers):
    """An open bucket for one or two people, outside 2 hx by 2 hz. What is solid is thicker than it looks, outward, so that nobody's
    feet or shoulders go through. Gives its boxes."""
    x, z = mid; ym, h = (floor + rim) / 2, (rim - floor) / 2; w = .015
    k.box((x, floor - .02, z), (hx, .02, hz), GLASSFIB); k.box((x, floor + .003, z), (hx - .05, .003, hz - .05), DARK)
    for s in (1, -1):
        k.box((x + s * (hx - w), ym, z), (w, h, hz), WHITE); k.box((x, ym, z + s * (hz - w)), (hx, h, w), WHITE)
        k.cbox((x + s * hx, rim, z), (.036, .03, hz + .036), ORANGE, .012, 2); k.cbox((x, rim, z + s * hz), (hx + .036, .03, .036), ORANGE, .012, 0)
        k.box((x + s * (hx + .003), ym - .02, z), (.003, .05, hz), ORANGE); k.box((x, ym - .02, z + s * (hz + .003)), (hx, .05, .003), ORANGE)
        for e in (1, -1): k.box((x + s * (hx - .10), floor - .06, z + e * (hz - .10)), (.05, .02, .05), BLACK)
    lx, lz, ax = levers                                                         # the levers' box, on the rim
    k.cbox((lx, rim + .07, lz), (.15 if ax == 0 else .06, .07, .06 if ax == 0 else .15), DARK, .02, ax)
    for i in range(4):
        d = -.09 + i * .06; q = V(lx + (d if ax == 0 else 0), rim + .14, lz + (d if ax else 0)); k.tube(q, q + (0, .08, 0), .009, STEEL, 8); k.tube(q + (0, .07, 0), q + (0, .11, 0), .017, RED if i == 0 else BLACK, 8)
    T.point('bucket_floor', 'basket', (x, floor + .006, z), 'middle of the bucket\'s floor, where one stands')
    T.point('bucket_levers', 'basket', (lx, rim + .20, lz), 'the levers on the rim')
    for i, (at, out) in enumerate(hooks, 1): T.point('tool_hook_%d' % i, 'basket', tool_hook(k, at, out), 'a tool hangs here, its back to the wall'); T.info.setdefault('tool_hook_out', []).append(list(map(float, out)))
    T.info['bucket_inside'] = [2 * (hx - .04), rim - floor, 2 * (hz - .04)]
    t = .06; b = [box((hx + 2 * t - .04, .05, hz + 2 * t - .04), (x, floor - .045, z))]
    b += [box((t, h, hz + 2 * t - .04), (x + s * (hx - .04 + t), ym, z)) for s in (1, -1)] + [box((hx + 2 * t - .04, h, t), (x, ym, z + s * (hz - .04 + t))) for s in (1, -1)]
    return b

# ---------------------------------------------------------------- the light bucket truck: Lineworks' own, two booms
def light(out):
    AX_R, TRF, TRR = -3.05, 2.60, 2.36; TUR, PIV, ELB = V(0, 1.80, -.70), V(0, 3.15, -.70), V(0, 3.15, -5.40)
    UX, TIP_Z = .50, -.60; LEV = V(.84, 3.15, TIP_Z); BX, HX, HZ, FLOOR, RIM = 1.37, .47, .62, 2.17, 3.22
    LEG = {'fl': (1, .70), 'fr': (-1, .70), 'rl': (1, -4.75), 'rr': (-1, -4.75)}
    T = Truck('lp_bucket_truck', 'Bucket Truck, 14 m'); b = T.part('body')
    for s in (1, -1):
        b.box((s * .45, 1.02, -.35), (.06, .15, 5.15), BLACK); b.tube((s * 1.12, .82, .95), (s * 1.12, .82, 1.75), .27, STEEL, 24)                  # frame rails, fuel tanks
        for z in (1.15, 1.55): b.box((s * 1.12, .82, z), (.275, .275, .02), DARK)
        b.cbox((s * 1.22, .62, 2.25), (.22, .03, .32), DARK, .02, 2); b.cbox((s * 1.27, 1.02, 2.25), (.17, .03, .32), DARK, .02, 2)               # steps
        for z, h, y, hh in ((-1.05, 1.02, 1.42, .53), (-4.83, .72, 1.42, .53), (-3.09, 1.02, 1.72, .23)): b.cbox((s * 1.36, y, z), (.24, hh, h), WHITE, .035, 2)      # side lockers, split round the rear wheels
        for z, h, y, hh in ((-1.55, .47, 1.42, .47), (-.55, .47, 1.42, .47), (-3.59, .47, 1.72, .17), (-2.59, .47, 1.72, .17), (-4.83, .66, 1.42, .47)):
            b.box((s * 1.602, y, z), (.008, hh, h), OFFWHITE); b.box((s * 1.612, y + hh * .55, z), (.012, .035, .09), BLACK)
        for z, h in ((-1.05, 1.0), (-4.83, .70)): b.box((s * 1.605, .96, z), (.008, .035, h), ORANGE); b.box((s * 1.604, 1.88, z), (.007, .028, h), BLUE)
        b.box((s * 1.18, 1.05, AX_R - .80), (.38, .32, .015), BLACK)                                                                              # mud flaps
        for z in (.70, -4.75): b.cbox((s * 1.10, 1.05, z), (.15, .42, .13), DARK, .03, 1); b.cbox((s * .82, 1.02, z), (.36, .10, .11), DARK, .02, 0)     # leg sleeves
        b.box((s * 1.36, 1.12, -5.565), (.09, .13, .02), RED); b.box((s * 1.16, 1.12, -5.565), (.07, .13, .02), LAMP); b.box((s * .29, 2.90, -4.95), (.025, .08, .13), DARK)
        for x in (.45, .60): b.tube((s * x, 1.08, 5.22), (s * x, 1.08, 5.27), .06, LAMP, 16)
        for z in (-5.40, -3.75): b.tube((s * 1.45, 1.94, z), (s * 1.45, 2.32, z), .022, CHROME, 10)                                               # handrails
        b.tube((s * 1.45, 2.32, -5.42), (s * 1.45, 2.32, -3.73), .022, CHROME, 10); b.tube((s * 1.42, 2.0, 1.50), (s * 1.42, 3.0, 1.50), .02, CHROME, 10)
        b.box((s * 1.405, 2.40, 2.33), (.006, .04, .76), BLUE); b.tube((s * .98, 2.0, 4.93), (s * .98, 2.0, 4.99), .03, CHROME, 12)
    b.tube((-1.1, HUB, AX_F), (1.1, HUB, AX_F), .09, BLACK, 14); b.tube((-1.0, HUB, AX_R), (1.0, HUB, AX_R), .12, BLACK, 14); b.tube((0, HUB, AX_R - .24), (0, HUB, AX_R + .24), .24, BLACK, 18)
    b.tube((0, .85, 2.4), (0, .66, AX_R), .055, DARK, 12); b.box((0, 1.40, -2.70), (1.12, .04, 2.83), DARK)
    for i in range(12): b.box((0, 1.445, -5.2 + i * .33), (1.10, .006, .02), BLACK)
    b.cbox((0, 1.22, -5.50), (1.60, .24, .06), WHITE, .02, 0); b.cbox((0, .80, -5.62), (1.50, .10, .12), YELLOW, .02, 0)
    for i in range(-6, 7, 2): b.box((i * .22, .80, -5.744), (.11, .095, .005), BLACK)
    b.cbox((0, 1.58, -.70), (.58, .15, .58), DARK, .06, 1); b.tube((0, 1.70, -.70), (0, 1.80, -.70), .54, STEEL, 32)
    b.cbox((0, 2.10, -4.95), (.08, .68, .08), DARK, .02, 1); b.box((0, 2.80, -4.95), (.32, .04, .13), DARK)                                       # boom rest
    for z in (-4.20, -4.62): b.box((-.70, 1.46, z), (.18, .018, .18), ORANGE); b.tube((-.70, 1.48, z), (-.70, 2.12, z), .14, ORANGE, 16, .035); b.tube((-.70, 1.72, z), (-.70, 1.86, z), .106, LAMP, 16, .083)     # cones
    cab(b); b.cbox((0, 1.70, 5.012), (.70, .035, .012), CHROME, .01, 0); b.cbox((0, 2.08, 4.985), (.70, .03, .03), CHROME, .01, 0); pintle(b, -5.90)
    REEL = V(-.62, 1.96, -2.90)                                                 # a stand for one reel of wire: the mod draws the reel
    for z in (-2.45, -3.35): b.prism([(z - .16, 1.44), (z + .16, 1.44), (z + .04, 2.02), (z - .04, 2.02)], REEL[0] - .05, REEL[0] + .05, DARK)
    b.tube((REEL[0], REEL[1], -3.42), (REEL[0], REEL[1], -2.38), .03, STEEL, 12); T.point('reel_stand', 'chassis', REEL, 'middle of the reel on its stand, its shaft along z')
    wheel(T.part, 'wheel_fr', -TRF / 2, AX_F, False); wheel(T.part, 'wheel_fl', TRF / 2, AX_F, False); wheel(T.part, 'wheel_rr', -TRR / 2, AX_R, True); wheel(T.part, 'wheel_rl', TRR / 2, AX_R, True)
    T.M = body('chassis', 12500, [box((.52, .20, 5.15), (0, 1.02, -.35)), box((1.36, 1.05, .80), (0, 2.42, 2.36)), box((1.00, .55, .92), (0, 1.85, 4.05)), box((1.58, .19, .13), (0, 1.08, 5.10)),
        *[box((.24, .53, h), (s * 1.36, 1.42, z)) for s in (1, -1) for z, h in ((-1.05, 1.02), (-4.83, .72))], *[box((.24, .23, 1.02), (s * 1.36, 1.72, -3.09)) for s in (1, -1)],
        box((1.12, .05, 2.83), (0, 1.39, -2.70)), box((1.58, .26, .12), (0, 1.12, -5.54))],
        extra='center_of_mass = [0.0, 1.05, -0.10]\ninertia_box = [1.45, 0.95, 4.70]\ndamping = { linear = 0.0, angular = 0.2 }\nhull = true\ngrains = true\n' + FIRM)
    T.legs(LEG, 140, 320000)
    t = T.part('turret', TUR, 'body'); t.tube((0, 1.80, -.70), (0, 1.90, -.70), .50, WHITE, 32)
    for s in (1, -1): t.prism([(-1.15, 1.90), (-.24, 1.90), (-.48, 3.36), (-.92, 3.36)], s * .27 - .035, s * .27 + .035, WHITE)
    t.cbox((0, 2.20, -.40), (.23, .28, .09), DARK, .03, 0); t.tube((-.34, 3.15, -.70), (.34, 3.15, -.70), .08, STEEL, 18); t.tube((-.30, 2.10, -1.00), (.30, 2.10, -1.00), .05, STEEL, 14)
    l = T.part('lower', PIV, 'turret')
    l.cbox((0, 3.15, -1.80), (.18, .21, 1.22), WHITE, .04, 2); l.cbox((0, 3.15, -3.55), (.15, .18, .55), GLASSFIB, .04, 2); l.cbox((0, 3.15, -4.70), (.18, .21, .62), WHITE, .04, 2)
    l.box((0, 2.86, -2.80), (.06, .10, .12), DARK); [l.box((s * .183, 3.15, -1.80), (.004, .05, 1.0), ORANGE) for s in (1, -1)]
    l.tube((-.24, 3.15, -5.40), (.30, 3.15, -5.40), .25, DARK, 28); l.tube((-.19, 3.15, -.70), (.19, 3.15, -.70), .20, DARK, 24)
    u = T.part('upper', ELB, 'lower')
    u.tube((.32, 3.15, -5.40), (.66, 3.15, -5.40), .24, DARK, 28); u.cbox((UX, 3.15, -4.35), (.14, .165, .95), WHITE, .035, 2); u.cbox((UX, 3.15, -2.25), (.125, .15, 1.18), GLASSFIB, .035, 2); u.cbox((UX, 3.15, -1.03), (.15, .175, .07), ORANGE, .03, 2)
    e = T.part('tip', (UX, 3.15, TIP_Z), 'upper')
    e.cbox((UX, 3.15, -2.40), (.095, .12, 1.75), GLASSFIB, .025, 2); e.cbox((UX, 3.15, -.70), (.13, .155, .13), DARK, .03, 2); e.tube((UX, 3.15, TIP_Z), (.855, 3.15, TIP_Z), .07, STEEL, 16)
    pistons(T, V(0, 2.10, -1.00), V(0, 2.78, -2.80), .10, .055)
    k = T.part('basket', LEV, 'tip'); k.cbox((.873, 3.0, TIP_Z), (.027, .18, .15), DARK, .01, 0)
    hooks = [((BX + d, RIM - .13, TIP_Z + s * (HZ + .004)), (0, 0, s)) for s in (1, -1) for d in (.22, -.22)]
    solid = bucket(T, k, (BX, TIP_Z), HX, HZ, FLOOR, RIM, hooks, (BX + HX - .04, TIP_Z, 2))
    T.M += body('turret', 1100, [box((.48, .05, .48), (0, 1.86, -.70)), box((.30, .70, .30), (0, 2.62, -.70))], TUR) + body('lower', 650, [box((.18, .21, 2.35), (0, 3.15, -3.05))], PIV)
    T.M += body('upper', 320, [box((.14, .165, 2.35), (UX, 3.15, -3.10))], ELB) + body('tip', 130, [box((.095, .12, 1.75), (UX, 3.15, -2.40)), box((.13, .155, .13), (UX, 3.15, -.70))], (UX, 3.15, TIP_Z)) + body('basket', 260, solid, LEV)
    T.joint('slew', 'hinge', 'chassis', 'turret', TUR, UP, -175, 175, 16, 180000, 70000); T.joint('lower', 'hinge', 'turret', 'lower', PIV, IN, 0, 85, 11, 380000, 80000)
    T.joint('upper', 'hinge', 'lower', 'upper', ELB, (-1, 0, 0), 0, 170, 15, 200000, 28000); T.joint('reach', 'slider', 'upper', 'tip', (UX, 3.15, TIP_Z), (0, 0, 1), 0, 3.0, .65, 46000)
    T.joint('level', 'hinge', 'tip', 'basket', LEV, IN, -110, 175, 60, 30000, 400)
    levers(T, upper=True); T.boom = dict(pivot=PIV, forward=[0, 0, -1], level_from=dict(lower=-1, upper=1))
    T.guard.update(lower_min=[[.5, 0], [115, 4], [180, 20]], upper_from=30, upper_lag=10, upper_out=60)
    T.finish(out, -5.53, ['wheel_fr', 'wheel_fl', 'wheel_rr', 'wheel_rl'], ['front', 'rear'], ''.join(AXLE % r for r in (('front', AX_F, TRF), ('rear', AX_R, TRR))), False)
    return T

def pistons(T, foot, rod, r0, r1, a=.87, c=.92):
    """The lift ram under the boom. Both halves are drawn lying along +z: the game aims them at each other."""
    d = np.linalg.norm(rod - foot); T.info['lift_ram'] = [a * d, c * d]       # the barrel stops short of the lug its rod is pinned to
    T.part('lift_barrel', foot, 'turret').tube(foot, foot + (0, 0, a * d), r0, DARK, 20); T.part('lift_rod', rod, 'lower').tube(rod, rod + (0, 0, c * d), r1, STEEL, 16)

def levers(T, upper=False, crane=False, turn=False):
    T.key('legs', 'Legs', 'axis', 'Delete / Insert', ('up', 'down')); T.key('slew', 'Turn boom', 'axis', 'J / L', ('right', 'left'))
    T.key('lower', 'Lower boom up / down' if upper else 'Boom up / down', 'axis', 'I / K', ('down', 'up'))
    if upper: T.key('upper', 'Upper boom up / down', 'axis', 'Up / Down', ('down', 'up'))
    T.key('reach', 'Boom longer / shorter', 'axis', 'Right / Left', ('shorter', 'longer'))
    if turn: T.key('turn', 'Turn bucket', 'axis', ', / .', ('back', 'out'))
    if crane:
        T.key('hoist', 'Hook down / up', 'axis', 'PageDown / PageUp', ('up', 'down')); T.key('winch', 'Winch', 'axis', 'Up / Down', ('let out', 'pull in'))
        T.key('auger', 'Swing the auger out / put it away', 'press', 'V'); T.key('feed', 'Auger down / up', 'axis', 'Z / Q', ('up', 'down')); T.key('spin', 'Auger on / off', 'press', 'B')
        T.key('fill', 'Push the dirt back in', 'hold', 'Y'); T.key('claws', 'Claws', 'press', 'X'); T.key('unhook', 'Open the hook', 'press', 'N')
    T.key('fine', 'Slow and careful, on / off', 'press', 'O'); T.key('stow', 'Stow everything', 'press', 'P')

# ---------------------------------------------------------------- the crane trucks: one heavy telescopic boom behind the cab, stowed back over the bed
BY, PZ, FH = 3.30, .20, 6.45                                                    # the boom's height and its pivot's z; f runs along the boom from that pivot, and at FH is the head's pin
TUR = V(0, 1.80, -.55); OUT_ = 4.4                                              # each of the two sections slides out this far
AX, AF, AUG, FEED = -.72, 5.97, 3.50, 2.8                                       # the auger beside the boom: its x, its swing pin's f, from there to its tip, and how far it feeds down
LINE, POLE_F, CLAW_Y = .20, .54, -.12                                           # from the head's pin: the hook line, the middle of a pole in the claws, and how high they grip
XP, BXH, BZH, DROP = .92, .42, .50, 1.10                                        # the bucket's post, half its sizes, and its floor under the pin
CLAW = [(0, 0), (.07, .20), (.01, .40), (-.13, .49)]                            # one claw seen from above, shut: out from its pin and ahead
OPEN = 60
def W(x, y, f): return V(x, BY + y, PZ - f)                                     # y from the boom's middle line
def H(x, y, f): return W(x, y, FH + f)                                          # from the head's pin

def crane(out, item, title, with_bucket):
    T = Truck(item, title); b = T.part('body'); heavy.chassis(b, T.part, TUR); pintle(b, -6.36)
    R = 4.45; b.cbox((0, 2.18, PZ - R), (.09, .75, .09), DARK, .02, 1); b.box((0, 2.955, PZ - R), (.32, .025, .13), DARK)                         # boom rest
    for s in (1, -1): b.box((s * .315, 3.06, PZ - R), (.02, .09, .13), DARK); b.tube((s * .14, 1.46, PZ - R + .38), (s * .06, 2.3, PZ - R + .07), .035, DARK, 8)
    for z in (-5.75, -5.30): b.tube((-.62, 1.446, z), (-.62, 1.60, z), .19, WOOD, 20)                                                             # pads for the legs, and a chain bin
    b.cbox((0, 1.60, -5.55), (.30, .15, .34), YELLOW, .03, 1); b.box((0, 1.755, -5.55), (.26, .006, .30), DARK)
    for s in (1, -1):
        for z, n in ((-1.75, 'front'), (-4.05, 'rear')):
            b.box((s * .98, 1.452, z), (.05, .008, .06), DARK); b.tube((s * .98 - .012, 1.49, z), (s * .98 + .012, 1.49, z), .045, STEEL, 12)
            T.eyes.append(('chassis', 'left' if s > 0 else 'right', (s * .98, 1.50, z), UP, '%s %s bed tie-down' % ('left' if s > 0 else 'right', n)))
    T.M = heavy.bodies(22000 if with_bucket else 22500); T.legs(heavy.LEGS, 160, 380000)

    t = T.part('turret', TUR, 'body'); t.tube(TUR, TUR + (0, .10, 0), .54, WHITE, 32); RB, RR = V(0, 2.12, -.85), W(0, -.42, 3.5)
    for s in (1, -1): t.prism([(-1.12, 1.90), (.02, 1.90), (.48, 3.10), (.42, 3.56), (-.02, 3.56), (-.12, 3.10)], s * .37 - .04, s * .37 + .04, WHITE); t.box((s * .412, 2.12, -.52), (.003, .05, .46), ORANGE)
    t.cbox((0, 2.15, -.12), (.32, .24, .15), DARK, .03, 0); t.tube(W(-.45, 0, 0), W(.45, 0, 0), .09, STEEL, 20); t.tube(RB - (.36, 0, 0), RB + (.36, 0, 0), .06, STEEL, 14)
    T.M += body('turret', 2400, [box((.54, .05, .54), (0, 1.86, TUR[2])), box((.41, .55, .50), (0, 2.44, -.30))], TUR)

    l = T.part('lower', W(0, 0, 0), 'turret'); l.cbox(W(0, 0, 2.60), (.25, .29, 2.95), WHITE, .05, 2); l.cbox(W(0, 0, 5.52), (.28, .32, .13), ORANGE, .05, 2); l.box(W(0, -.36, 3.5), (.08, .10, .16), DARK)
    for s in (1, -1): l.box(W(s * .254, 0, 2.9), (.004, .06, 2.2), ORANGE)
    WD = W(0, .62, .62); l.cbox(W(0, .315, .62), (.33, .025, .26), DARK, .01, 1); l.cbox(WD + (.42, 0, 0), (.09, .13, .13), DARK, .03, 0)           # the winch's bed and its motor
    for s in (1, -1): l.prism([(WD[2] - .22, BY + .30), (WD[2] + .22, BY + .30), (WD[2] + .08, BY + .70), (WD[2] - .08, BY + .70)], s * .305 - .018, s * .305 + .018, DARK)
    d = T.part('drum', WD, 'lower'); d.tube(WD - (.24, 0, 0), WD + (.24, 0, 0), .13, DARK, 24); d.tube(WD - (.225, 0, 0), WD + (.225, 0, 0), .19, (92, 98, 104), 26)
    for k_ in range(9): x = -.2 + k_ * .05; d.tube(WD + (x - .016, 0, 0), WD + (x + .016, 0, 0), .197, (126, 132, 138), 26)
    for s in (1, -1):
        d.tube(WD + (s * .225, 0, 0), WD + (s * .250, 0, 0), .27, YELLOW, 28); [d.box(WD + (s * .252, .17 * math.sin(k_ * math.pi / 2), .17 * math.cos(k_ * math.pi / 2)), (.004, .035, .035), DARK) for k_ in range(4)]
    m = T.part('mid', W(0, 0, 5.0), 'lower'); m.cbox(W(0, 0, 3.08), (.208, .245, 2.73), OFFWHITE, .035, 2); m.cbox(W(0, 0, 5.78), (.225, .262, .05), DARK, .035, 2)
    e = T.part('tip', W(0, 0, 5.0), 'mid'); e.cbox(W(0, 0, 3.35), (.166, .20, 2.75), OFFWHITE, .035, 2)
    Zf = lambda f: PZ - f
    for s in (1, -1): e.prism([(Zf(5.90), BY - .15), (Zf(5.90), BY + .40), (Zf(6.03), BY + .40), (Zf(6.56), BY + .11), (Zf(6.56), BY - .10), (Zf(6.30), BY - .15)], s * .095 - .014, s * .095 + .014, YELLOW)
    e.tube(W(-.08, .33, 5.965), W(.08, .33, 5.965), .055, STEEL, 14)                                                                              # the roller that lifts the line over the sections
    e.tube(H(-.035, 0, 0), H(.035, 0, 0), .185, DARK, 28); [e.tube(H(s * .035, 0, 0), H(s * .055, 0, 0), .215, STEEL, 28) for s in (1, -1)]; e.tube(H(-.12, 0, 0), H(.12, 0, 0), .04, STEEL, 14)
    A = V(AX, BY, Zf(AF)); AP = V(-.50, BY, Zf(AF))
    e.cbox(((AP[0] - .16) / 2, BY, A[2]), ((-.16 - AP[0]) / 2, .10, .10), YELLOW, .02, 0); e.tube(AP + (.02, 0, 0), AP - (.16, 0, 0), .05, STEEL, 14)
    pistons(T, RB, RR, .13, .075)
    T.M += body('lower', 1100, [box((.25, .29, 3.0), W(0, 0, 2.65)), box((.33, .20, .28), WD)], W(0, 0, 0)) + stout('drum', 120, WD, [box((.24, .18, .18), WD)], WD, (30, 30, 30), (0, .8))
    T.M += body('mid', 560, [box((.21, .25, 2.75), W(0, 0, 3.08))], W(0, 0, 5.0)) + body('tip', 420, [box((.17, .20, 2.75), W(0, 0, 3.35)), box((.11, .20, .24), W(0, .02, 6.30))], W(0, 0, 5.0))

    # The auger lies back along the boom. The mast swings down on its pin; the bar turns in it; the auger slides down over the bar.
    D = lambda d, x=0, y=0: A + (x, y, d); tip = D(AUG)                                                                                           # d from the pin toward the auger's tip
    q = T.part('mast', AP, 'tip'); q.cbox(AP - (.08, 0, 0), (.035, .14, .14), YELLOW, .02, 0); q.cbox(D(.06), (.125, .14, .24), YELLOW, .03, 2); q.tube(D(-.33), D(-.18), .09, DARK, 18); q.tube(D(-.22), D(-.18), .115, STEEL, 18)
    q = T.part('kelly', D(.30), 'mast'); q.tube(D(.29), D(.35), .085, STEEL, 18); q.tube(D(.35), D(3.30), .040, STEEL, 6)
    f = T.part('auger', tip, 'kelly'); f.tube(D(.36), D(AUG - .10), .068, DARK, 14); f.tube(D(.36), D(.42), .080, STEEL, 14); f.tube(D(AUG - .10), tip, .05, STEEL, 10, .004)
    N, PITCH, RAD = 134, .30, .30
    def face(pts, col, way):
        n = np.cross(pts[1] - pts[0], pts[2] - pts[0]); f.quad(*(pts if np.dot(n, way) > 0 else pts[::-1]), col)
    for i in range(N):
        t0, t1 = i * math.pi / 8, (i + 1) * math.pi / 8; P = [tip + (r * math.cos(a), r * math.sin(a), -(.10 + a / 2 / math.pi * PITCH)) for a in (t0, t1) for r in (.05, RAD)]; o = V(0, 0, .009); mid = V(math.cos((t0 + t1) / 2), math.sin((t0 + t1) / 2), 0)
        face([P[0] + o, P[1] + o, P[3] + o, P[2] + o], (120, 124, 128), V(0, 0, 1)); face([P[0] - o, P[1] - o, P[3] - o, P[2] - o], (120, 124, 128), V(0, 0, -1)); face([P[1] - o, P[3] - o, P[3] + o, P[1] + o], STEEL, mid)
    for s in (1, -1): f.box(tip + (s * .17, 0, -.075), (.10, .02, .05), DARK)                                                                     # its teeth
    T.M += stout('mast', 120, AP, [box((.13, .15, .28), D(.03))], D(0), (30, 30, 20), (0, .8)) + stout('kelly', 70, D(.30), [box((.04, .04, 1.45), D(1.82))], D(1.8), (60, 60, 8), (0, .8))
    T.M += stout('auger', 260, tip, [box((.09, .09, 1.50), D(1.98))], D(1.98), (150, 150, 20), (0, .8))

    # What stays upright at the boom's end: the claws, the hook line and, on the one truck, the bucket
    HP = H(0, 0, 0); h = T.part('head', HP, 'tip'); zy = lambda f_, y: (Zf(FH + f_), BY + y)
    for s in (1, -1): h.prism([zy(-.09, -.10), zy(-.09, .11), zy(.10, .12), zy(.33, -.04), zy(.33, -.18), zy(.10, -.14)], s * .138 - .013, s * .138 + .013, YELLOW); h.tube(H(s * .124, 0, 0), H(s * .175, 0, 0), .06, STEEL, 16)
    h.cbox(H(0, CLAW_Y, .30), (.33, .05, .032), YELLOW, .012, 0)
    for s in (1, -1): h.cbox(H(s * .28, CLAW_Y, .30), (.055, .085, .045), YELLOW, .012, 0)
    boxes = [box((.33, .10, .16), H(0, -.08, .20))]
    if with_bucket:
        h.tube(H(.15, 0, 0), H(XP, 0, 0), .052, DARK, 16); h.cbox(H(XP, .01, 0), (.075, .075, .075), DARK, .02, 0); h.tube(H(XP, -.20, 0), H(XP, .05, 0), .045, STEEL, 16); boxes.append(box((.38, .06, .06), H(.48, 0, 0)))
        FLOOR, RIM = BY - DROP, BY - DROP + 1.05; mid = (XP, Zf(FH - .10 - BZH)); T.point('bucket_post', 'head', H(XP, 0, 0), 'the bucket turns about this post')
        k = T.part('basket', H(XP, -.21, 0), 'head'); k.tube(H(XP, -.95, 0), H(XP, -.21, 0), .062, DARK, 18); [k.cbox(H(XP, y, -.075), (.09, .06, .035), DARK, .01, 0) for y in (-.32, -.84)]
        hooks = [(H(XP + BXH + .004, RIM - BY - .13, -.10 - BZH + d), (1, 0, 0)) for d in (.22, -.22)] + [(H(XP + d, RIM - BY - .13, -.104 - 2 * BZH), (0, 0, 1)) for d in (.20, -.20)]
        solid = bucket(T, k, mid, BXH, BZH, FLOOR, RIM, hooks, (XP, Zf(FH - .10 - .10), 0))
    T.M += stout('head', 170, HP, boxes, H(.1 if with_bucket else 0, -.05, .1), (45, 45, 45), (0, .85))
    if with_bucket: T.M += body('basket', 240, solid, H(XP, -.21, 0))
    HT = H(0, 0, LINE); BK = HT - (0, .35, 0)                                   # where the line leaves the sheave, and the top of the hook block
    p = T.part('swivel', HT, 'head'); p.tube(HT - (.022, 0, 0), HT + (.022, 0, 0), .012, DARK, 8)
    p = T.part('hanger', HT, 'swivel'); p.tube(HT, BK, .011, BLACK, 8)
    k = T.part('block', BK, 'hanger'); k.cbox(BK - (0, .09, 0), (.055, .10, .08), YELLOW, .02, 1); k.tube(BK - (.066, .09, 0), BK - (-.066, .09, 0), .058, DARK, 16); k.tube(BK - (0, .18, 0), BK - (0, .25, 0), .022, STEEL, 10)
    ring_ = [BK - (0, .33, 0) + .08 * V(0, math.sin(a), math.cos(a)) for a in np.linspace(math.pi / 2, -math.pi * .95, 12)]
    for a, c in zip(ring_, ring_[1:]): k.tube(a, c, .021, STEEL, 10)
    T.M += stout('swivel', 60, HT, [box((.03, .03, .03), HT)], HT, (14, 14, 14), (.2, .9)) + stout('hanger', 90, HT, [box((.03, .15, .03), HT - (0, .17, 0))], HT - (0, .15, 0), (25, 25, 25), (.2, .9)) + stout('block', 130, BK, [box((.06, .19, .08), BK - (0, .19, 0))], BK - (0, .19, 0), (20, 20, 20), (.2, .9))
    for s, n in ((1, 'claw_l'), (-1, 'claw_r')):
        P = [H(s * (.28 + x), CLAW_Y, .30 + z) for x, z in CLAW]; p = T.part(n, P[0], 'head')
        for a, c in zip(P, P[1:]): p.tube(a, c, .030, DARK, 10)
        for c in P[1:-1]: p.tube(c - (0, .034, 0), c + (0, .034, 0), .034, DARK, 10)
        p.tube(P[0] - (0, .105, 0), P[0] + (0, .105, 0), .032, STEEL, 12); up = .02 * s                                                          # one a little over the other, so the ends pass
        p.tube(P[-1] + (0, up - .06, 0), P[-1] + (0, up + .06, 0), .033, RED, 10)
        sh = [box((.032, .06, np.linalg.norm(c - a) / 2 + .01), (a + c) / 2, ', rot_deg = [0, %.5g, 0]' % math.degrees(math.atan2(c[0] - a[0], c[2] - a[2]))) for a, c in zip(P, P[1:])]
        T.M += '[[body]]\nname = "%s"\npart = "%s"\norigin = %s\ndrawn = "joint"\nmass = 25\ninertia = [6, 6, 6]\nsleeps = false\nfriction = 0.3\n%sshape = [\n  %s,\n]\n\n' % (n, n, vec(P[0]), FIRM, ',\n  '.join(sh))
    T.eyes.append(('block', 'front', BK - (0, .36, 0), IN, 'crane hook'))

    T.joint('slew', 'hinge', 'chassis', 'turret', TUR, UP, -175, 175, 9, 700000, 300000); T.joint('lower', 'hinge', 'turret', 'lower', W(0, 0, 0), IN, -5, 72, 6, 1600000, 300000)
    T.joint('reach_a', 'slider', 'lower', 'mid', W(0, 0, 5.0), (0, 0, -1), 0, OUT_, .5, 120000); T.joint('reach_b', 'slider', 'mid', 'tip', W(0, 0, 5.0), (0, 0, -1), 0, OUT_, .5, 120000)
    T.joint('level', 'hinge', 'tip', 'head', HP, IN, -90, 30, 40, 40000, 900)
    if with_bucket: T.joint('turn', 'hinge', 'head', 'basket', H(XP, -.21, 0), UP, 0, 180, 30, 9000, 300)
    T.joint('plumb', 'hinge', 'head', 'swivel', HT, IN, -60, 60); T.joint('sway', 'hinge', 'swivel', 'hanger', HT, (0, 0, 1), -50, 50); T.joint('hoist', 'slider', 'hanger', 'block', BK, (0, -1, 0), 0, 19.5, .8, 60000)
    # no float_relief: the game refuses it on a hand pump. The mod itself stops the hoist when the block stands on something
    T.joint('auger_swing', 'hinge', 'tip', 'mast', AP, IN, 0, 105, 25, 40000, 1500); T.joint('spin', 'hinge', 'mast', 'kelly', D(.30), (0, 0, 1), rate=300, force=9000, inertia=20); T.joint('auger_feed', 'slider', 'kelly', 'auger', tip, (0, 0, 1), 0, FEED, .6, 14000)
    for s, n in ((1, 'claw_l'), (-1, 'claw_r')): T.joint(n, 'hinge', 'head', n, H(s * .28, CLAW_Y, .30), (0, -s, 0), 0, OPEN, 60, 2500, 40)
    T.joint('winch', 'hinge', 'lower', 'drum', WD, IN, rate=180, force=20000, inertia=30)
    levers(T, crane=True, turn=with_bucket); T.boom = dict(pivot=W(0, 0, 0), forward=[0, 0, -1], level_from=dict(lower=-1), auger_from=dict(at=90, lower=-1))
    T.guard.update(lower_min=[[.5, 0], [40, 2], [118, -5], [180, 22]], auger_swing=[[60, 2, 12], [60, 0, 34], [118, 0, 4], [180, 0, 40]], auger_hang=[[40, 1.5, 2], [40, 0, 26], [118, 0, -5], [180, 0, 28]], footprint=[1.9, -6.6, 5.6],
        tops=[[1.7, -6.45, 1.15, 2.0], [.75, -1.6, .25, 3.65], [.45, -4.5, -3.8, 3.2], [1.9, 1.15, 3.3, 3.85], [1.7, 3.3, 5.4, 2.6]])
    if with_bucket: T.guard.update(claws_ajar=15, claws_turn_max=140)
    P = T.point
    P('hook', 'block', BK - (0, .33, 0), 'middle of the hook'); P('hook_top', 'block', BK, 'top of the block: the line ends here'); P('line_end', 'hanger', BK, 'the mod draws the hook line from here to hook_top')
    P('line_drop', 'head', HT, 'where the line leaves the sheave, straight down'); P('line_drum', 'lower', WD + (0, .197, 0), 'where the line comes off the winch'); P('line_roller', 'tip', W(0, .385, 5.965), 'the line passes over this roller'); P('line_sheave', 'tip', H(0, .185, 0), 'and over the sheave')
    P('auger_tip', 'auger', tip, 'the point of the auger. It is this deep when auger_feed is this far out'); P('auger_pin', 'tip', AP, 'the auger hangs from here'); P('claw_middle', 'head', H(0, CLAW_Y, POLE_F), 'middle of a pole in the claws')
    T.info.update(hook_number=4 + [e[4] for e in T.eyes].index('crane hook'), auger_length=AUG, auger_radius=RAD, claws_open_deg=OPEN, line_radius=.011, drum_radius=.197)
    T.finish(out, heavy.REAR, heavy.WHEELS, ['front', 'rear_a', 'rear_b'], heavy.RUNNING, True)
    return T

# ---------------------------------------------------------------- the cherry picker: Lineworks' long boom over the cab, its bucket low in front of the bumper
def cherry(out):
    TUR, PIV = V(0, 1.80, -4.20), V(0, 4.10, -5.00); TIP_Z, N, STROKE_ = 5.05, 4, 6.6; LEV = V(0, 1.66, 5.31); POST = V(0, 1.36, 5.47); HX, HZ, FLOOR, RIM = .60, .50, .75, 1.80
    T = Truck('lp_cherry_picker', 'Cherry Picker, 38 m'); b = T.part('body'); heavy.chassis(b, T.part, TUR); pintle(b, -6.36)
    b.cbox((0, 2.60, .95), (.09, 1.17, .09), DARK, .02, 1); b.box((0, 3.785, .95), (.34, .025, .14), DARK)
    for s in (1, -1): b.box((s * .33, 3.90, .95), (.025, .09, .14), DARK)
    T.M = heavy.bodies(21000); T.legs(heavy.LEGS, 160, 380000)
    t = T.part('turret', TUR, 'body'); t.tube(TUR, TUR + (0, .10, 0), .54, WHITE, 32); RB, RR = V(0, 2.25, -3.95), V(0, 3.68, -1.30)
    for s in (1, -1): t.prism([(-5.22, 4.36), (-4.72, 4.36), (-3.62, 1.90), (-4.80, 1.90)], s * .37 - .04, s * .37 + .04, WHITE); t.box((s * .412, 2.35, -4.18), (.003, .05, .42), ORANGE)
    t.cbox((0, 2.15, -4.55), (.32, .24, .16), DARK, .03, 0); t.tube((-.45, *PIV[1:]), (.45, *PIV[1:]), .09, STEEL, 20); t.tube((-.36, *RB[1:]), (.36, *RB[1:]), .06, STEEL, 14)
    u = T.part('lower', PIV, 'turret'); hx, hy = .25, .29
    u.cbox((0, 4.10, -.10), (hx, hy, 4.95), WHITE, .05, 2); u.cbox((0, 4.10, 4.74), (hx + .03, hy + .03, .13), ORANGE, .05, 2); u.box((0, 3.76, -1.30), (.08, .10, .16), DARK)
    for s in (1, -1): u.box((s * (hx + .004), 4.10, -.6), (.004, .06, 3.6), ORANGE)
    pistons(T, RB, RR, .13, .075, .88, .98); last = 'lower'
    T.M += body('turret', 2600, [box((.54, .05, .54), (0, 1.86, TUR[2])), box((.41, .90, .45), (0, 2.85, -4.5))], TUR) + body('lower', 1300, [box((.25, .29, 4.95), (0, 4.10, -.10))], PIV); J = []
    for n in range(1, N + 1):                                                   # each slides out of the one before it
        hx -= .034; hy -= .036; name = 'tip' if n == N else 'ext_' + 'abc'[n - 1]; e = T.part(name, (0, 4.10, TIP_Z), last); z1 = 4.86 + n * .06
        e.cbox((0, 4.10, (z1 - 4.6) / 2), (hx, hy, (z1 + 4.6) / 2), GLASSFIB if n == N else OFFWHITE, .035, 2); sh = [box((hx, hy, (z1 + 4.6) / 2), (0, 4.10, (z1 - 4.6) / 2))]
        if n < N: e.cbox((0, 4.10, z1 - .02), (hx + .016, hy + .016, .025), DARK, .035, 2)
        else: sh += [box((.06, 1.20, .07), (0, 2.85, LEV[2]))]
        T.M += body(name, (700, 520, 380, 320)[n - 1], sh, (0, 4.10, TIP_Z)); J.append((last, name)); last = name
    e.cbox((0, 4.07, 5.24), (.13, .20, .16), DARK, .03, 2); e.cbox((0, 2.86, LEV[2]), (.05, 1.06, .065), DARK, .015, 1); e.cbox((0, LEV[1], LEV[2]), (.055, .10, .075), DARK, .02, 0)       # the arm the bucket hangs on
    e.prism([(LEV[2] + .06, 3.90), (LEV[2] - .06, 3.90), (LEV[2] - .06, 3.4), (LEV[2], 3.4)], -.075, .075, DARK); [e.box((s * .052, 2.7, LEV[2]), (.003, .5, .03), ORANGE) for s in (1, -1)]
    h = T.part('head', LEV, 'tip'); h.tube(LEV - (.12, 0, 0), LEV + (.12, 0, 0), .045, STEEL, 16)
    for s in (1, -1): h.prism([(LEV[2] - .06, 1.60), (LEV[2] - .06, 1.72), (POST[2] + .02, 1.72), (POST[2] + .02, 1.42), (POST[2] - .05, 1.42)], s * .085 - .015, s * .085 + .015, YELLOW)
    h.tube(POST, POST + (0, .37, 0), .050, STEEL, 16)
    k = T.part('basket', POST, 'head'); k.tube(POST - (0, .46, 0), POST, .062, DARK, 18); [k.cbox((0, y, POST[2] + .10), (.09, .06, .065), DARK, .01, 0) for y in (1.25, .98)]
    mid = (0, POST[2] + .16 + HZ); hooks = [((s * (HX + .004), RIM - .13, mid[1] + d), (s, 0, 0)) for s in (1, -1) for d in (.20, -.20)]
    solid = bucket(T, k, mid, HX, HZ, FLOOR, RIM, hooks, (.36, mid[1] - HZ + .06, 0))
    T.M += stout('head', 90, LEV, [box((.10, .15, .10), (0, 1.60, 5.40))], (0, 1.60, 5.40), (20, 20, 20), (0, .85)) + body('basket', 260, solid, POST)
    T.point('bucket_post', 'head', POST, 'the bucket turns about this post')
    T.joint('slew', 'hinge', 'chassis', 'turret', TUR, UP, -175, 175, 5, 700000, 400000); T.joint('lower', 'hinge', 'turret', 'lower', PIV, (-1, 0, 0), 0, 80, 4, 1600000, 400000)
    for i, (a, c) in enumerate(J): T.joint('reach_' + 'abcd'[i], 'slider', a, c, (0, 4.10, TIP_Z), (0, 0, 1), 0, STROKE_, .35, 90000)
    T.joint('level', 'hinge', 'tip', 'head', LEV, IN, -20, 100, 40, 40000, 600); T.joint('turn', 'hinge', 'head', 'basket', POST, UP, -90, 90, 30, 9000, 300)
    T.guard.update(lower_min=[[.5, 0], [180, 2]], turn=[[25, 0, 8], [180, 0, 2]])
    levers(T, turn=True); T.boom = dict(pivot=PIV, forward=[0, 0, 1], level_from=dict(lower=1))
    T.finish(out, heavy.REAR, heavy.WHEELS, ['front', 'rear_a', 'rear_b'], heavy.RUNNING, True)
    return T

def make(out):
    return [light(out), crane(out, 'lp_bucket_crane', 'Bucket and Crane Truck with Auger', True), crane(out, 'lp_crane_digger', 'Crane Truck with Auger', False), cherry(out)]
