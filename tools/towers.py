"""The steel tower in four sections, and the flatbed that hauls them. models.py calls it. +x left, +y up, +z forward, the ground at y = 0.
A section lies along z, its top to +z: a tapered peg there goes into the socket under the next one. The crossarm lies as it stands, along z."""
import math
import numpy as np
import goods
from goods import V, GALV, STEEL, GLASS, WOOD, DARK, YELLOW, eye
from kit import box, RED, LAMP, BLACK
from meshkit import Part
from things import Thing, write
from trailers import Trailer, finish, jack, tyre, WR

GALV2 = (138, 146, 152)
def rod(p, a, b, w, col, n=4): p.tube(a, b, w, col, n)
def lattice(p, A, B, n, w):
    """A four-sided column from the four points A to the four points B, in n panels."""
    A, B = [V(*q) for q in A], [V(*q) for q in B]; at = lambda i, k: A[i] + (B[i] - A[i]) * k / n
    for i in range(4): rod(p, A[i], B[i], w, GALV)
    for i in range(4):
        j = (i + 1) % 4
        for k in range(n):
            rod(p, at(i, k), at(j, k + 1), w * .55, GALV2, 3); rod(p, at(j, k), at(i, k + 1), w * .55, GALV2, 3)
            if k: rod(p, at(i, k), at(j, k), w * .55, GALV2, 3)
def socket(p, sh, f, corners):
    """A square sleeve that the peg goes up into. f takes two offsets across it and a height in it to a place."""
    for a, b in ((1, 0), (-1, 0), (0, 1), (0, -1)):
        lo, hi = f(a * .32 - (b != 0) * .36, b * .32 - (a != 0) * .36, 0), f(a * .32 + (b != 0) * .36, b * .32 + (a != 0) * .36, .50)
        c, d = (lo + hi) / 2, np.maximum(np.abs(hi - lo) / 2, np.abs(f(abs(a) * .04, abs(b) * .04, 0) - f(0, 0, 0))); p.box(c, d, YELLOW); sh.append((d, c))
    for c in corners: rod(p, c, min((f(x * .34, y * .34, .06) for x in (1, -1) for y in (1, -1)), key=lambda v: np.linalg.norm(v - c)), .045, GALV2)

def ties(T, rows):                                                              # where the mod hooks on: the lifting eye, and left front, left rear, right front, right rear
    T.point('eye', rows[0][2], 'the lifting eye')
    for i, r in enumerate(rows[1:5], 1): T.point('tie_%d' % i, r[2], 'a tie-down goes on here')
