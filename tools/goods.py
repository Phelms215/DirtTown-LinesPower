"""The plain models that the mod's own code draws: insulator, transformer on its pole, hand things, rollers, reels, meter and panel.
models.py calls it. Metres; +x left, +y up, +z forward (away from whoever holds it)."""
import math
import numpy as np
from meshkit import Part, write_mesh
V = lambda *a: np.array(a, float)
POLE, CREO, GALV, STEEL, GLASS, WOOD = (124, 92, 62), (92, 68, 48), (158, 166, 172), (178, 184, 188), (150, 96, 66), (166, 124, 78)
DARK, BLACK, GREY, PALE, WHITE = (52, 57, 62), (28, 30, 33), (150, 156, 160), (222, 224, 220), (236, 236, 232)
YELLOW, RED, ORANGE, GREEN, CONC, CANVAS = (246, 196, 40), (186, 40, 32), (236, 112, 26), (62, 98, 74), (168, 166, 160), (150, 128, 86)
WIRE, WIRE2, GUIDE, GUIDE2 = (70, 74, 80), (108, 113, 120), (226, 112, 20), (250, 160, 60)
GLASS_OFF, GLASS_ON = (62, 78, 92), (255, 226, 128)

def eye(p, at, r=.07): at = V(*at); p.tube(at - (.012, 0, 0), at + (.012, 0, 0), r, STEEL, 16); p.tube(at - (.013, 0, 0), at + (.013, 0, 0), r * .5, DARK, 12)
def taper(p, a, b, r0, r1, col, n=16, steps=1):
    a, b = V(*a), V(*b)
    for i in range(steps): p.tube(a + (b - a) * i / steps, a + (b - a) * (i + 1) / steps, r0 + (r1 - r0) * i / steps, col, n, r0 + (r1 - r0) * (i + 1) / steps)

INS_GROOVE = .185
def insulator(p, at=(0, 0, 0)):
    """Its foot at 0 on the crossarm, its bolt down through it; the wire lies in the groove."""
    at = V(*at)
    for a, b, r0, c, r1 in ((-.165, .08, .0125, STEEL, .0125), (-.145, -.125, .026, STEEL, .026), (.0, .012, .030, STEEL, .030), (.045, .125, .066, GLASS, .046), (.125, .170, .040, GLASS, .052), (.170, .195, .034, GLASS, .034), (.195, .225, .050, GLASS, .040)):
        p.tube(at + (0, a, 0), at + (0, b, 0), r0, c, 16, r1)
def insulator_box(p, at=(0, 0, 0)):
    """An open box of twelve, its foot at 0, 54 x 30 x 40 cm. Carried by its two grips."""
    at = V(*at); B = lambda a, h, c: p.box(at + a, h, c); B((0, .01, 0), (.27, .01, .20), WOOD)
    for s in (1, -1):
        B((s * .262, .15, 0), (.008, .14, .20), WOOD); B((0, .13, s * .192), (.254, .12, .008), WOOD); B((0, .27, s * .192), (.254, .012, .010), (196, 152, 96)); p.tube(at + (s * .285, .22, -.07), at + (s * .285, .22, .07), .011, DARK, 8)
        for e in (1, -1): p.tube(at + (s * .27, .22, e * .07), at + (s * .285, .22, e * .07), .009, DARK, 6)
    B((0, .06, 0), (.252, .04, .182), (206, 190, 150))
    for i in range(4):
        for k in range(3): a = at + (-.186 + i * .124, .118, -.12 + k * .12); [p.tube(a + (0, y0, 0), a + (0, y1, 0), r0, GLASS, 12, r1) for y0, y1, r0, r1 in ((0, .08, .056, .044), (.08, .125, .038, .050), (.125, .15, .044, .036))]

