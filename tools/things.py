"""What stands or lies on the ground: poles, the transformer, reels, crates, the supply, the generator and the two buildings.
models.py calls it. +x left, +y up, +z forward, the ground at y = 0."""
import math, tomllib
import numpy as np
from meshkit import Part, write_mesh
from kit import box
import goods
from goods import V, POLE, CREO, GALV, STEEL, GLASS, WOOD, DARK, PALE, YELLOW, RED, ORANGE, GREEN, CONC, GREY, WHITE, WIRE, GLASS_OFF, GLASS_ON, eye, taper

ITEM = '''# Written by tools/models.py: change it there. +x left, +y up, +z forward, the ground at y = 0.
name = "{title}"

[model]
file = "{name}.mesh"
color = [0.62, 0.65, 0.67]

[hooks]
bar = [0, {bar:.4g}, 0]
ear_x = 0.5
seat_radius = 0.05

[[body]]
name = "thing"
part = "body"
mass = {kg:.4g}
center_of_mass = {middle}
inertia_box = {inertia}
friction = 1.0
damping = {{ linear = 0.05, angular = 0.35 }}
shape = [
{shape}]
'''
v = lambda a: '[' + ', '.join('%.4g' % (x + 0) for x in a) + ']'
class Thing:
    def __init__(self, item, title, about): self.item, self.title, self.about, self.points, self.info, self.eyes, self.kg = item, title, about, {}, {}, [], 0
    def point(self, name, at, note): self.points[name] = ('thing', V(*at), note)
def write(out, T, p, kg, middle, inertia, boxes, eyes, bar=.8):
    write_mesh(f'{out}/{T.item}.mesh', [p]); T.kg, T.eyes = kg, eyes
    t = ITEM.format(name=T.item, title=T.title, kg=kg, middle=v(middle), inertia=v(inertia), bar=bar, shape=''.join('  { box = %s, at = %s },\n' % (v(b), v(a)) for b, a in boxes))
    for name, side, at, *pin in eyes: t += '\n[[recovery]]\nbody = "thing"\nside = "%s"\nat = %s\nthrough = %s\ndrawn = false\nname = "%s"\n' % (side, v(at), v(pin[0]) if pin else '[1.0, 0.0, 0.0]', name)
    D = tomllib.loads(t); assert len(D['body'][0]['shape']) <= 60; open(f'{out}/{T.item}.toml', 'w').write(t); return T

# ---------------------------------------------------------------- the pole. h is up the pole from its butt, `front` is the side its crossarm is on
PL, R0, R1, ARM, ARM_F, CG = 12.0, .165, .115, 11.55, .175, 5.20                # length, radii, the arm's height and how far in front of the middle, and where the pole balances
EYE, BRACKET = 9.2, 9.9                                                         # the lifting eye, high enough that it hangs nearly straight at its side; the middle of the transformer's bracket
PINS = (-1.12, .45, 1.12)
rad = lambda h: R0 + (R1 - R0) * h / PL
def pole(p, f, middle=True):
    """f(h, x, front) gives a place."""
    taper(p, f(0, 0, 0), f(PL, 0, 0), R0, R1, POLE, 18, 4); taper(p, f(-.004, 0, 0), f(2.2, 0, 0), R0 + .003, rad(2.2) + .003, CREO, 18)
    c = [f(ARM + dy, x, ARM_F + dz) for dy in (-.06, .06) for x in (-1.25, 1.25) for dz in (-.05, .05)]
    p.convex([[c[i] for i in q] for q in ((0, 1, 3, 2), (4, 6, 7, 5), (0, 4, 5, 1), (2, 3, 7, 6), (0, 2, 6, 4), (1, 5, 7, 3))], POLE)
    for s in (1, -1): p.tube(f(ARM - .75, s * .02, .135), f(ARM - .03, s * .62, ARM_F + .06), .016, GALV, 5)                                   # its braces
    p.tube(f(ARM, 0, -.13), f(ARM, 0, ARM_F + .075), .014, STEEL, 8)                                                                           # the bolt through it
    for x in PINS: p.tube(f(ARM + .055, x, ARM_F), f(ARM + .066, x, ARM_F), .034, STEEL, 12); p.tube(f(ARM + .064, x, ARM_F), f(ARM + .0675, x, ARM_F), .013, DARK, 8)     # an empty hole with its washer for each insulator
    # the transformer's bracket: a flat plate with two bolt holes
    c = [f(BRACKET + dh, x, fr) for dh in (-.34, .34) for x in (-.05, .05) for fr in (.10, .145)]; p.convex([[c[i] for i in q] for q in ((0, 1, 3, 2), (4, 6, 7, 5), (0, 4, 5, 1), (2, 3, 7, 6), (0, 2, 6, 4), (1, 5, 7, 3))], GALV)
    for dh in (-.25, .25): p.tube(f(BRACKET + dh, 0, .144), f(BRACKET + dh, 0, .1475), .016, DARK, 10)
    for h, r in ((EYE, .07), (CG, .07), (.6, .07)) if middle else ((EYE, .07), (.6, .07)):      # a band round the pole and a ring on it, for a hook or a chain
        p.tube(f(h - .05, 0, 0), f(h + .05, 0, 0), rad(h) + .006, GALV, 18); e = f(h, 0, rad(h) + .055); d = V(.012, 0, 0); p.tube(e - d, e + d, r, STEEL, 16); p.tube(e - d * 1.08, e + d * 1.08, r * .5, DARK, 12)