PLATE = .10                                                                     # half of the square plate at each corner, where two sections meet
SECTIONS = (('base', 'Tower Section 1, Base', 6.0, 1.15, .90, 1100, 1.2), ('middle', 'Tower Section 2, Middle', 6.0, .90, .64, 800, 0), ('top', 'Tower Section 3, Top', 5.0, .64, .42, 500, 0))
def section(out, name, title, L, h0, h1, kg, stub):
    """h0 and h1 are half its width at the foot and at the top, stub the legs below its foot, that go into the ground."""
    T = Thing('lp_tower_' + name, title, 'Goes on the tower in its turn: base, middle, top, crossarm.' if name != 'base' else 'The first of four. Its legs go into the ground.')
    p = Part('body'); sh = []; Y = h0 + PLATE + .04; z0 = -(L + stub) / 2 + stub; z1 = z0 + L
    ring = lambda z, h: [V(-h, Y - h, z), V(h, Y - h, z), V(h, Y + h, z), V(-h, Y + h, z)]
    lattice(p, ring(z0, h0), ring(z1, h1), max(3, round(L / 1.25)), .06)
    for z, h in ((z0 + .02, h0), (z1 - .02, h1)):
        R = ring(z, h)
        for a, b in zip(R, R[1:] + R[:1]): rod(p, a, b, .045, GALV2)
        for c in R: p.box(c, (PLATE, PLATE, .02), GALV2); sh.append(((PLATE, PLATE, .02), c))
    for sx in (1, -1):                                                          # the legs, each as short straight boxes that step in with the taper
        for sy in (1, -1):
            for k in range(3): h = h0 + (h1 - h0) * (k + .5) / 3; sh.append(((.055, .055, L / 6 - .02), V(sx * h, Y + sy * h, z0 + L * (k + .5) / 3)))
            if stub: rod(p, (sx * h0, Y + sy * h0, z0 - stub + .02), (sx * h0, Y + sy * h0, z0), .07, GALV); p.box((sx * h0, Y + sy * h0, z0 - stub + .02), (PLATE, PLATE, .02), GALV2); sh.append(((.07, .07, stub / 2 - .02), V(sx * h0, Y + sy * h0, z0 - stub / 2)))
    for r, a, b in ((.25, 0, .22), (.18, .22, .40), (.10, .40, .52)): sh.append(((r, r, (b - a) / 2), V(0, Y, z1 + (a + b) / 2)))      # the peg
    q = lambda r, z: [V(-r, Y - r, z), V(r, Y - r, z), V(r, Y + r, z), V(-r, Y + r, z)]
    lo, mi, hi = q(.25, z1), q(.25, z1 + .14), q(.09, z1 + .52)
    for a, b in ((lo, mi), (mi, hi)):
        for i in range(4): j = (i + 1) % 4; p.quad(a[i], a[j], b[j], b[i], YELLOW)
    p.quad(*hi, YELLOW)
    for i in range(4): rod(p, ring(z1 - .02, h1)[i], q(.24, z1 + .02)[i], .045, GALV2)
    if not stub: socket(p, sh, lambda x, y, d: V(x, Y + y, z0 + d), ring(z0 + .02, h0))
    top = V(0, Y, z1 + .56); eye(p, top, .08); E = [('lifting eye', 'front', top)]
    for s, n in ((1, 'left'), (-1, 'right')):                                   # where it is chained down on the flatbed
        for z, e in ((z0 + L * .75, 'front'), (z0 + L * .25, 'rear')): h = h0 + (h1 - h0) * (z - z0) / L; E.append(('%s %s leg' % (n, e), n, V(s * (h + .09), Y - h, z), (0, 0, 1)))
    P = T.point; P('foot', (0, Y, z0), 'the middle of its foot. The base: level with the ground'); P('head', (0, Y, z1), 'the foot of the next section comes here')
    P('under_rear', (0, Y - h0 - PLATE, z0 - stub), 'what it lies on, at the foot'); P('under_front', (0, Y - h1 - PLATE, z1), 'what it lies on, at the top')
    P('over_rear', (0, Y + h0 + PLATE, z0), 'what lies on it, at the foot'); P('over_front', (0, Y + h1 + PLATE, z1), 'what lies on it, at the top')
    mid = (z0 - stub + z1) / 2 - .15; T.info.update(half_wide=h0 + PLATE, tall=L, kg=kg); P('middle', (0, Y, mid), 'where its weight is'); ties(T, E)
    return write(out, T, p, kg, (0, Y, mid), (h0, h0, (L + stub) / 2), sh, E, 2 * Y)

HW, B0, B1, ARM, PINS, SHOE = .42, .055, .83, 4.8, (-4.5, 0, 4.5), 2.16
def arm(out):
    """Its insulators stand on it, with an open shoe each: the wires lie in those, along x."""
    T = Thing('lp_tower_arm', 'Tower Section 4, Crossarm', 'The last one. Carries the three wires, its long side across the line.'); p = Part('body'); sh = []
    sect = lambda z, lo, w: [V(-w, lo, z), V(w, lo, z), V(w, B1, z), V(-w, B1, z)]; lattice(p, sect(-1.2, B0, HW), sect(1.2, B0, HW), 2, .05)
    for s in (1, -1): lattice(p, sect(s * 1.2, B0, HW), sect(s * ARM, .55, .16), 4, .045); sh += [((.36, .39, .28), V(0, .44, s * .90)), ((.34, .28, .85), V(0, .54, s * 2.05)), ((.22, .17, .95), V(0, .66, s * 3.85))]
    sh += [((.05, .39, .62), V(s * .40, .44, 0)) for s in (1, -1)] + [((.36, .04, .62), V(0, B1 - .04, 0))]
    for sx in (1, -1):
        for sz in (1, -1): p.box((sx * HW, .02, sz * HW), (PLATE, .02, PLATE), GALV2); sh.append(((PLATE, .02, PLATE), V(sx * HW, .02, sz * HW)))
    socket(p, sh, lambda x, y, d: V(x, d + .02, y), [V(sx * HW, .06, sz * HW) for sx in (1, -1) for sz in (1, -1)])
    for i, z in enumerate(PINS, 1):
        p.box((0, B1 + .02, z), (.17, .02, .17), GALV2); q = B1 + .04; p.tube((0, q, z), (0, q + .12, z), .075, GALV2, 12); p.tube((0, q + .10, z), (0, q + 1.20, z), .045, GLASS, 12)
        for k in range(8): h = q + .17 + k * .125; p.tube((0, h, z), (0, h + .05, z), .13, GLASS, 14, .06)
        h = q + 1.22; p.box((0, h, z), (.17, .02, .07), GALV); sh += [((.10, .60, .10), V(0, q + .60, z)), ((.17, .02, .07), V(0, h, z))]
        for s in (1, -1): p.box((0, h + .058, z + s * .055), (.165, .05, .010), GALV2); sh.append(((.17, .05, .010), V(0, h + .06, z + s * .055)))
        T.point('pin_%d' % i, (0, SHOE, z), 'a wire lies here, along x')
    T.point('roller', (0, B1, 1.0), 'a roller stands here while a wire is pulled')
    top = V(0, B1 + 1.10, .20); eye(p, top, .07); rod(p, (0, B1 + .02, .20), top, .03, GALV2); E = [('lifting eye', 'front', top)]
    for y, n in ((B0, 'lower'), (B1 + .05, 'upper')):                             # hauled on its side these two are its left and its right
        for z, e in ((1.0, 'front'), (-1.0, 'rear')): E.append(('%s %s beam' % (n, e), e, V(0, y, z), (0, 0, 1)))
    P = T.point; P('foot', (0, 0, 0), 'the middle of its foot'); P('under_rear', (-HW - .05, .62, -1.2), 'it is hauled on its side: what it lies on then'); P('under_front', (-HW - .05, .62, 1.2), 'the same, at its other end')
    T.info.update(half_wide=.9, tall=SHOE, kg=600); P('middle', (0, .62, .20), 'where its weight is'); ties(T, E); return write(out, T, p, 600, (0, .62, .20), (.5, .6, 3.0), sh, E, 1.0)

