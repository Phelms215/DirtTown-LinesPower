"""What Planner shows of a planned line: each thing twice, as thin bright bars and with see-through faces. models.py calls it.
Metres, +x left, +y up, +z forward, as the thing stands. A pole's foot is DEEP in the ground, a transformer hangs with its origin at 0."""
import math
from meshkit import Part, write_mesh
import tomllib
import goods, things, towers

DEEP = 1.8                                                                      # RIGHT_DEPTH in src/line/pole.h
COLOR = 0xC77700                                                                # COLOR in src/net/layout.h. test/plan.cpp compares both
def bright(c):                                                                  # as Planner makes a section's colour glow: Bright() in its src/plan/mesh.cpp
    v = [c >> 16 & 255, c >> 8 & 255, c & 255]; m = max(v + [1]); return tuple(int(min(255, x / m * 230 + 25)) for x in v)

class Holo:
    def __init__(self): self.bars, self.faces, self.c = Part('body'), Part('body'), bright(COLOR)
    def bar(self, a, b, r=.02): self.bars.tube(a, b, r, self.c, 6)
    def path(self, pts, r=.02, closed=False):
        for a, b in zip(pts, pts[1:] + (pts[:1] if closed else [])): self.bar(a, b, r)
    def face(self, *p):                                                         # seen from both sides
        for i in range(1, len(p) - 1): self.faces.tris += [(p[0], p[i], p[i + 1], self.c), (p[0], p[i + 1], p[i], self.c)]
    def box(self, x0, x1, y0, y1, z0, z1, r=.02, solid=True):
        for y in (y0, y1): self.path([(x0, y, z0), (x1, y, z0), (x1, y, z1), (x0, y, z1)], r, True)
        for x in (x0, x1):
            for z in (z0, z1): self.bar((x, y0, z), (x, y1, z), r)
        if not solid: return
        for x in (x0, x1): self.face((x, y0, z0), (x, y0, z1), (x, y1, z1), (x, y1, z0))
        for z in (z0, z1): self.face((x0, y0, z), (x1, y0, z), (x1, y1, z), (x0, y1, z))
        self.face((x0, y1, z0), (x0, y1, z1), (x1, y1, z1), (x1, y1, z0))
    def drum(self, x, z, y0, y1, r0, r1, bar=.02, n=8, bars=4):                 # upright, r0 at its foot
        ring = lambda y, r: [(x + r * math.cos(2 * math.pi * i / n), y, z + r * math.sin(2 * math.pi * i / n)) for i in range(n)]
        a, b = ring(y0, r0), ring(y1, r1); self.path(a, bar, True); self.path(b, bar, True); self.face(*b)
        for i in range(n): self.face(a[i], a[(i + 1) % n], b[(i + 1) % n], b[i])
        for i in range(0, n, n // bars): self.bar(a[i], b[i], bar)
    def mast(self, at):                                                         # on a wall at +x: the meter, and the pipe the cable is tied to
        x, y, z = at; self.bar((x - .07, 1.6, z), (x - .07, y + .4, z), .035); self.box(x - .17, x - .04, 1.26, 1.64, z - .14, z + .14, .012); self.bar((x - .1, y, z), (x, y, z), .03)

def pole():
    h, T = Holo(), things; at = lambda up, x, front: (-x, up - DEEP, front)     # stood up, a pole's +x looks to the other side
    h.drum(0, 0, -DEEP, T.PL - DEEP, T.R0, T.R1, .014); x, z = 1.25, T.ARM_F; y = T.ARM - DEEP; h.box(-x, x, y - .06, y + .06, z - .05, z + .05, .014)
    for s in (1, -1): h.bar(at(T.ARM - .75, s * .02, .135), at(T.ARM - .03, s * .62, T.ARM_F + .06), .016)
    for p in T.PINS: q = at(T.ARM + .06, p, T.ARM_F); h.drum(q[0], q[2], q[1], q[1] + goods.INS_GROOVE + .03, .05, .035, .008, 6, 3)
    return h
def transformer(T):                                                             # stands on its own foot; the pole is behind it, at -z
    h = Holo(); h.drum(0, 0, 0, .9, .25, .25, .016); h.box(-.05, .05, .16, .84, -.355, -.24, .012)
    for n in ('high_1', 'high_2'): x, y, z = T.points[n][1]; h.drum(x, z, .9, y, .05, .03, .01, 6, 3)
    h.bar((0, .9, 0), T.points['eye'][1], .02); return h
def supply(T):
    h = Holo(); h.box(-1.2, 1.2, .1, 2.19, -.8, .8, .025); h.box(-1.35, 1.35, 0, .1, -.95, .95, .025)
    for i in (1, 2, 3): x, y, z = T.points['high_%d' % i][1]; h.drum(x, z, 2.19, y, .08, .03, .014, 6, 3)
    for x in (-.6, .6): h.path([(x - .55, .2, .81), (x + .55, .2, .81), (x + .55, 1.9, .81), (x - .55, 1.9, .81)], .014, True)
    return h
def generator(T):
    h = Holo(); h.box(-.52, .52, .18, 1.42, -1.25, 1.25, .02); h.box(-.55, .55, 0, .18, -1.3, 1.3, .02); x, y, z = T.points['exhaust'][1]; h.drum(x, z, 1.42, y, .05, .05, .014, 6, 3)
    for i in (1, 2, 3): x, y, z = T.points['plug_%d' % i][1]; h.bar((x - .08, y, z), (x, y, z), .03)
    return h
def building(T, doors, r):
    h = Holo(); W, L, H, top = (T.info[k] for k in ('half_wide', 'half_deep', 'eaves', 'ridge')); h.box(-W, W, 0, H, -L, L, r, False)
    for s in (1, -1):
        h.path([(s * W, H, -L), (s * W, top, 0), (s * W, H, L)], r); h.face((s * W, 0, -L), (s * W, 0, L), (s * W, H, L), (s * W, top, 0), (s * W, H, -L))
        h.face((-W, 0, s * L), (W, 0, s * L), (W, H, s * L), (-W, H, s * L)); h.face((-W, H, s * L), (W, H, s * L), (W, top, 0), (-W, top, 0))
    h.bar((-W, top, 0), (W, top, 0), r)
    for x, w, y in doors: h.path([(x - w, 0, L + .02), (x - w, y, L + .02), (x + w, y, L + .02), (x + w, 0, L + .02)], r * .7)
    h.mast(T.points['service'][1]); return h

def tower():                                                                    # a planned one stands on the ground, its arms to +x and -x
    h, y = Holo(), 0
    for _, _, L, h0, h1, _, _ in towers.SECTIONS:
        lo, hi = ([(s * w, y + q, t * w) for s, t in ((1, 1), (1, -1), (-1, -1), (-1, 1))] for w, q in ((h0, 0), (h1, L))); h.path(lo, .03, True); h.path(hi, .03, True); n = 2
        at = lambda i, k: tuple(a + (b - a) * k / n for a, b in zip(lo[i], hi[i]))
        for i in range(4):
            j = (i + 1) % 4; h.bar(lo[i], hi[i], .04); h.face(lo[i], lo[j], hi[j], hi[i])
            for k in range(n): h.bar(at(i, k), at(j, k + 1), .018); h.bar(at(j, k), at(i, k + 1), .018)
        y += L
    for s in (1, -1):
        for z in (towers.HW, -towers.HW): h.path([(0, y + towers.B0, z), (s * 1.2, y + towers.B0, z), (s * towers.ARM, y + .55, z * .4), (s * towers.ARM, y + towers.B1, z * .4), (0, y + towers.B1, z)], .025); h.face((0, y + towers.B0, z), (s * 1.2, y + towers.B0, z), (s * towers.ARM, y + .55, z * .4), (s * towers.ARM, y + towers.B1, z * .4), (0, y + towers.B1, z))
    for x in towers.PINS: h.drum(x, 0, y + towers.B1, y + towers.SHOE, .13, .10, .014, 6, 3)
    return h

STATION = ('source', 'switch', 'breaker', 'transformer', 'frame', 'bus', 'house')
def station(store, T):                                                          # a piece of a substation, drawn as the boxes it is made of
    h = Holo()
    for s in tomllib.load(open(f'{store}/{T.item}.toml', 'rb'))['body'][0]['shape']: lo, hi = ([c + k * q for c, q in zip(s['at'], s['box'])] for k in (-1, 1)); h.box(lo[0], hi[0], lo[1], hi[1], lo[2], hi[2], .016)
    return h

def road_light(T):                                                            # the road runs along z, its arm goes out to +x
    h = Holo(); h.box(-.55, .55, 0, .3, -.55, .55, .02); h.drum(0, 0, .3, 6.55, .09, .055, .014); x, y, _ = T.points['shine_1'][1]; h.path([(0, 6.43, 0), (1.40, 6.79, 0)], .03); h.path([(0, 5.93, 0), (.95, 6.60, 0)], .022); h.box(x - .36, x + .36, y, y + .13, -.14, .14, .014); return h

def make(out, made, store):
    T = {t.item: t for t in made}
    for name, h in dict(pole=pole(), tower=tower(), transformer=transformer(T['lp_transformer']), supply=supply(T['lp_supply']), generator=generator(T['lp_generator']), road_light=road_light(T['lp_road_light']),
                        house=building(T['lp_house'], [(0, .48, 2.25)], .035), workshop=building(T['lp_workshop'], [(-2.6, 1.9, 3.5), (2, .5, 2.3)], .045), **{'hv_' + n: station(store, T['lp_hv_' + n]) for n in STATION}).items():
        write_mesh(f'{out}/lp_plan_{name}.mesh', [h.bars]); write_mesh(f'{out}/lp_plan_{name}_solid.mesh', [h.faces])
def figures(): return '\n[plan]                        # lp_plan_*.mesh. deep: m of a planned pole that are in the ground; color: 0xRRGGBB of its section\ndeep = %g\ncolor = %d\n' % (DEEP, COLOR)