def pole_item(out, mod):
    LIE = R0; f = lambda h, x, fr: V(x, LIE + fr, h - CG); p = Part('body'); pole(p, f); T = Thing('lp_pole', 'Wood Pole, 12 m', 'One pole with its crossarm bolted on. Lies along z, its top ahead, the crossarm up.')
    n = 6; boxes = []
    for i in range(n): h = PL / n * (i + .5); r = rad(h) * .93; boxes.append(((r, r, PL / n / 2), f(h, 0, 0)))
    boxes += [((1.25, .05, .06), f(ARM, 0, ARM_F))]
    eyes = [('lifting eye', 'front', f(EYE, 0, rad(EYE) + .055)), ('middle eye', 'front', f(CG, 0, rad(CG) + .055)), ('butt eye', 'rear', f(.6, 0, rad(.6) + .055))]
    for side, x, fr, pin in (('left side', 1, 0, (0, 0, 1)), ('right side', -1, 0, (0, 0, 1)), ('underside', 0, -1, (1, 0, 0))):                   # with a chain round it, for one that lies on its rings. src/loads.cpp has the same list
        eyes += [('%s, %s' % (n, side), s, f(h, x * (rad(h) + .055), fr * (rad(h) + .055)), pin) for n, s, h in (('lifting band', 'front', EYE), ('middle band', 'front', CG), ('butt band', 'rear', .6))]
    r = rad(CG) + .026; wrap(f'{mod}/lp_pole_chain.mesh', r, -r, r, r - .001)
    P = T.point; P('butt', f(0, 0, 0), 'middle of the lower end'); P('top', f(PL, 0, 0), 'middle of the upper end'); P('eye', eyes[0][2], 'the lifting eye'); P('claws', f(EYE - .7, 0, 0), 'where the claws hold it')
    for i, x in enumerate(PINS, 1): P('insulator_%d' % i, f(ARM + .06, x, ARM_F), 'an insulator\'s bolt goes in here')
    P('transformer', f(BRACKET, 0, 0), 'origin of lp_transformer_hung.mesh, on the pole\'s middle line'); P('transformer_bolt_1', f(BRACKET + .25, 0, .145), 'upper bolt'); P('transformer_bolt_2', f(BRACKET - .25, 0, .145), 'lower bolt'); P('service', f(8.9, 0, rad(8.9)), 'the cable to a house starts here')
    T.info.update(up=[0, 0, 1], front=[0, 1, 0], length=PL, radius_butt=R0, radius_top=R1, balance=CG, eye_up=EYE, bracket_up=BRACKET, arm_up=ARM, arm_half=1.25)
    return write(out, T, p, 450, f(CG, 0, .01), (.2, .2, 5.9), boxes, eyes, 1.0)

# Six of them in two layers of three, all with their tops the same way. The lower ones have their crossarms down, the upper ones up, and
# they are set back from one another so that arm clears arm: nothing has to be taken off or put on when the bundle is opened.
LIFT, GAP, BACK = .20, .335, .16
WRAPS, OUT, SLACK = (0, 1.2, -1.2), .07, .035                                    # where along it a chain goes round, how far off the wood its end hooks on, and how far off the chain lies
BUNDLE = [((i % 3 - 1) * GAP, LIFT + R0 + (GAP if i > 2 else 0), (i % 3 - 1) * BACK, 180 if i < 3 else 0) for i in range(6)]
def wrap(path, w, low, top, c=.07):
    """A tow chain once round something, in its own frame at z = 0, c the radius of its corners: links lying flat and standing up by turns."""
    p = Part('body'); hx, y0, y1 = w, low, top; at = []
    for cx, cy, a in ((hx - c, y1 - c, 0), (c - hx, y1 - c, 90), (c - hx, y0 + c, 180), (hx - c, y0 + c, 270)): at += [V(cx + c * math.cos(math.radians(a + d)), cy + c * math.sin(math.radians(a + d)), 0) for d in (0, 30, 60, 90)]
    at.append(at[0]); far = np.concatenate([[0], np.cumsum([np.linalg.norm(b - a) for a, b in zip(at, at[1:])])]); n = 2 * round(far[-1] / .076 / 2)
    on = lambda s: V(*(np.interp(s % far[-1], far, [q[k] for q in at]) for k in range(3)))
    for i in range(n):
        a, b = on(i / n * far[-1]), on((i + 1) / n * far[-1]); d = (b - a) / np.linalg.norm(b - a); side = V(0, 0, 1) if i % 2 else np.cross(d, V(0, 0, 1)); a, b = a - d * .008, b + d * .008; s = side * .021
        for q, r in ((a + s, b + s), (a - s, b - s), (a + s, a - s), (b + s, b - s)): p.tube(q, r, .0085, STEEL, 5)
    write_mesh(path, [p])
