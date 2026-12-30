"""What a substation is put together from, and the reel of high-voltage wire. models.py calls it. +x left, +y up, +z forward, the ground at
y = 0. The wires come in on side a, to -z, and go out on side b, to +z. src/net/station.h has the same list."""
import math
import numpy as np
import goods
from goods import V, GALV, STEEL, GLASS, WOOD, DARK, CONC, WHITE, eye
from kit import box, RED, LAMP, BLACK
from meshkit import Part, write_mesh
from things import Thing, write
from towers import GALV2, lattice, rod

PORC, COPR, TANK, DOOR, SIGN, PANE, ROOF, WALL = (142, 92, 64), (184, 112, 66), (150, 160, 156), (96, 104, 110), (232, 196, 60), (60, 84, 98), (88, 108, 92), (196, 196, 188)
def solid(p, sh, c, h, col, bev=.02, ax=0): p.cbox(c, h, col, bev, ax); sh.append((V(*h), V(*c)))                      # drawn, and one bumps into it
def post(p, at, h, r=.10, up=(0, 1, 0), col=PORC):
    """A porcelain insulator h tall from at, with its sheds. Returns its top."""
    at, up = V(*at), V(*up) / np.linalg.norm(up); p.tube(at, at + up * .05, r * .75, GALV2, 12); p.tube(at + up * .05, at + up * (h - .05), r * .45, col, 12); p.tube(at + up * (h - .05), at + up * h, r * .60, GALV2, 12)
    n = int((h - .16) / .085)
    for i in range(n): c = at + up * (.09 + i * (h - .18) / n); p.tube(c, c + up * .035, r, col, 14, r * .5)
    return at + up * h