# ---- nine metres of deck. Two of the sections fit: a big one on the deck, and a smaller one on top of that
DK0, DK1, DW, DECK = -4.4, 4.6, 1.25, .99
def flatbed(out):
    TRK, AXZ = 2.10, .46; T = Trailer('lp_flatbed', 'Tower Flatbed', 'Carries two sections of a tower: base and crossarm, or middle and top. Bring them close with a crane.')
    DM, DH = (DK0 + DK1) / 2, (DK1 - DK0) / 2; p = Part('body')
    p.tube((-.025, .56, 7.0), (.025, .56, 7.0), .075, STEEL, 16); p.cbox((0, .60, 6.30), (.055, .055, .64), YELLOW, .01, 2); p.cbox((0, .66, 5.10), (.11, .11, .62), YELLOW, .02, 2)
    for s in (1, -1): p.cbox((s * .50, .74, DM), (.05, .12, DH - .02), YELLOW, .015, 2); p.tube((s * .48, .72, 4.45), (s * .09, .64, 5.62), .05, YELLOW, 10)
    for i in range(18): p.box((0, .955, DK0 + .25 + i * .5), (DW - .07, .035, .235), WOOD)
    TIES = (-3.4, -1.2, 1.4, 3.6)
    for s in (1, -1):
        p.box((s * (DW - .035), .93, DM), (.033, .068, DH), YELLOW)
        for z in TIES: p.tube((s * (DW - .10), .985, z), (s * (DW - .10), 1.008, z), .05, STEEL, 12)
    for z in (-3.9, -2.2, 2.0, 3.9): p.box((0, .885, z), (DW - .08, .030, .05), DARK)
    p.box((0, .93, DK0 - .02), (DW, .068, .018), YELLOW); p.cbox((0, 1.27, DK1 + .03), (DW, .30, .028), DARK, .01, 0)
    for z in (-AXZ, AXZ): p.tube((-TRK / 2 + .05, WR, z), (TRK / 2 - .05, WR, z), .05, BLACK, 12)
    for s in (1, -1): p.box((s * .60, .52, 0), (.045, .09, .62), DARK); p.box((s * 1.0, .93, DK0 - .044), (.12, .04, .005), RED); p.box((s * .72, .93, DK0 - .044), (.08, .04, .005), LAMP)
    sh = [box((DW, .06, DH), (0, .93, DM)), box((DW, .30, .03), (0, 1.27, DK1 + .03)), box((.11, .11, .62), (0, .66, 5.10)), box((.55, .12, DH - .1), (0, .75, DM))]
    j = jack(p, 5.35, .90); W = [('wheel_fr', -1, AXZ), ('wheel_fl', 1, AXZ), ('wheel_rr', -1, -AXZ), ('wheel_rl', 1, -AXZ)]
    T.point('deck', (0, DECK, .05), 'the middle of its deck, on the wood'); T.info.update(half_wide=DW, half_long=DH); TD = tuple((DW - .10, 1.02, z) for z in (3.6, -3.4))
    for i, (s, q) in enumerate(((s, q) for s in (1, -1) for q in TD), 1): T.point('tie_%d' % i, (s * q[0], q[1], q[2]), 'a tie-down goes on here')
    return finish(out, T, [p, j] + [tyre(n, s * TRK / 2, z) for n, s, z in W], [w[0] for w in W], 1900, (0, .75, .35), 1500, sh, 7.0, 5.35, TRK, (('front_axle', AXZ), ('rear_axle', -AXZ)), 550, 6000, TD, '[0.96, 0.77, 0.16]')

def make(out): return [section(out, *s) for s in SECTIONS] + [arm(out), flatbed(out)]