TR_MID, TR_AWAY, TR_EYE = .50, .50, .92
def transformer(p, c):
    """c: the can's middle. Its back is -z; the pole's middle line is TR_AWAY behind it."""
    T = lambda a, b, r, col, n=20, r2=None: p.tube(c + a, c + b, r, col, n, r2); B = lambda a, h, col: p.box(c + a, h, col); TANK = (134, 146, 148)
    T((0, -.50, 0), (0, -.44, 0), .24, DARK); T((0, -.45, 0), (0, .42, 0), .27, TANK, 26); T((0, .42, 0), (0, .46, 0), .285, GREY, 26); T((0, .46, 0), (0, .49, 0), .285, GREY, 26, .16)
    for y in (-.36, .34): T((0, y - .012, 0), (0, y + .012, 0), .276, GREY, 26)
    for x in (.12, -.12): T((x, .46, .05), (x, .50, .05), .045, STEEL, 12); [T((x, .50 + k * .05, .05), (x, .55 + k * .05, .05), .055, GLASS, 14, .034) for k in range(4)]; T((x, .70, .05), (x, .755, .05), .014, STEEL, 8)
    for x in (.09, 0, -.09): T((x, .22, .25), (x, .22, .30), .030, GLASS, 12); T((x, .22, .30), (x, .22, .335), .012, STEEL, 8)
    for y in (.25, -.25): B((0, y, -.300), (.045, .035, .045), GREY); B((0, y, -.350), (.045, .055, .005), STEEL)                                 # the two lugs that lie against the bracket
    for s in (1, -1): T((s * .24, .44, 0), (s * .24, .84, 0), .014, STEEL, 10); T((s * .24, .84, 0), (s * .05, .86, 0), .014, STEEL, 10); B((s * .24, .47, 0), (.025, .03, .03), STEEL)       # the bail over its posts
    T((-.05, .86, 0), (.05, .86, 0), .018, STEEL, 10); eye(p, c + (0, TR_EYE, 0), .055)
    T((.31, .13, 0), (.31, .46, 0), .022, (206, 176, 120), 12); T((.31, .11, 0), (.31, .15, 0), .028, STEEL, 12); T((.31, .44, 0), (.31, .48, 0), .028, STEEL, 12); B((.285, .30, 0), (.03, .02, .02), GLASS)        # its fuse
    B((0, -.08, .268), (.07, .05, .006), YELLOW); [B((-.03 + k * .03, -.08, .275), (.006, .028, .002), DARK) for k in range(3)]
def bolt(p):                                                                    # its head at 0, its shaft back along -z
    p.tube((0, 0, 0), (0, 0, .014), .017, STEEL, 6); p.tube((0, 0, -.003), (0, 0, 0), .024, GALV, 14); p.tube((0, 0, -.09), (0, 0, 0), .008, STEEL, 8)

# ---- in the hands. 0 is the middle of the grip
def drill(p):
    B, C = p.box, p.cbox; C((0, -.005, 0), (.018, .068, .023), DARK, .008, 1); C((0, -.092, .005), (.036, .028, .054), BLACK, .008, 1); C((0, .088, .012), (.033, .037, .095), YELLOW, .014, 2)
    p.tube((0, .088, .105), (0, .088, .150), .024, DARK, 14, .018); B((0, .035, .030), (.008, .014, .008), RED); [B((s * .0335, .088, -.02), (.0012, .018, .05), DARK) for s in (1, -1)]
    p.tube((0, .125, -.045), (0, .146, -.045), .005, STEEL, 6); p.tube((0, .125, -.005), (0, .146, -.005), .005, STEEL, 6); p.tube((0, .146, -.048), (0, .146, -.002), .005, STEEL, 6)          # a loop to hang it by
def drill_bit(p):                                                               # it turns about z through y = 0.088
    p.tube((0, .088, .150), (0, .088, .185), .008, STEEL, 6); p.tube((0, .088, .185), (0, .088, .235), .015, (84, 88, 94), 12)