def bundle(out, mod):
    p = Part('body'); T = Thing('lp_pole_bundle', '6 Wood Poles, 12 m', 'Six poles strapped together for one lift. Fits the pole trailer, tops to the back.')
    for x, y, z, roll in BUNDLE: s = -1 if roll else 1; pole(p, lambda h, a, fr: V(x + a * s, y + fr * s, h - CG + z), False)      # without the rings a chain round its middle would lie on
    for z in (-1.6, 1.6): p.cbox((0, .05, z), (.58, .049, .07), WOOD, .01, 0); p.cbox((0, .15, z), (.58, .049, .07), WOOD, .01, 0)
    top = LIFT + 2 * R0 + GAP + .004; w = GAP + R0 + .004
    for z in (-4.4, -.9, .9):
        for y in (LIFT - .004, top): p.box((0, y, z), (w, .004, .025), DARK)
        for s in (1, -1): p.box((s * w, (top + LIFT) / 2, z), (.004, (top - LIFT) / 2, .025), DARK)
    m = LIFT + (top - LIFT) / 2; wrap(f'{mod}/lp_bundle_chain.mesh', w + SLACK, LIFT - SLACK, top + SLACK); E = []                  # a chain goes round it: on whichever side it lies, one of these is up and one is in front of the player. src/loads.cpp has the same list
    for side, a, pin in (('top', (0, top + OUT), (1, 0, 0)), ('left side', (w + OUT, m), (0, 0, 1)), ('right side', (-w - OUT, m), (0, 0, 1)), ('underside', (0, LIFT - OUT), (1, 0, 0))):
        E += [('%s, %s' % (n, side), 'rear' if z < 0 else 'front', V(*a, z), pin) for n, z in zip(('middle', 'front end', 'back end'), WRAPS)]
    boxes = [((w - .02, (top - LIFT) / 2 - .01, 1.5), (0, m, -4.4 + 2.95 * i)) for i in range(4)] + [((.58, .10, .07), (0, .10, z)) for z in (-1.6, 1.6)]
    boxes += [((1.25 + GAP, .05, .22), (0, LIFT + R0 - ARM_F, ARM - CG)), ((1.25 + GAP, .05, .22), (0, LIFT + R0 + GAP + ARM_F, ARM - CG))]
    for i, (x, y, z, roll) in enumerate(BUNDLE, 1): T.point('pole_%d' % i, (x, y - R0 if not roll else y + R0, z), 'origin of lp_pole%s' % (', turned half round about z' if roll else ''))
    T.info.update(pole_roll_deg=[b[3] for b in BUNDLE], take_first=[4, 5, 6, 1, 2, 3])
    return write(out, T, p, 6 * 450 + 40, (0, m, 0), (.6, .4, 6.0), boxes, E, 1.2)

def transformer(out, mod):
    """Stands on its own flat foot, its back to -z. Its middle is MID up, and the pole's middle line is AWAY behind it once it hangs."""
    T = Thing('lp_transformer', 'Pole Transformer, 25 kVA', 'Hangs on a pole\'s bracket with two bolts. Gives power to the buildings near it.'); MID, AWAY = goods.TR_MID, goods.TR_AWAY
    p = Part('body'); goods.transformer(p, V(0, MID, 0)); h = Part('body'); goods.transformer(h, V(0, 0, AWAY)); write_mesh(f'{mod}/lp_transformer_hung.mesh', [h])
    top = V(0, MID + goods.TR_EYE, 0); P = T.point; P('eye', top, 'the lifting eye'); P('pole', (0, MID, -AWAY), 'comes to lie on the pole\'s point `transformer`, z to the pole\'s front')
    P('bolt_1', (0, MID + .25, -AWAY + .145), 'upper bolt'); P('bolt_2', (0, MID - .25, -AWAY + .145), 'lower bolt')
    for i, x in enumerate((.12, -.12), 1): P('high_%d' % i, (x, MID + .74, .05), 'the lead from the line goes on here')
    for i, x in enumerate((.09, 0, -.09), 1): P('low_%d' % i, (x, MID + .22, .33), 'the cable side: power comes off here')
    P('fuse', (.31, MID + .30, .0), 'its fuse')
    return write(out, T, p, 250, (0, .47, 0), (.30, .5, .30), [((.25, .45, .25), (0, .45, 0)), ((.05, .35, .06), (0, MID, -.30)), ((.16, .13, .06), (0, 1.09, 0))], [('lifting eye', 'left', top)])

