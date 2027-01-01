"""The power hookup of a factory: switchgear, a transformer and the frame the power line comes to. A crane sets each on its own concrete foot, and together
they are the slab that Planner shows. models.py calls it. +x left, +y up, +z forward, the ground at y = 0. src/net/plant.h says where each stands."""
from goods import V, GALV, GLASS, DARK, CONC
from meshkit import Part
from station import DOOR, PANE, SIGN, TANK, cabinet, done, ends, lift, palm, post, solid
from things import Thing
from towers import GALV2, rod

BUSH = (-.9, 0, .9)
def switchgear(out):
    T = Thing('lp_plant_switchgear', 'Factory Hookup: Switchgear, 3000 A', 'Four steel cabinets on a concrete foot. The main switch of the factory is on its side. Goes with the factory switchboard, 3000 A.'); p = Part('body'); sh = []
    solid(p, sh, (0, .075, 0), (2.2, .075, .80), CONC, .03, 0); solid(p, sh, (0, 1.29, 0), (1.95, 1.14, .55), TANK, .02, 0); solid(p, sh, (0, 2.445, 0), (2.0, .035, .62), GALV2, .01, 0)
    for k in range(4):
        x = -1.44 + k * .96; p.box((x, 1.30, .555), (.45, 1.05, .008), DOOR); p.box((x - .38, 1.25, .57), (.015, .10, .010), DARK); p.box((x, 1.95, .566), (.16, .10, .004), PANE)
        for i in range(5): p.box((x, .42 + i * .045, .566), (.30, .010, .004), DARK)
        p.box((x, 1.30, -.555), (.45, 1.05, .006), DOOR)
    p.box((-1.44, 1.62, .566), (.14, .08, .003), SIGN); cabinet(p, sh, T, 2.06, 1.30, (.12, .46, .36))
    return done(out, T, p, 2400, (0, 1.05, 0), (1.3, 1.5, 1.6), sh, lift(p, T, (0, 2.58, 0)))

def transformer(out):
    T = Thing('lp_plant_transformer', 'Factory Hookup: Transformer', 'Makes the power of the street line the power of the factory. Its square duct goes to the switchgear.'); p = Part('body'); sh = []; tops = []
    solid(p, sh, (0, .075, 0), (1.55, .075, .75), CONC, .03, 0); p.box((0, .20, 0), (1.0, .05, .5), DARK); solid(p, sh, (0, 1.15, 0), (1.10, .90, .60), TANK, .05, 1); solid(p, sh, (0, 2.075, 0), (1.15, .025, .65), GALV2, .01, 0)
    for s in (1, -1):                                                           # its coolers
        for i in range(8): p.box((s * 1.28, 1.15, (i - 3.5) * .125), (.17, .72, .012), TANK)
        for y in (.55, 1.75): p.tube((s * 1.09, y, 0), (s * 1.40, y, 0), .045, GALV2, 10)
        sh.append((V(.175, .74, .46), V(s * 1.275, 1.15, 0)))
    solid(p, sh, (0, 1.60, -1.12), (.40, .20, .52), DOOR, .01, 2); p.box((0, 1.60, -.62), (.44, .24, .02), GALV2); p.box((0, 1.60, -1.62), (.44, .24, .015), GALV2)      # to the switchgear
    for i, x in enumerate(BUSH, 1): q = post(p, (x, 2.10, .45), .42, .09, col=GLASS); palm(p, q); tops.append(q + V(0, .03, 0)); T.point('bush_%d' % i, tops[-1], 'the wire down from the frame ends here'); sh.append((V(.09, .22, .09), V(x, 2.32, .45)))
    p.box((.55, 1.45, .604), (.14, .10, .004), SIGN); p.box((-.55, 1.45, .604), (.12, .12, .004), PANE)
    return done(out, T, p, 2800, (0, 1.0, 0), (1.3, 1.5, 1.4), sh, lift(p, T, (0, 2.22, 0)))

def frame(out):
    T = Thing('lp_plant_frame', 'Factory Hookup: Line Frame, 7 m', 'The three wires of a power line are tied to its top and go down to the transformer. Set it last: it goes over the transformer.'); p = Part('body'); sh = []; H = 7.1; tops = []
    for s in (1, -1):
        solid(p, sh, (s * 2, .075, 0), (.35, .075, .80), CONC, .03, 2); p.box((s * 2, .165, 0), (.20, .015, .20), GALV2); p.tube((s * 2, .15, 0), (s * 2, H, 0), .10, GALV, 14, .085); sh.append((V(.10, 3.5, .10), V(s * 2, 3.6, 0)))
        for e in (1, -1): rod(p, (s * 2, .16, e * .60), (s * 2, 1.7, e * .06), .03, GALV2)
        rod(p, (s * 2, 6.2, 0), (s * 1.15, H, 0), .035, GALV2)
    solid(p, sh, (0, H + .10, 0), (2.2, .10, .10), GALV, .02, 0)
    for x in BUSH: q = post(p, (x, H + .20, 0), .34, .09, col=GLASS); palm(p, q); tops.append(q + V(0, .03, 0)); sh.append((V(.09, .18, .09), V(x, H + .38, 0)))
    ends(T, 'high', tops); return done(out, T, p, 1200, (0, 3.0, 0), (2.6, 1.2, 2.6), sh, lift(p, T, (.45, H + .30, 0)))
def make(out): return [switchgear(out), transformer(out), frame(out)]