def cutters(p, spread=8.5):
    """Cable cutters with two long handles, 55 cm long. A hand on each; 0 is near the grips."""
    piv = V(0, 0, .30); a0 = math.radians(spread)
    for s in (1, -1):
        at = lambda t, x: piv + V(s * (x * math.cos(a0) + t * math.sin(a0)), 0, -t * math.cos(a0) + x * math.sin(a0) * 0)
        p.tube(at(.05, .012), at(.30, .030), .010, RED, 10); p.tube(at(.29, .030), at(.44, .034), .015, BLACK, 10)
        q = [piv + V(-s * x, 0, z) for x, z in ((.0, -.05), (.030, -.02), (.034, .05), (.018, .115), (.006, .10), (.010, .05))]; q = [v + V(-s * max(0, (v - piv)[2]) * math.tan(a0) * .55, .004 * s, 0) for v in q]
        for tri in ((0, 1, 2, 5), (5, 2, 3, 4)): L = [q[i] - (0, .006, 0) for i in tri]; U = [q[i] + (0, .006, 0) for i in tri]; p.convex([L, U] + [[L[i], L[(i + 1) % 4], U[(i + 1) % 4], U[i]] for i in range(4)], STEEL)
    p.tube(piv - (0, .017, 0), piv + (0, .017, 0), .018, DARK, 14)