def big_reel(out):
    p = Part('body'); goods.big_reel(p, (0, goods.REEL_R, 0)); R, WD = goods.REEL_R, goods.REEL_W; T = Thing('lp_big_reel', 'Reel of Power Wire, 1000 m', 'Goes on the shaft of the wire trailer.')
    for s in (1, -1):
        for e in (1, -1): p.prism([(e * .22, 0), (e * .58, 0), (e * .46, .21)], s * (WD - .03) - .05, s * (WD - .03) + .05, WOOD)               # chocks: they keep it from rolling
    eye(p, (0, 2 * R - .02, 0), .07); p.box((0, R + .92, 0), (.03, .09, .03), STEEL); p.box((0, R + .85, 0), (WD - .06, .02, .05), STEEL)
    T.point('shaft', (0, R, 0), 'middle of the reel, its shaft along x'); T.info.update(metres=1000, model='lp_trailer_reel.mesh')
    return write(out, T, p, 640, (0, R, 0), (WD, R, R), [((WD, .70, .70), (0, R, 0)), ((WD, .16, .5), (0, .16, 0)), ((WD, R - .02, .28), (0, R, 0))], [('lifting eye', 'left', V(0, 2 * R - .02, 0))])

# ---------------------------------------------------------------- crates of what one carries
def pallet(p, hx, hz):
    for x in (-hx + .06, 0, hx - .06): p.box((x, .04, 0), (.05, .04, hz), WOOD)
    n = max(3, round(hz / .11))
    for z in np.linspace(-hz + .05, hz - .05, n): p.box((0, .092, z), (hx, .012, .045), (178, 140, 92))
    return .104
def reels(out):
    p = Part('body'); T = Thing('lp_reels', 'Guide Line, 2 reels of 500 m', 'The light line one walks from pole to pole, before the wire is pulled.'); y = pallet(p, .42, .58); R, H = goods.GUIDE_R, goods.GUIDE_W
    for i, z in enumerate((.29, -.29), 1): goods.reel(p, V(0, y + R, z), 'guide'); T.point('piece_%d' % i, (0, y + R, z), 'middle of a reel, its shaft along z')
    for s in (1, -1):
        p.box((s * .20, y + .035, 0), (.035, .035, .50), WOOD); p.box((s * .33, y + .02, 0), (.05, .02, .55), WOOD)
    T.info.update(holds='lp_guide_reel.mesh', count=2, metres=500); return write(out, T, p, 80, (0, .32, 0), (.42, .30, .58), [((.42, .052, .58), (0, .052, 0)), ((.28, .27, .50), (0, y + .28, 0))], [('lifting eye', 'left', V(.28, .5, 0))])
def cables(out):
    p = Part('body'); T = Thing('lp_cables', 'Service Cable, 2 reels of 60 m', 'From the transformer on its pole, or from a generator, to the power hookup of a building.'); y = pallet(p, .42, .58); R = goods.GUIDE_R
    for i, z in enumerate((.29, -.29), 1): goods.reel(p, V(0, y + R, z), 'wire'); T.point('piece_%d' % i, (0, y + R, z), 'middle of a reel, its shaft along z')
    for s in (1, -1):
        p.box((s * .20, y + .035, 0), (.035, .035, .50), WOOD); p.box((s * .33, y + .02, 0), (.05, .02, .55), WOOD)
    T.info.update(holds='lp_reel.mesh', count=2, metres=60); return write(out, T, p, 105, (0, .32, 0), (.42, .30, .58), [((.42, .052, .58), (0, .052, 0)), ((.28, .27, .50), (0, y + .28, 0))], [('lifting eye', 'left', V(.28, .5, 0))])