def palm(p, at): p.box(V(*at) + (0, .012, 0), (.035, .012, .10), GALV)                                                 # a flat piece the wire is bolted to
def frame(p, sh, y0, y1, w, d, r=.05):
    """Four steel legs with braces, w and d half the footprint."""
    P = [(sx * w, sz * d) for sx, sz in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
    for i, (x, z) in enumerate(P):
        p.box((x, (y0 + y1) / 2, z), (r, (y1 - y0) / 2, r), GALV); p.box((x, .012, z), (r + .06, .012, r + .06), GALV2); sh.append((V(r, y1 / 2, r), V(x, y1 / 2, z)))
        a, b = P[i], P[(i + 1) % 4]; rod(p, (a[0], y0 + .15, a[1]), (b[0], y1 - .12, b[1]), .022, GALV2)
def cabinet(p, sh, T, x, y, half=(.17, .52, .36)):
    """On the left side of a piece. Its lever is on the side one stands at, and the mod draws that."""
    solid(p, sh, (x, y, 0), half, DOOR, .02, 1); f = x + half[0]; p.box((f + .004, y + .30, 0), (.004, .06, .12), PANE); p.box((f + .004, y - .32, 0), (.004, .07, .09), SIGN); p.box((f + .008, y, 0), (.008, .16, .11), DARK)
    T.point('breaker', (f + .016, y - .04, 0), 'its switch: lp_breaker.mesh, +x is out of the wall')
def ends(T, side, rows):
    for i, q in enumerate(rows, 1): T.point('%s_%d' % (side, i), q, 'a wire is tied here, on side %s' % side)
def lift(p, T, at, r=.10): eye(p, at, r); T.point('eye', at, 'the lifting eye'); return [('lifting eye', 'left', V(*at))]
def done(out, T, p, kg, middle, inertia, sh, E): T.point('middle', middle, 'where its weight is'); T.info.update(kg=kg); return write(out, T, p, kg, middle, inertia, sh, E, 1.2)
X3 = (-1.6, 0, 1.6)

def source(out):
    T = Thing('lp_hv_source', 'Off-Map Power Source, 138 kV', 'Power from off the map comes up here. A substation begins with it, or a line of steel towers.'); p = Part('body'); sh = []
    solid(p, sh, (0, .11, 0), (2.1, .11, .85), CONC, .03, 0); frame(p, sh, .22, 2.30, 1.75, .45); solid(p, sh, (0, 2.35, 0), (1.95, .05, .55), GALV2, .01, 0); top = []
    for x in X3:                                                                # three thick cables out of the ground, each into a sealing end
        p.tube((x, .20, 0), (x, 2.32, 0), .075, BLACK, 14); p.tube((x, .22, 0), (x, .34, 0), .11, GALV2, 14); q = post(p, (x, 2.40, 0), 1.55, .16); palm(p, q); top.append(q + V(0, .03, 0)); sh.append((V(.13, .78, .13), V(x, 3.18, 0)))
        for y in (.95, 1.65): p.box((x, y, 0), (.11, .03, .11), GALV2)
    for y in (.95, 1.65): p.box((0, y, .10), (1.75, .035, .02), GALV)
    p.box((-1.0, 1.32, .56), (.55, .30, .012), SIGN); p.box((-1.0, 1.32, .573), (.50, .25, .002), DARK); p.convex([[(-.86, 1.10, z), (-1.20, 1.36, z), (-1.00, 1.36, z), (-1.10, 1.54, z), (-.80, 1.28, z), (-1.0, 1.28, z)] for z in (.576, .580)], SIGN)
    cabinet(p, sh, T, 1.98, 1.30); ends(T, 'a', top)
    rod(p, (.8, 2.40, 0), (.8, 2.62, 0), .035, GALV2); return done(out, T, p, 1500, (.0, 1.0, 0), (1.8, 1.0, .8), sh, lift(p, T, (.8, 2.70, 0)))

def transformer(out):
    T = Thing('lp_hv_transformer', 'Substation Transformer, 138 to 12 kV', 'Makes the high voltage of the towers the 12 kV that the wood poles carry. High side toward the source, low side toward the street.'); p = Part('body'); sh = []
    solid(p, sh, (0, .14, 0), (1.55, .10, 1.05), DARK); p.box((0, .02, 0), (1.45, .02, .95), DARK); solid(p, sh, (0, 1.36, 0), (1.45, 1.10, .80), TANK, .05, 1); solid(p, sh, (0, 2.50, 0), (1.53, .045, .88), GALV2, .02, 1)
    for s in (1, -1):                                                           # cooling fins before and behind
        for x in (-1.0, 0, 1.0):
            for i in range(7): p.box((x + (i - 3) * .115, 1.36, s * 1.07), (.012, .84, .20), TANK)
            for y in (.62, 2.10): p.tube((x, y, s * .79), (x, y, s * 1.30), .045, GALV2, 10)
            sh.append((V(.37, .86, .24), V(x, 1.36, s * 1.06)))
    a, b = [], []
    for x in (-1.0, 0, 1.0): q = post(p, (x, 2.545, -.45), 1.50, .15); palm(p, q); a.append(q + V(0, .03, 0)); q = post(p, (x, 2.545, .52), .60, .11, col=(196, 188, 172)); palm(p, q); b.append(q + V(0, .03, 0)); sh += [(V(.13, .75, .13), V(x, 3.295, -.45)), (V(.10, .30, .10), V(x, 2.845, .52))]
    p.tube((-1.25, 3.05, .04), (1.25, 3.05, .04), .24, TANK, 20); sh.append((V(1.25, .22, .22), V(0, 3.05, .04)))      # the oil drum on top
    for x in (-1.0, 1.0): p.box((x, 2.68, .04), (.04, .14, .12), GALV2)
    solid(p, sh, (1.62, 1.30, 0), (.16, .48, .34), DOOR, .02, 1); p.box((1.784, 1.42, .12), (.004, .08, .10), PANE); p.box((1.784, 1.42, -.16), (.004, .07, .07), SIGN)
    solid(p, sh, (.5, 3.40, .04), (.24, .13, .05), GALV2, .01, 0); ends(T, 'a', a); ends(T, 'b', b)
    return done(out, T, p, 2900, (0, 1.25, 0), (1.5, 1.25, 1.05), sh, lift(p, T, (.5, 3.62, .04), .12))

def breaker(out):
    T = Thing('lp_hv_breaker', 'Circuit Breaker, 138 kV', 'Switches a high-voltage line on and off. Goes between the source and the transformer.'); p = Part('body'); sh = []; frame(p, sh, .02, 1.20, 1.40, .55); solid(p, sh, (0, 1.25, 0), (1.95, .05, .62), GALV2, .01, 0); side = { 1: [], -1: [] }
    for x in X3:
        p.tube((x, 1.66, -.72), (x, 1.66, .72), .30, TANK, 22); sh.append((V(.30, .30, .72), V(x, 1.62, 0)))
        for s in (1, -1):
            p.tube((x, 1.66, s * .715), (x, 1.66, s * .765), .345, GALV2, 22); u = V(0, 1, s * .36); at = V(x, 1.90, s * .42); q = post(p, at, 1.55, .14, u); palm(p, q); side[s].append(q + V(0, .03, 0)); u = u / np.linalg.norm(u)
            for k in range(3): sh.append((V(.12, .24, .13), at + u * (.26 + .50 * k)))
    cabinet(p, sh, T, 1.86, .72, (.17, .50, .36)); ends(T, 'a', side[-1]); ends(T, 'b', side[1]); rod(p, (.2, 1.98, 0), (1.4, 1.98, 0), .035, GALV2); p.box((.8, 1.99, 0), (.06, .06, .04), GALV2)
    return done(out, T, p, 1800, (0, 1.10, 0), (1.6, 1.1, .7), sh, lift(p, T, (.8, 2.12, 0)))

BLADE = 1.50                                                                    # m from its hinge to its jaw
def blade(p): p.tube((0, 0, 0), (0, 0, -BLADE), .035, COPR, 10); p.box((0, 0, 0), (.05, .06, .05), GALV2); p.box((0, 0, -BLADE), (.02, .05, .06), GALV2)
def switch(out, mod):
    T = Thing('lp_hv_switch', 'Disconnect Switch, 138 kV', 'Three blades that one can see from afar: up is open. Goes before a breaker, so that somebody can work behind it.'); p = Part('body'); sh = []; frame(p, sh, .02, 2.40, 1.60, .45, .06); a, b = [], []
    for s in (1, -1): solid(p, sh, (0, 2.46, s * .45), (2.0, .06, .07), GALV, .01, 0)
    for i, x in enumerate(X3, 1):
        p.box((x, 2.55, 0), (.10, .03, .95), GALV2); sh.append((V(.10, .03, .95), V(x, 2.55, 0)))
        for s, e in ((-1, a), (1, b)): q = post(p, (x, 2.58, s * .78), 1.10, .13); p.box(q + (0, .03, 0), (.07, .03, .12), GALV); e.append(q + V(0, .08, s * .10)); sh.append((V(.12, .58, .12), V(x, 3.13, s * .78)))
        for z in (-.75, .75): p.box((x, 3.78, z), (.05, .06, .05), GALV2)
        T.point('blade_%d' % i, (x, 3.80, .75), 'the hinge of a blade, lp_hv_blade.mesh: it lies along -z when it is shut')
    p.tube((1.60, 1.10, .60), (1.60, 2.42, .60), .025, GALV2, 8); cabinet(p, sh, T, 1.80, 1.15, (.12, .34, .22)); ends(T, 'a', a); ends(T, 'b', b); T.info.update(open_deg=78)
    q = Part('body'); blade(q); write_mesh(f'{mod}/lp_hv_blade.mesh', [q]); rod(p, (.8, 2.46, -.45), (.8, 2.46, .45), .05, GALV2); rod(p, (.8, 2.46, 0), (.8, 2.62, 0), .035, GALV2)
    return done(out, T, p, 900, (0, 1.7, 0), (1.7, 1.4, .8), sh, lift(p, T, (.8, 2.70, 0), .09))

def dead_end(out):
    T = Thing('lp_hv_frame', 'Dead-End Frame, 9 m', 'Where the line from the towers comes down to the substation. The wires go on from it to a switch or a bus.'); p = Part('body'); sh = []; H, S = 9.0, 4.2
    sq = lambda x, y, hx, hz: [V(x - hx, y, -hz), V(x + hx, y, -hz), V(x + hx, y, hz), V(x - hx, y, hz)]
    for s in (1, -1):
        lattice(p, sq(s * S, .30, .50, .80), sq(s * S, H, .28, .28), 7, .055); solid(p, sh, (s * S, .15, 0), (.75, .15, 1.25), CONC, .04, 1)
        for k in range(4): t = (k + .5) / 4; sh.append((V(.50 - .22 * t, 1.08, .80 - .52 * t), V(s * S, .30 + 8.7 * t, 0)))
    beam = lambda x: [V(x, H, -.28), V(x, H + .60, -.28), V(x, H + .60, .28), V(x, H, .28)]; lattice(p, beam(-S - .28), beam(S + .28), 10, .05); sh.append((V(S + .28, .30, .28), V(0, H + .30, 0))); e = []
    for x in (-2.6, 0, 2.6): q = post(p, (x, H - .02, 0), 1.30, .13, (0, -1, 0), GLASS); p.box((x, H, 0), (.10, .03, .30), GALV2); p.box(q - V(0, .03, 0), (.05, .03, .12), GALV); e.append(q - V(0, .06, 0)); sh.append((V(.10, .62, .10), V(x, H - .65, 0)))
    ends(T, 'a', e); rod(p, (0, H + .60, -.28), (0, H + .60, .28), .05, GALV2); p.box((0, H + .65, 0), (.06, .06, .04), GALV2)
    return done(out, T, p, 2200, (0, 2.6, 0), (4.0, 4.0, .9), sh, lift(p, T, (0, H + .78, 0)))

def bus(out):
    T = Thing('lp_hv_bus', 'Bus Stand, 6 m', 'Three aluminium tubes on insulators. Carries the power on between two pieces of a substation.'); p = Part('body'); sh = []; frame(p, sh, .02, 2.50, 1.60, .45); solid(p, sh, (0, 2.55, 0), (1.90, .05, .50), GALV, .01, 0); a, b = [], []
    for x in X3: q = post(p, (x, 2.60, 0), .95, .13); p.box(q + (0, .03, 0), (.07, .03, .09), GALV2); p.tube((x, 3.665, -3.0), (x, 3.665, 3.0), .055, GALV, 14); sh += [(V(.12, .50, .12), V(x, 3.08, 0)), (V(.055, .055, 3.0), V(x, 3.665, 0))]; a.append(V(x, 3.73, -2.95)); b.append(V(x, 3.73, 2.95))
    ends(T, 'a', a); ends(T, 'b', b); rod(p, (.8, 2.60, 0), (.8, 2.68, 0), .04, GALV2)
    return done(out, T, p, 520, (0, 1.7, 0), (1.6, 1.2, 1.6), sh, lift(p, T, (.8, 2.76, 0), .08))

def house(out):
    T = Thing('lp_hv_house', 'Substation Control House', 'A board on its wall says what the substation still wants, and one switches the breaker from there.'); p = Part('body'); sh = []; X, Z, H = 1.25, 2.4, 2.6
    solid(p, sh, (0, .09, 0), (X + .04, .09, Z + .04), DARK); solid(p, sh, (0, .18 + H / 2, 0), (X, H / 2, Z), WALL, .02, 1); solid(p, sh, (0, H + .24, 0), (X + .14, .06, Z + .14), ROOF, .03, 0)
    p.box((X + .012, 1.20, 1.35), (.014, 1.0, .46), DOOR); p.box((X + .04, 1.14, 1.00), (.03, .015, .06), GALV); p.box((X + .030, 1.80, 1.35), (.005, .12, .16), SIGN); p.box((X + .24, .09, 1.35), (.20, .09, .50), CONC)
    solid(p, sh, (0, 1.50, -Z - .20), (.42, .40, .20), GALV2, .02, 1); p.box((0, 1.50, -Z - .404), (.32, .30, .004), DARK); solid(p, sh, (X + .09, 1.55, -.70), (.09, .50, .75), DOOR, .02, 1)
    for i, z in enumerate((-1.20, -.70, -.20)): p.box((X + .182, 1.78, z), (.004, .15, .17), PANE); p.box((X + .182, 1.40, z), (.004, .04, .04), (ROOF, SIGN, RED)[i])
    p.box((X + .06, 2.42, 1.35), (.06, .05, .10), DARK); p.box((X + .06, 2.362, 1.35), (.05, .008, .08), LAMP); p.box((0, H + .33, 0), (.06, .06, .04), GALV2)
    T.point('board', (X + .186, 1.55, -.70), 'the board on its wall'); return done(out, T, p, 2800, (0, 1.25, 0), (1.25, 1.3, 2.4), sh, lift(p, T, (0, H + .43, 0)))

ALU, ALU2 = (176, 182, 186), (148, 155, 160)
def reel(out, mod):
    """As the big reel of power wire, and it goes on the same trailer."""
    p = Part('body'); R, W = goods.REEL_R, goods.REEL_W; goods.big_reel(p, (0, R, 0), True, (ALU, ALU2), STEEL); T = Thing('lp_hv_reel', 'Reel of High-Voltage Wire, 1000 m', 'For the towers. Goes on the shaft of the wire trailer.')
    for s in (1, -1):
        for e in (1, -1): p.prism([(e * .22, 0), (e * .58, 0), (e * .46, .21)], s * (W - .03) - .05, s * (W - .03) + .05, WOOD)
    top = (0, 2 * R - .02, 0); eye(p, top, .07); p.box((0, R + .92, 0), (.03, .09, .03), STEEL); p.box((0, R + .85, 0), (W - .06, .02, .05), STEEL); T.point('shaft', (0, R, 0), 'middle of the reel, its shaft along x'); T.info.update(metres=1000, model='lp_trailer_reel_hv.mesh')
    q = Part('body'); goods.big_reel(q, (0, 0, 0), True, (ALU, ALU2), STEEL); write_mesh(f'{mod}/lp_trailer_reel_hv.mesh', [q])
    return write(out, T, p, 780, (0, R, 0), (W, R, R), [(V(W, .70, .70), V(0, R, 0)), (V(W, .16, .5), V(0, .16, 0)), (V(W, R - .02, .28), V(0, R, 0))], [('lifting eye', 'left', V(*top))])

def make(out, mod):
    q = Part('body'); goods.line(q, ALU2); write_mesh(f'{mod}/lp_hv_wire.mesh', [q])
    return [source(out), switch(out, mod), breaker(out), transformer(out), dead_end(out), bus(out), house(out), reel(out, mod)]