def bag(p):
    """Bolts, splices and insulators' nuts. 0 is its grip; it hangs 27 cm down."""
    L = [(s * .05 * a, -.27, .07 * b) for s, a, b in ((-1, 1, -1), (1, 1, -1), (1, 1, 1), (-1, 1, 1))]; U = [(s * .06, -.09, .09 * b) for s, b in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
    p.convex([L, U] + [[L[i], L[(i + 1) % 4], U[(i + 1) % 4], U[i]] for i in range(4)], CANVAS); p.box((0, -.095, 0), (.064, .012, .094), WOOD); p.box((0, -.18, .0835), (.035, .04, .004), WOOD)
    for e in (1, -1): p.tube((0, -.09, e * .08), (0, 0, e * .045), .006, WOOD, 6)
    p.tube((0, 0, -.05), (0, 0, .05), .012, WOOD, 8)
    for dx, dz, h in ((-.025, -.04, .03), (.02, -.01, .04), (-.01, .035, .025), (.03, .05, .035)): p.tube((dx, -.085, dz), (dx, -.085 + h, dz), .007, STEEL, 6); p.tube((dx, -.085 + h, dz), (dx, -.078 + h, dz), .012, STEEL, 6)
def remote(p):
    """The boom's remote control: a box with six sticks, 34 cm wide, before the belly, a hand on each end's bar. 0 is the box's middle."""
    p.cbox((0, 0, 0), (.13, .055, .085), YELLOW, .018, 0); p.cbox((0, .058, .004), (.118, .006, .070), DARK, .01, 1); p.box((0, .02, .0855), (.08, .018, .001), BLACK)
    for i in range(6): x = -.09 + i * .036; p.tube((x, .062, .005), (x, .074, .005), .011, BLACK, 10); p.tube((x, .072, .005), (x, .108, .005), .0045, STEEL, 6); p.tube((x, .102, .005), (x, .122, .005), .0095, RED if i == 5 else BLACK, 10)
    p.tube((.095, .064, -.045), (.095, .078, -.045), .015, RED, 14); p.box((-.085, .066, -.045), (.022, .002, .010), (120, 200, 150)); p.tube((-.118, .05, .07), (-.118, .16, .07), .0045, BLACK, 6)
    for s in (1, -1):                                                           # the bars round its ends, and the strap's loops
        for a, b in (((s * .12, -.03, .070), (s * .168, -.03, .070)), ((s * .12, -.03, -.070), (s * .168, -.03, -.070)), ((s * .168, -.03, -.070), (s * .168, -.03, .070))): p.tube(a, b, .0105, BLACK, 10)
        p.tube((s * .10, .05, -.082), (s * .10, .082, -.092), .005, STEEL, 6)

# ---- the line's own things
def roller(p):
    """On the crossarm; its groove is at 0, 20 cm over the arm. The line runs along z."""
    for s in (1, -1): p.box((s * .055, -.095, 0), (.007, .105, .035), GALV)
    p.tube((-.045, -.06, 0), (-.015, -.06, 0), .075, STEEL, 20, .055); p.tube((.015, -.06, 0), (.045, -.06, 0), .055, STEEL, 20, .075); p.tube((-.016, -.06, 0), (.016, -.06, 0), .055, STEEL, 20); p.box((0, -.194, 0), (.075, .006, .06), GALV); p.tube((-.075, -.06, 0), (.075, -.06, 0), .011, CREO, 8)
def board(p):                                                                   # what the three wires hang on behind the guide line
    p.cbox((0, 0, -.30), (.34, .035, .06), YELLOW, .01, 1); [p.tube((s * .30, 0, -.28), (0, 0, .28), .022, STEEL, 8) for s in (1, -1)]; p.tube((0, 0, .22), (0, 0, .45), .035, STEEL, 10); [p.tube((x, 0, -.36), (x, 0, -.42), .018, STEEL, 8) for x in (-.28, 0, .28)]
def splice(p):                                                                  # over two ends of wire, along z
    p.tube((0, 0, -.13), (0, 0, .13), .0165, STEEL, 12); [p.tube((0, 0, s * .13), (0, 0, s * .15), .0165, STEEL, 12, .010) for s in (1, -1)]; [p.tube((0, 0, z - .008), (0, 0, z + .008), .0178, GALV, 6) for z in (-.10, -.06, -.02, .02, .06, .10)]
def splice_kit(p, at=(0, 0, 0)):
    """A tool box with three sleeves and the hand press for them, 38 x 22 x 17 cm, its handle along x on top. 0 is its middle."""
    at = V(*at); B = lambda a, h, c: p.box(at + a, h, c); p.cbox(at + (0, -.046, 0), (.190, .065, .084), ORANGE, .010); p.cbox(at + (0, .036, 0), (.190, .018, .084), DARK, .010)
    for s in (1, -1): B((s * .115, .012, .0845), (.018, .020, .0008), STEEL); p.box(at + (s * .075, .072, 0), (.008, .024, .011), DARK)          # clips, and what the handle sits on
    p.tube(at + (-.083, .098, 0), at + (.083, .098, 0), .0125, BLACK, 10)
    for i in range(3): p.tube(at + (-.055, -.030 - .026 * i, .0845), at + (.055, -.030 - .026 * i, .0845), .006, STEEL, 8)                        # what is in it, on its front
def line(p, col, n=6): p.tube((0, 0, -.5), (0, 0, .5), 1, col, n)                # one metre of radius and length: stretched to what it has to be

GUIDE_R, GUIDE_W, REEL_R, REEL_W = .27, .17, 1.02, .62                          # half their widths
def reel(p, at, kind, full=True):
    """One that is carried, its shaft along z, a hand on each end of the shaft."""
    at = V(*at); r, w = GUIDE_R, GUIDE_W; T = lambda a, b, q, c, n=26: p.tube(at + (0, 0, a), at + (0, 0, b), q, c, n); side, c1, c2 = (YELLOW, GUIDE, GUIDE2) if kind == 'guide' else (WOOD, WIRE, WIRE2)
    for s in (1, -1): T(s * (w - .022), s * w, r, side); T(s * w, s * (w + .008), .06, STEEL, 14); T(s * w, s * (w + .10), .014, BLACK, 10); [p.box(at + (.17 * math.cos(a), .17 * math.sin(a), s * (w + .002)), (.03, .03, .002), DARK) for a in (0, math.pi / 2, math.pi, -math.pi / 2)]
    T(-w + .02, w - .02, .09, side if kind == 'guide' else (196, 152, 96))
    if full:
        T(-w + .022, w - .022, .215, c1)
        for k in range(9): z = -w + .040 + k * (2 * w - .080) / 8; T(z - .010, z + .010, .222, c2)
def big_reel(p, at, full=True, wire=(WIRE, WIRE2), side=WOOD):
    """The wire trailer's: 1000 m, its shaft along x."""
    x, y, z = at; W, R = REEL_W, REEL_R
    for s in (1, -1):
        p.tube((x + s * (W - .06), y, z), (x + s * W, y, z), R, side, 36); p.tube((x + s * W, y, z), (x + s * (W + .012), y, z), .20, STEEL, 16); p.tube((x + s * (W + .010), y, z), (x + s * (W + .014), y, z), .045, DARK, 12)
        for k in range(6): t = k * math.pi / 3; p.tube((x + s * W, y + .72 * math.sin(t), z + .72 * math.cos(t)), (x + s * (W + .016), y + .72 * math.sin(t), z + .72 * math.cos(t)), .035, DARK, 8)
        for k in range(4): t = k * math.pi / 2 + .4; u, v = V(0, math.sin(t), math.cos(t)), V(0, math.cos(t), -math.sin(t)); c = V(x + s * (W + .003), y, z); q = [c + u * a + v * b for a, b in ((.24, -.03), (.62, -.03), (.62, .03), (.24, .03))]; o = V(s * .003, 0, 0); p.convex([q, [i + o for i in q]] + [[q[i], q[(i + 1) % 4], q[(i + 1) % 4] + o, q[i] + o] for i in range(4)], (142, 104, 64))      # boards that show it turning
    p.tube((x - W + .06, y, z), (x + W - .06, y, z), .42, (196, 152, 96), 24)
    if full:
        p.tube((x - W + .06, y, z), (x + W - .06, y, z), .84, wire[0], 32)
        for k in range(14): q = x - W + .11 + k * .078; p.tube((q - .018, y, z), (q + .018, y, z), .862, wire[1], 32)

def trailer_bar(p):
    """What the big reel turns on. It lies on the wire trailer, and goes through the reel before the crane lifts that on."""
    p.tube((-.84, 0, 0), (.90, 0, 0), .03, STEEL, 12); p.tube((.845, 0, 0), (.865, 0, 0), .20, GREY, 28)
    for k in range(4): t = k * math.pi / 2; p.tube((.84, .13 * math.sin(t), .13 * math.cos(t)), (.87, .13 * math.sin(t), .13 * math.cos(t)), .022, DARK, 8)

# ---- on a wall: 0 is on it, +x comes out of it
def meter(p):
    p.tube((0, 0, 0), (.025, 0, 0), .095, GALV, 22); p.tube((.025, 0, 0), (.085, 0, 0), .083, (196, 206, 208), 22, .076); p.tube((.085, 0, 0), (.095, 0, 0), .076, (206, 214, 216), 22, .060)
    p.box((.0958, .024, 0), (.0008, .014, .040), BLACK); [p.box((.097, .024, -.030 + k * .015), (.0006, .008, .005), PALE) for k in range(5)]; p.box((.0958, -.020, 0), (.0008, .004, .045), DARK); p.box((.097, -.020, .012), (.0006, .004, .004), RED)
PANEL_ROWS = [(.150 - k * .058, s * .055) for k in range(6) for s in (1, -1)]; PANEL_MAIN = (.225, 0)
def panel(p):
    """The house's breaker panel with its door swung open. The mod sets lp_panel_breaker.mesh in each of its places."""
    B = p.box; B((.006, 0, 0), (.006, .32, .19), GREY)
    for s in (1, -1): B((.05, 0, s * .185), (.045, .32, .005), GREY); B((.05, s * .315, 0), (.045, .005, .185), GREY)
    B((.050, 0, 0), (.004, .300, .172), (74, 80, 86)); [B((.0545, y, z), (.0008, .022, .040), BLACK) for y, z in PANEL_ROWS]; B((.0545, *PANEL_MAIN), (.0008, .034, .055), BLACK); [B((.0545, y, z + (.055 if z > 0 else -.055)), (.0008, .008, .012), PALE) for y, z in PANEL_ROWS]
    B((.275, 0, .200), (.175, .32, .006), GREY); B((.275, .02, .1935), (.12, .20, .0006), PALE); [B((.275, .18 - k * .05, .1927), (.10, .002, .0004), DARK) for k in range(8)]; [p.tube((.10, y - .03, .196), (.10, y + .03, .196), .009, STEEL, 8) for y in (-.22, .22)]; B((.43, 0, .210), (.010, .03, .006), DARK)
def breaker(p, k=1.0, col=RED):
    """A lever that points up and out: on. Off: turned -110 degrees about z."""
    p.tube((0, 0, -.030 * k), (0, 0, .030 * k), .020 * k, DARK, 12); a, b = V(.008 * k, .010 * k, 0), V(.055 * k, .085 * k, 0); p.tube(a, b, .010 * k, STEEL, 8); p.tube(a + (b - a) * .55, b + (b - a) * .15, .016 * k, col, 10)

# ---- the power hookup of a building. 0 is the middle of the box the game takes it for, +z comes out of the wall. src/net/mounts.cpp has the same sizes
BOX, BOX2, SEAM = (186, 192, 194), (162, 169, 172), (118, 125, 129)
HOOK = dict(house=(.15, .225, .10), shop=(.30, .45, .14), meter=(.45, .70, .195), main=(.30, .575, .1475), gutter=(.80, .10, .10))      # half sizes
def case(p, h, deep, ears=.03, hubs=()):
    """A steel box against the wall, deep m deep, on a back plate whose ears stick out above and below for its bolts. hubs: x and r of a pipe's seat on top."""
    x, y, z = h; p.box((0, 0, -z + .005), (x, y, .005), SEAM); p.box((0, 0, -z + .01 + (deep - .01) / 2), (x, y - ears, (deep - .01) / 2), BOX)
    for q, r in hubs: p.tube((q, y - ears, -z + .075), (q, y, -z + .075), r, GALV, 12)
    return -z + deep                                                            # where its front is
def door(p, x0, x1, y0, y1, f, latch=1):
    p.box(((x0 + x1) / 2, (y0 + y1) / 2, f + .005), ((x1 - x0) / 2, (y1 - y0) / 2, .005), BOX2); x = x1 - .03 if latch > 0 else x0 + .03; p.box((x, (y0 + y1) / 2, f + .015), (.010, .04, .006), DARK)
def glass_meter(p, x, y, f, r=.085):                                            # 8 cm deep on a front
    p.tube((x, y, f), (x, y, f + .02), r + .008, GALV, 20); p.tube((x, y, f + .02), (x, y, f + .066), r, (196, 206, 208), 20, r * .92); p.tube((x, y, f + .066), (x, y, f + .074), r * .92, (206, 214, 216), 20, r * .74)
    p.box((x, y + .024, f + .0745), (.040, .014, .0008), BLACK); [p.box((x - .030 + k * .015, y + .024, f + .0755), (.005, .008, .0006), PALE) for k in range(5)]; p.box((x, y - .020, f + .0745), (.045, .004, .0008), DARK)
def hookup_house(p): h = HOOK['house']; f = case(p, h, .12, hubs=[(0, .034)]); door(p, -.13, .13, -.18, -.02, f); glass_meter(p, 0, .055, f)
def hookup_shop(p):
    h = HOOK['shop']; f = case(p, h, .198, hubs=[(-.14, .048)]); p.box((-.14, 0, f + .002), (.13, .39, .002), BOX2); glass_meter(p, -.14, .19, f + .004); door(p, .04, .26, -.35, .35, f); p.box((.15, .25, f + .011), (.06, .03, .001), YELLOW)
def hookup_meter(p):
    h = HOOK['meter']; f = case(p, h, .30, hubs=[(-.10, .058)])
    for s in (1, -1): door(p, *sorted((s * .02, s * .42)), -.64, .64, f, -s)
    p.box((-.21, .28, f + .0115), (.12, .13, .0015), DARK); glass_meter(p, -.21, .28, f + .013, .080); p.box((.22, .42, f + .012), (.09, .05, .002), YELLOW); [p.box((.22, .42 + k * .025, f + .0145), (.07, .004, .0006), DARK) for k in (-1, 0, 1)]
def hookup_main(p):
    h = HOOK['main']; f = case(p, h, .28, hubs=[(0, .058)]); door(p, -.25, .25, -.50, .50, f); p.box((-.10, .36, f + .012), (.10, .05, .002), YELLOW); p.box((0, .02, f + .012), (.075, .15, .002), DARK)
def hookup_gutter(p):
    x, y, z = HOOK['gutter']; p.box((0, 0, -z + .005), (x, y * .5, .005), SEAM); p.box((0, 0, .003), (x - .04, y - .004, z - .007), BOX); p.box((0, 0, z - .002), (x - .06, y - .02, .002), BOX2)
    for q in (-.35, -.10): p.tube((q, y - .004, -z + .075), (q, y, -z + .075), .058, GALV, 12)
def hookup_cap(p):
    """The bent cap on a pipe that keeps the rain out, for a pipe of radius 1 that ends at 0, up +y. The cable comes in under its lip, at +z."""
    p.tube((0, -.6, 0), (0, .5, 0), 1.35, GALV, 14); P = [(-1.5, .5), (1.6, .5), (3.6, -.3), (3.9, .5), (2.4, 2.6), (.4, 3.2), (-1.1, 2.6)]; p.prism(P[:2] + P[3:], -1.5, 1.5, BOX2); p.prism([(1.6, .5), (3.5, .2), (3.9, .5)], -1.3, 1.3, DARK)
def hookup_strap(p): p.tube((0, 0, -.5), (0, 0, .5), 1.0, SEAM, 14)              # round a pipe, stretched as a line is

# where hands go and where a hook takes it, in the model's own frame. `hang`: the point on the hook; up and out: which of its directions then look up and away from the wall
HAND = {
    'lp_drill': dict(grip=[0, 0, 0], bit_axis=[0, .088, .235], hang=[0, .141, -.025], hang_up=[0, 1, 0], hang_out=[1, 0, 0], kg=2.2),
    'lp_cutters': dict(grip_left=[.088, 0, -.06], grip_right=[-.088, 0, -.06], cuts=[0, 0, .36], hang=[0, .0, .262], hang_up=[0, 0, 1], hang_out=[0, 1, 0], kg=3.0),
    'lp_bag': dict(grip=[0, 0, 0], hang=[0, -.012, 0], hang_up=[0, 1, 0], hang_out=[1, 0, 0], kg=5.0),
    'lp_remote': dict(grip_left=[.168, -.03, 0], grip_right=[-.168, -.03, 0], hang=[0, .082, -.092], hang_up=[0, 1, 0], hang_out=[0, 0, 1], kg=2.5),
}
def make(mod):
    def save(name, f, *a, **k): p = Part('body'); f(p, *a, **k); write_mesh(f'{mod}/{name}.mesh', [p]); return name
    n = [save('lp_insulator', insulator), save('lp_insulator_box', insulator_box), save('lp_bolt', bolt), save('lp_drill', drill), save('lp_drill_bit', drill_bit), save('lp_cutters', cutters), save('lp_cutters_shut', cutters, 2.5), save('lp_bag', bag), save('lp_remote', remote),
         save('lp_roller', roller), save('lp_board', board), save('lp_splice', splice), save('lp_splice_kit', splice_kit), save('lp_wire', line, (46, 48, 52)), save('lp_guide_line', line, (242, 128, 24)), save('lp_hook_line', line, (30, 32, 35), 8), save('lp_cable', line, (22, 24, 26)),
         save('lp_reel', reel, (0, 0, 0), 'wire'), save('lp_reel_empty', reel, (0, 0, 0), 'wire', False), save('lp_guide_reel', reel, (0, 0, 0), 'guide'), save('lp_guide_reel_empty', reel, (0, 0, 0), 'guide', False),
         save('lp_trailer_reel', big_reel, (0, 0, 0)), save('lp_trailer_reel_empty', big_reel, (0, 0, 0), False), save('lp_trailer_bar', trailer_bar), save('lp_meter', meter), save('lp_panel', panel), save('lp_breaker', breaker), save('lp_panel_breaker', breaker, .34, BLACK),
         *[save('lp_wall_' + n, f) for n, f in (('house', hookup_house), ('shop', hookup_shop), ('meter', hookup_meter), ('main', hookup_main), ('gutter', hookup_gutter), ('cap', hookup_cap), ('strap', hookup_strap))], save('lp_wall_pipe', line, GALV, 10)]
    return n