def insulators(out):
    p = Part('body'); T = Thing('lp_insulators', 'Insulators, 2 boxes of 12', 'A box holds enough for four poles.'); y = pallet(p, .62, .30)
    for i, x in enumerate((.31, -.31), 1): goods.insulator_box(p, V(x, y, 0)); T.point('piece_%d' % i, (x, y, 0), 'middle of a box, at its foot')
    T.info.update(holds='lp_insulator_box.mesh', count=2, each=12); return write(out, T, p, 60, (0, .22, 0), (.62, .2, .30), [((.62, .052, .30), (0, .052, 0)), ((.58, .15, .21), (0, y + .15, 0))], [('lifting eye', 'left', V(.60, .3, 0))])
def splices(out):
    p = Part('body'); T = Thing('lp_splices', 'Wire Splice Kits, 4', 'Each joins the three strands of a wire that was cut or is too short.'); y = pallet(p, .42, .30)
    p.box((0, y + .006, 0), (.41, .006, .29), WOOD); y += .012
    for i, (x, z) in enumerate(((.205, .145), (-.205, .145), (.205, -.145), (-.205, -.145)), 1): goods.splice_kit(p, V(x, y + .1113, z)); T.point('piece_%d' % i, (x, y, z), 'middle of a kit, at its foot')
    T.info.update(holds='lp_splice_kit.mesh', count=4); return write(out, T, p, 34, (0, .18, 0), (.42, .16, .30), [((.42, .058, .30), (0, .058, 0)), ((.395, .10, .235), (0, y + .10, 0))], [('lifting eye', 'left', V(.40, .2, 0))])
def tools(out):
    """An open box with a foam bed; each tool lies in it as it is."""
    p = Part('body'); T = Thing('lp_tools', 'Line Tools: drill, cutters, bolts, remote control', 'All one needs up in the bucket. The remote control works the booms from the ground.'); y = pallet(p, .44, .46); FL = y + .05
    p.box((0, y + .012, 0), (.42, .012, .44), WOOD); p.box((0, y + .037, 0), (.40, .013, .42), DARK)
    for s in (1, -1): p.box((s * .41, y + .10, 0), (.012, .10, .44), WOOD); p.box((0, y + .10, s * .43), (.40, .10, .012), WOOD); p.box((s * .425, y + .14, 0), (.008, .012, .10), DARK)
    lay = lambda q, at, R: p.tris.extend([(*(R @ np.array(a, float) + at for a in t[:3]), t[3], *[[R @ np.array(n, float) for n in m] for m in t[4:]]) for t in q.tris])
    def turn(ax, deg): from preview import rot; return rot(ax, deg)
    for name, draw, at, R in (('drill', lambda q: (goods.drill(q), goods.drill_bit(q)), (-.04, FL + .035, .22), turn((0, 1, 0), 90) @ turn((0, 0, 1), 90)), ('cutters', goods.cutters, (-.13, FL + .025, -.05), turn((0, 1, 0), 90)),
                              ('bag', goods.bag, (.28, FL + .275, -.30), np.eye(3)), ('remote', goods.remote, (-.18, FL + .085, -.29), np.eye(3))):
        q = Part('body'); draw(q); lay(q, V(*at), R); T.point(name, at, 'where the %s lies' % name)
    T.info.update(holds=['lp_drill.mesh', 'lp_cutters.mesh', 'lp_bag.mesh', 'lp_remote.mesh'], count=4); return write(out, T, p, 45, (0, .17, 0), (.44, .15, .46), [((.44, .052, .46), (0, .052, 0)), ((.42, .11, .44), (0, y + .11, 0))], [('lifting eye', 'left', V(.42, y + .2, 0))])

# ---------------------------------------------------------------- power
def skid(p, w, l, col=DARK):
    for s in (1, -1): p.box((s * (w - .06), .06, 0), (.06, .06, l), col)
    p.box((0, .15, 0), (w, .03, l), col)
def supply(out):
    T = Thing('lp_supply', 'Grid Supply, 12 kV 500 kVA', 'Where the power comes from. Stand it at the edge of the site and run the line from it.'); p = Part('body')
    p.box((0, -.15, 0), (1.35, .25, .95), CONC); p.cbox((0, 1.1, 0), (1.2, 1.0, .8), GREEN, .05); p.box((0, 2.14, 0), (1.28, .05, .88), DARK)
    for x in (-.6, .6): p.box((x, 1.05, .81), (.55, .85, .015), (72, 112, 86)); p.box((x + .42, 1.05, .835), (.03, .12, .02), STEEL); p.convex([[(x - .1, 1.4, .828), (x + .1, 1.4, .828), (x, 1.58, .828)], [(x - .1, 1.4, .836), (x + .1, 1.4, .836), (x, 1.58, .836)]], YELLOW)
    p.box((1.215, 1.25, .30), (.02, .30, .22), DARK); p.box((1.24, 1.42, .30), (.006, .06, .14), PALE)                                          # the breaker's plate; the mod draws its lever
    for i, z in enumerate((-.45, 0, .45), 1):                                   # three posts on its roof for the line
        p.tube((-.55, 2.18, z), (-.55, 2.26, z), .07, STEEL, 12); [p.tube((-.55, 2.26 + .09 * k, z), (-.55, 2.31 + .09 * k, z), .085, GLASS, 14, .06) for k in range(5)]; p.tube((-.55, 2.70, z), (-.55, 2.80, z), .025, STEEL, 8); T.point('high_%d' % i, (-.55, 2.78, z), 'a wire of the line is tied here')
    T.point('breaker', (1.245, 1.20, .30), 'its breaker: lp_breaker.mesh, +x is out of the wall')
    return write(out, T, p, 2200, (0, .9, 0), (1.3, 1.1, .9), [((1.3, 1.1, .9), (0, 1.1, 0))], [('lifting eye', 'left', V(1.2, 2.1, 0))])
def gen_box(p, at, T, body='thing'):
    """The generator's housing, 1.04 x 1.24 x 2.5 m, its foot at `at`."""
    o = V(*at); B = lambda a, h, c: p.box(o + a, h, c)
    p.cbox(o + (0, .62, 0), (.52, .62, 1.25), YELLOW, .06, 2)
    for k in range(7): B((.525, .32 + k * .09, -.5), (.012, .02, .4), DARK); B((-.525, .32 + k * .09, -.5), (.012, .02, .4), DARK)
    p.tube(o + (0, 1.23, -.8), o + (0, 1.52, -.8), .05, STEEL, 10); p.tube(o + (-.3, 1.23, .3), o + (-.3, 1.30, .3), .08, RED, 12)
    B((.53, .72, .75), (.02, .28, .34), DARK); B((.552, .87, .62), (.006, .08, .12), (120, 200, 150)); [p.tube(o + (.55, .88, .84 + .07 * k), o + (.565, .88, .84 + .07 * k), .022, c, 10) for k, c in enumerate(((70, 190, 90), RED))]
    for i, z in enumerate((.62, .75, .88), 1): p.tube(o + (.54, .52, z), o + (.60, .52, z), .038, (DARK, WHITE, RED)[i - 1], 12); T.points['plug_%d' % i] = (body, o + (.60, .52, z), 'a cable goes in here')
    B((.555, .70, .985), (.008, .10, .055), PALE); T.points['breaker'] = (body, o + (.566, .70, .985), 'its breaker: lp_breaker.mesh, +x is out of the wall'); T.points['start'] = (body, o + (.565, .88, .84), 'the start button'); T.points['exhaust'] = (body, o + (0, 1.52, -.8), 'smoke comes out here')
def generator(out):
    T = Thing('lp_generator', 'Generator, 60 kVA', 'Power where there is no line.'); p = Part('body'); skid(p, .55, 1.3); gen_box(p, (0, .18, 0), T); [eye(p, (0, 1.46, z), .06) for z in (.62,)]; p.box((0, 1.42, .62), (.04, .02, .08), STEEL)
    return write(out, T, p, 1400, (0, .7, 0), (.6, .75, 1.3), [((.55, .71, 1.3), (0, .71, 0))], [('lifting eye', 'left', V(0, 1.46, .62))])

# ---------------------------------------------------------------- the two buildings: works.py of the test mod, with a mast, a meter and a panel outside
def window(p, lit, x, y, z, w, h, side):
    """side 'x' or 'z': the wall it is in looks that way; the pane sits just before it."""
    d = .03 if (x if side == 'x' else z) > 0 else -.03; half = (.02, h, w) if side == 'x' else (w, h, .02); rim = (.025, h + .07, w + .07) if side == 'x' else (w + .07, h + .07, .025)
    p.box((x, y, z), rim, WHITE); p.box((x + (d if side == 'x' else 0), y, z + (d if side == 'z' else 0)), half, GLASS_OFF); lit.box((x + (d * 1.5 if side == 'x' else 0), y, z + (d * 1.5 if side == 'z' else 0)), half, GLASS_ON)
def service(T, p, x, z, roof):
    """On the wall at +x: a mast for the cable from the pole that goes up past the ridge (roof), so the cable comes in from any side, a socket for the meter and a board for the panel. The mod draws those two."""
    top = roof + 1.5; p.tube((x + .10, roof - .30, z), (x + .10, roof + .22, z), .075, DARK, 12); p.tube((x + .10, 1.62, z), (x + .10, top, z), .035, GREY, 12); p.tube((x + .10, top - .02, z), (x + .10, top + .10, z), .055, DARK, 12, .03); p.tube((x + .10, top, z), (x + .24, top - .05, z), .040, DARK, 10)
    for y in (1.95, 1.95 + (roof - 2.6) / 2, roof - .65): p.box((x + .04, y, z), (.05, .02, .055), STEEL)
    p.tube((x + .04, top - .38, z), (x + .17, top - .38, z), .012, STEEL, 8); p.tube((x + .17, top - .38, z - .03), (x + .17, top - .38, z + .03), .045, GLASS, 12)                                    # the hook that holds the cable
    p.cbox((x + .055, 1.45, z), (.065, .19, .14), PALE, .015, 0); p.tube((x + .118, 1.50, z), (x + .126, 1.50, z), .092, DARK, 20); T.point('meter', (x + .126, 1.50, z), 'lp_meter.mesh, +x is out of the wall')
    p.tube((x + .06, 1.28, z), (x + .06, 1.12, z), .025, GREY, 10); p.tube((x + .06, 1.13, z), (x + .06, 1.13, z - .30), .025, GREY, 10); p.box((x + .010, 1.45, z - .55), (.012, .42, .27), (166, 124, 78)); T.point('panel', (x + .022, 1.45, z - .55), 'lp_panel.mesh, +x is out of the wall')
    p.tube((x + .06, 1.13, z - .28), (x + .06, 1.13, z - .42), .025, GREY, 10); T.point('service', (x + .17, top - .38, z), 'the cable from the pole is tied here'); T.point('service_in', (x + .24, top - .05, z), 'and goes into the mast here'); T.point('where_one_stands', (x + .9, 0, z - .25), 'in front of the meter and the panel')
def gable(p, W, L, H, up, col, over, roof, t):
    for s in (1, -1):
        p.convex([[(s * W, H, -L), (s * W, H, L), (s * W, H + up, 0)], [(s * (W - .1), H, -L), (s * (W - .1), H, L), (s * (W - .1), H + up, 0)], [(s * W, H, -L), (s * W, H, L), (s * (W - .1), H, L), (s * (W - .1), H, -L)], [(s * W, H, L), (s * W, H + up, 0), (s * (W - .1), H + up, 0), (s * (W - .1), H, L)], [(s * W, H, -L), (s * W, H + up, 0), (s * (W - .1), H + up, 0), (s * (W - .1), H, -L)]], col)
        a = [(-W - over, H - up / L * over + .02, s * (L + over)), (W + over, H - up / L * over + .02, s * (L + over)), (W + over, H + up + .02, 0), (-W - over, H + up + .02, 0)]; b = [(x, y + t, z) for x, y, z in a]; p.convex([a, b] + [[a[i], a[(i + 1) % 4], b[(i + 1) % 4], b[i]] for i in range(4)], roof)
def house(out, mod):
    T = Thing('lp_house', 'House, 8 x 6 m', 'Wants power: tie the cable to its mast. Meter and breakers are outside.'); p, lit = Part('body'), Part('body'); W, L, H = 4.0, 3.0, 2.7
    p.box((0, -.35, 0), (W + .06, .60, L + .06), CONC); p.box((0, .25 + (H - .25) / 2, 0), (W, (H - .25) / 2, L), (214, 200, 172)); gable(p, W, L, H, 1.9, (198, 182, 152), .4, (140, 66, 48), .14)
    p.box((-2.2, H + 1.7, -.9), (.32, .9, .32), (150, 92, 72)); p.box((-2.2, H + 2.64, -.9), (.38, .06, .38), CONC)
    p.box((0, 1.25, L + .02), (.48, 1.0, .03), (74, 92, 66)); p.box((0, .12, L + .5), (.9, .13, .5), CONC); p.tube((.34, 1.2, L + .05), (.34, 1.2, L + .10), .035, STEEL, 8)
    for x in (-2.3, 2.3): window(p, lit, x, 1.65, L + .02, .6, .5, 'z'); window(p, lit, x, 1.65, -L - .02, .6, .5, 'z')
    window(p, lit, -W - .02, 1.65, 0, .6, .5, 'x'); lit.box((.8, 2.25, L + .10), (.09, .12, .06), GLASS_ON); p.box((.8, 2.25, L + .07), (.07, .10, .05), DARK)
    service(T, p, W, 0, H + 1.9 + .16); T.info.update(half_wide=W, half_deep=L, eaves=H, ridge=H + 1.9 + .16); write_mesh(f'{mod}/lp_house_lit.mesh', [lit]); T.info.update(lit='lp_house_lit.mesh')
    return write(out, T, p, 60000, (0, 1.2, 0), (W, H / 2, L), [((W, H / 2, L), (0, H / 2, 0)), ((W, .45, 1.6), (0, H + .45, 0)), ((W, .45, .6), (0, H + 1.35, 0))], [('lifting eye', 'left', V(W, H, 0))])
def workshop(out, mod):
    T = Thing('lp_workshop', 'Workshop, 14 x 9 m', 'Wants power: tie the cable to its mast. Meter and breakers are outside.'); p, lit = Part('body'), Part('body'); W, L, H = 7.0, 4.5, 4.4
    p.box((0, -.35, 0), (W + .1, .55, L + .1), CONC); p.box((0, H / 2 + .1, 0), (W, H / 2 - .1, L), (96, 118, 128))
    for i in range(29):
        for s in (1, -1): p.box((-W + i * .5, H / 2 + .1, s * (L + .02)), (.05, H / 2 - .1, .03), (112, 134, 144))
    gable(p, W, L, H, .85, (86, 106, 116), .25, GREY, .12); p.box((-2.6, 1.85, L + .06), (1.9, 1.65, .06), PALE); [p.box((-2.6, .4 + k * .42, L + .125), (1.9, .015, .01), GREY) for k in range(8)]
    p.box((2.0, 1.25, L + .06), (.5, 1.05, .06), RED); [window(p, lit, x, 3.3, L + .06, .8, .4, 'z') for x in (2.0, 4.8)]; [window(p, lit, x, 3.0, -L - .06, .9, .5, 'z') for x in (-4.5, -1.5, 1.5, 4.5)]
    lit.box((-2.6, 3.80, L + .22), (.4, .06, .10), GLASS_ON); p.box((-2.6, 3.92, L + .18), (.45, .05, .16), DARK)
    service(T, p, W, 0, H + .85 + .14); T.info.update(half_wide=W, half_deep=L, eaves=H, ridge=H + .85 + .14); write_mesh(f'{mod}/lp_workshop_lit.mesh', [lit]); T.info.update(lit='lp_workshop_lit.mesh')
    return write(out, T, p, 90000, (0, 1.6, 0), (W, H / 2, L), [((W, H / 2, L), (0, H / 2, 0)), ((W, .3, 2), (0, H + .3, 0))], [('lifting eye', 'left', V(W, H, 0))])

# the power hookups of buildings, on their pallets. Each part stands as it goes on the wall, its front to +z
def hookup(out, item, title, about, half, kg, parts, high):
    p = Part('body'); T = Thing(item, title, about); y = pallet(p, *half); hold = []
    for name, x, z in parts:
        h = goods.HOOK[name]; at = V(x, y + h[1] + .005, z); q = Part('body'); getattr(goods, 'hookup_' + name)(q); p.tris.extend((*(np.array(a, float) + at for a in t[:3]), *t[3:]) for t in q.tris)
        T.point('piece_' + name, at, 'the middle of its ' + dict(house='box', shop='box', meter='meter cabinet', main='main switch', gutter='wire gutter')[name]); hold.append((V(*h), at))
    T.info.update(count=len(parts)); z = parts[0][2]; lift = V(0, y + high + .065, z); p.box((0, y + high + .012, z), (half[0] * .5, .012, .05), WOOD); eye(p, lift, .05)      # a board on top with the lifting eye
    return write(out, T, p, kg, (0, .35 * high, .4 * z), (half[0], .5 * high, half[1]), [(V(half[0], .052, half[1]), V(0, .052, 0))] + hold, [('lifting eye', 'left', lift)])
def hookups(out):
    return [hookup(out, 'lp_hookup_house', 'Power Hookup, House, 200 A', 'A meter box with a main breaker, for the outside wall of a building you draw. Goes with the house breaker box, 200 A.', (.32, .30), 24, [('house', 0, 0)], .46),
            hookup(out, 'lp_hookup_shop', 'Power Hookup, Shop, 400 A', 'A meter and a main switch, for the outside wall of a big house, a garage or a shop. Goes with the shop breaker box, 400 A.', (.42, .34), 44, [('shop', 0, 0)], .91),
            hookup(out, 'lp_hookup_warehouse', 'Power Hookup, Warehouse, 1200 A', 'In three parts you can carry: meter cabinet, main switch and wire gutter. Goes with the warehouse breaker box, 1200 A.', (.88, .46), 124, [('meter', -.38, -.20), ('main', .50, -.20), ('gutter', 0, .30)], 1.42)]

def make(out, mod):
    return [pole_item(out, mod), bundle(out, mod), transformer(out, mod), big_reel(out), reels(out), cables(out), insulators(out), splices(out), tools(out), supply(out), generator(out), house(out, mod), workshop(out, mod)] + hookups(out)
