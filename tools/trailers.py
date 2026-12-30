"""The pole trailer, the wire trailer and the generator's trailer, on the game's own hitch ([tow_eye]). models.py calls it."""
import math
import goods, things
from meshkit import Part, write_mesh
from kit import *
from trucks import save
V = lambda *a: np.array(a, float)
WR = .40                                                                        # a wheel's radius
class Trailer:
    def __init__(self, item, title, about): self.item, self.title, self.about, self.points, self.info, self.eyes = item, title, about, {}, {}, []
    def point(self, name, at, note, body='frame'): self.points[name] = (body, V(*at), note)

def tyre(name, x, z=0, w=.10):
    p = Part(name, (x, WR, z)); s = 1 if x > 0 else -1; T = lambda a, b, r, c, n: p.tube((x + a, WR, z), (x + b, WR, z), r, c, n)
    T(-w, w, WR - .012, BLACK, 32); T(s * (w - .03), s * (w + .008), .22, STEEL, 24); T(s * w, s * (w + .04), .07, DARK, 14)
    for k in range(6): t = k * math.pi / 3; y, q = WR + .14 * math.sin(t), z + .14 * math.cos(t); p.tube((x + s * w, y, q), (x + s * (w + .022), y, q), .016, DARK, 6)
    for k in range(24): t = k * math.pi / 12; y, q = WR + (WR - .012) * math.sin(t), z + (WR - .012) * math.cos(t); p.tube((x - w + .003, y, q), (x + w - .003, y, q), .014, TREAD, 5)
    return p
def jack(p, z, up=.95):
    p.tube((0, .48, z), (0, up - .05, z), .047, DARK, 12); j = Part('jack_leg', (0, .60, z), 'body'); j.tube((0, .12, z), (0, up, z), .032, STEEL, 12); j.cbox((0, .09, z), (.12, .03, .10), DARK, .01, 1)
    j.tube((0, up, z), (.13, up, z), .012, DARK, 8); j.tube((.13, up - .01, z), (.13, up + .07, z), .014, BLACK, 8); return j
def finish(out, T, parts, wheels, mass, com, roll, shapes, eye_z, jack_z, track, axles, pressure, brake, ties, color):
    write_mesh(f'{out}/{T.item}.mesh', parts)
    M = '# Written by tools/models.py: change it there. +x left, +y up, +z forward, the ground at y = 0.\nname = "%s"\n\n[model]\nfile = "%s.mesh"\nrig = "%s_rig.toml"\nframes = [{ body = "frame" }]\ncolor = %s\n\n' % (T.title, T.item, T.item, color)
    M += '[[body]]\nname = "frame"\npart = "body"\nmass = %g\ncenter_of_mass = %s\nfriction = 0.8\nroll_mass = %g\nshape = [\n  %s,\n]\n\n' % (mass, vec(com), roll, ',\n  '.join(shapes))
    M += '[[body]]\nname = "jack_leg"\npart = "jack_leg"\norigin = %s\nmass = 30\nfriction = 0.9\nshape = [\n  %s,\n]\n\n' % (vec((0, .6, jack_z)), box((.12, .03, .10), (0, .09, jack_z)))
    M += joint('jack', 'slider', 'frame', 'jack_leg', (0, .6, jack_z), (0, -1, 0), 0, .5) + ram('jack', .1, 30000, deg=False)
    M += '[tow_eye]\neye = [0, 0.56, %g]\nlike = "trailer"\njack = "jack"\nreach = 0.35\nreach_y = 0.54\ndraw_rate = 0.5\nyaw_max_deg = 70\npitch_max_deg = 26\nroll_max_deg = 18\n\n' % eye_z
    M += '[wheels]\nradius = 0.4\nwidth = 0.20\nrim_radius = 0.22\nmass = 28\ntyre_freq = 3.2\ntyre_pressure = %g\nfriction = 1.3\nwear = 2\ncompact_depth = 0.05\nbrake_torque = %g\n\n' % (pressure, brake)
    for n, z in axles: M += '[[axle]]\nname = "%s"\nbody = "frame"\nz = %g\ny = 0.4\ntrack = %g\nmount = "tyre"\n\n' % (n, z, track)
    if len(axles) > 1: M += '[[bogie]]\nname = "tandem"\naxles = [%s]\npitch_max_deg = 4\nrate = 0.6\n\n' % ', '.join('"%s"' % n for n, _ in axles)
    for s, a in ((1, 'left'), (-1, 'right')):
        for (x, y, z), e in zip(ties, ('front', 'rear')): M += '[[recovery]]\nbody = "frame"\nside = "%s"\nname = "%s %s tie-down"\nat = %s\nthrough = [0, 1, 0]\ndrawn = false\n\n' % (a, a, e, vec((s * x, y, z))); T.eyes.append(('%s %s tie-down' % (a, e), a, V(s * x, y, z)))
    T.point('tow_eye', (0, .56, eye_z), 'goes on the truck\'s hitch'); save(out, T.item, M, wheels); return T

def poles(out):
    T = Trailer('lp_pole_trailer', 'Pole Trailer', 'Carries 6 poles of 12 m. Lay them on the two cradles, tops to the back, and chain them down.')
    TRK, AXZ, FY = 2.10, .46, .66; p = Part('body'); CR = (-2.3, 3.3)          # the cradles
    p.cbox((0, FY, 1.35), (.10, .10, 4.35), YELLOW, .02, 2); p.tube((-.025, .56, 7.0), (.025, .56, 7.0), .075, STEEL, 16); p.cbox((0, .60, 6.30), (.055, .055, .64), YELLOW, .01, 2); p.cbox((0, .64, 5.66), (.13, .13, .10), DARK, .02, 0)
    for s in (1, -1):
        p.cbox((s * .72, FY, 0), (.05, .08, 1.25), YELLOW, .015, 2); p.cbox((s * TRK / 2, .92, 0), (.20, .025, 1.00), DARK, .01, 0)
        for z in (-.98, .98): p.box((s * TRK / 2, .80, z), (.20, .12, .012), DARK)
        p.tube((s * .72, FY, 1.22), (s * .08, FY, 2.60), .05, YELLOW, 10); p.box((s * .70, .52, 0), (.045, .06, .62), DARK); p.box((s * .80, .84, 0), (.06, .02, .05), DARK)
        for z in (CR[1] - .25, CR[0] + .25): p.cbox((s * .48, .80, z), (.40, .03, .03), YELLOW, .008, 0); p.tube((s * .86, .82, z), (s * .86, .87, z), .055, STEEL, 12)
        p.box((s * .86, .80, -3.036), (.12, .04, .008), RED); p.box((s * .60, .80, -3.036), (.08, .04, .008), LAMP)
    for z in (-1.18, 1.18): p.cbox((0, FY - .005, z), (.68, .06, .05), YELLOW, .01, 0)
    for z in (-AXZ, AXZ): p.tube((-TRK / 2 + .05, WR, z), (TRK / 2 - .05, WR, z), .05, BLACK, 12)
    sh = [box((.10, .10, 4.35), (0, FY, 1.35)), box((.055, .055, .64), (0, .60, 6.30))] + [box((.05, .08, 1.25), (s * .72, FY, 0)) for s in (1, -1)] + [box((.20, .03, 1.0), (s * TRK / 2, .92, 0)) for s in (1, -1)]
    for z in CR:
        p.cbox((0, .86, z), (.95, .07, .09), YELLOW, .015, 0); p.box((0, .775, z), (.14, .04, .12), DARK); p.box((0, .955, z), (.86, .03, .07), WOOD); sh.append(box((.95, .10, .09), (0, .885, z)))
        for s in (1, -1):
            p.cbox((s * .92, 1.24, z), (.04, .33, .05), DARK, .01, 1); p.box((s * .92, 1.585, z), (.045, .018, .055), RED); p.tube((s * .80, .95, z), (s * .885, 1.16, z), .025, DARK, 8); sh.append(box((.04, .34, .06), (s * .92, 1.26, z)))
    p.cbox((0, .80, -2.99), (1.02, .06, .04), DARK, .01, 0); p.box((0, .72, -2.97), (.09, .08, .03), DARK); p.cbox((.36, .85, 4.55), (.24, .14, .30), DARK, .02, 0); p.box((.12, .75, 4.55), (.08, .03, .20), DARK)       # the lamp bar, a chain box
    j = jack(p, 5.2, .89); W = [('wheel_fr', -1, AXZ), ('wheel_fl', 1, AXZ), ('wheel_rr', -1, -AXZ), ('wheel_rl', 1, -AXZ)]
    for n, z in (('front', CR[1]), ('rear', CR[0])): T.point('cradle_' + n, (0, .985, z), 'the top of a cradle, 1.76 m between its posts')
    T.point('bundle', (0, .985 - things.LIFT, .5), 'origin of lp_pole_bundle when it lies here, turned half round: its bearers hang between the cradles'); T.info.update(poles=6, cradle_half_width=.88)
    return finish(out, T, [p, j] + [tyre(n, s * TRK / 2, z) for n, s, z in W], [w[0] for w in W], 1250, (0, .70, .55), 900, sh, 7.0, 5.2, TRK, (('front_axle', AXZ), ('rear_axle', -AXZ)), 350, 4000, ((.86, .88, CR[1] - .25), (.86, .88, CR[0] + .25)), '[0.96, 0.77, 0.16]')

def wire(out):
    T = Trailer('lp_wire_trailer', 'Wire Trailer', 'Carries the big reel of 1000 m on a shaft with a brake. The wire runs off the back.')
    TRK, FY, SHAFT = 2.10, .62, 1.99; p = Part('body'); sh = []
    for s in (1, -1):
        p.cbox((s * .78, FY, -.05), (.06, .09, 1.75), YELLOW, .015, 2); p.cbox((s * TRK / 2, .92, 0), (.20, .025, .95), DARK, .01, 0); p.box((s * .88, .87, 0), (.06, .025, .05), DARK)
        for z in (-.93, .93): p.box((s * TRK / 2, .80, z), (.20, .12, .012), DARK)
        p.tube((s * .74, FY, 1.60), (s * .05, FY, 2.75), .055, YELLOW, 10)
        for z in (-.55, .55): p.tube((s * .78, FY + .05, z), (s * .78, 1.86, 0), .05, YELLOW, 10)
        p.cbox((s * .78, 1.86, 0), (.05, .05, .13), DARK, .015, 0); [p.box((s * .78, SHAFT, e * .095), (.045, .07, .025), DARK) for e in (1, -1)]
        p.box((s * .78, FY, -1.815), (.05, .06, .012), RED); p.box((s * .70, .51, 0), (.05, .07, .30), DARK); p.tube((s * .62, FY, -1.62), (s * .62, 1.56, -1.62), .03, STEEL, 8)
        p.tube((s * .86, FY + .08, 1.3), (s * .86, FY + .10, 1.3), .05, STEEL, 12); p.tube((s * .86, FY + .08, -1.4), (s * .86, FY + .10, -1.4), .05, STEEL, 12)
    for z in (-1.70, 1.62): p.cbox((0, FY, z), (.73, .06, .05), YELLOW, .01, 0)
    p.tube((-TRK / 2 + .05, WR, 0), (TRK / 2 - .05, WR, 0), .05, BLACK, 12); p.tube((-.84, SHAFT, 0), (.90, SHAFT, 0), .03, STEEL, 12)
    for y in (1.36, 1.50): p.tube((-.62, y, -1.62), (.62, y, -1.62), .035, DARK, 14)                                                         # the guide: the wire leaves between two rollers
    p.tube((.845, SHAFT, 0), (.865, SHAFT, 0), .20, GREY, 28); p.cbox((.855, SHAFT - .17, .12), (.030, .05, .05), RED, .01, 0); p.cbox((.855, SHAFT - .17, -.12), (.030, .05, .05), RED, .01, 0)      # the brake: a disc on the shaft, two blocks
    p.box((.80, SHAFT - .20, 0), (.012, .035, .20), DARK); lever = V(.90, 1.62, .30); p.tube((.82, SHAFT - .20, .16), (.87, SHAFT - .20, .16), .02, STEEL, 10); p.tube((.87, SHAFT - .20, .16), lever + (0, .28, .10), .012, STEEL, 8); p.tube(lever + (0, .26, .093), lever + (0, .40, .147), .018, RED, 10)
    p.cbox((0, FY - .02, 2.95), (.055, .055, .45), YELLOW, .01, 2); p.tube((-.025, .56, 3.46), (.025, .56, 3.46), .075, STEEL, 16)
    sh = [box((.06, .09, 1.75), (s * .78, FY, -.05)) for s in (1, -1)] + [box((.73, .06, .05), (0, FY, z)) for z in (-1.70, 1.62)] + [box((.05, .60, .10), (s * .78, 1.28, 0)) for s in (1, -1)] + [box((.055, .055, .85), (0, .60, 2.45))] + [box((.20, .03, .95), (s * 1.05, .92, 0)) for s in (1, -1)]
    j = jack(p, 2.72); T.point('shaft', (0, SHAFT, 0), 'middle of the reel: lp_trailer_reel.mesh turns about x here'); T.point('wire_out', (0, 1.43, -1.62), 'the wire leaves the trailer between the two rollers'); T.point('reel_top', (0, SHAFT + .862, 0), 'the wire comes off the full reel here')
    T.point('brake', lever + (0, .33, .12), 'the grip of the reel\'s brake'); T.info.update(metres=1000, reel_radius=goods.REEL_R, wire_radius_full=.862, wire_radius_empty=.42, reel_kg=640, trailer_kg_empty=980)
    return finish(out, T, [p, j, tyre('wheel_r', -TRK / 2), tyre('wheel_l', TRK / 2)], ('wheel_r', 'wheel_l'), 980, (0, .74, .16), 700, sh, 3.46, 2.72, TRK, (('axle', 0),), 340, 2500, ((.86, FY + .10, 1.3), (.86, FY + .10, -1.4)), '[0.96, 0.77, 0.16]')

def generator(out):
    T = Trailer('lp_generator_trailer', 'Generator on a Trailer, 60 kVA', 'The same generator, to tow where it is needed. 240 V.')
    TRK, FY = 1.72, .60; p = Part('body')
    for s in (1, -1):
        p.cbox((s * .46, FY, .10), (.05, .07, 1.45), DARK, .012, 2); p.cbox((s * TRK / 2, .90, 0), (.15, .020, .52), DARK, .01, 0); p.box((s * .62, .86, 0), (.10, .03, .05), DARK); p.tube((s * .44, FY, 1.50), (s * .05, FY, 2.5), .045, DARK, 10)
        for z in (-.50, .50): p.box((s * TRK / 2, .79, z), (.15, .11, .010), DARK)
        p.box((s * .46, FY, -1.362), (.045, .05, .010), RED); p.box((s * .46, .485, 0), (.045, .06, .30), DARK); p.tube((s * .53, .60, 1.40), (s * .53, .63, 1.40), .045, STEEL, 12); p.tube((s * .53, .60, -1.28), (s * .53, .63, -1.28), .045, STEEL, 12)
    for z in (-1.28, .0, 1.45): p.cbox((0, FY, z), (.42, .05, .045), DARK, .01, 0)
    p.box((0, .68, 0), (.52, .012, 1.26), DARK); things.gen_box(p, (0, .69, 0), T, 'frame')
    p.tube((-TRK / 2 + .05, WR, 0), (TRK / 2 - .05, WR, 0), .045, BLACK, 12); p.cbox((0, .58, 2.80), (.05, .05, .60), DARK, .01, 2); p.tube((-.025, .56, 3.40), (.025, .56, 3.40), .075, STEEL, 16); j = jack(p, 2.72)
    sh = [box((.52, .62, 1.25), (0, 1.31, 0))] + [box((.05, .07, 1.45), (s * .46, FY, .10)) for s in (1, -1)] + [box((.42, .05, .045), (0, FY, z)) for z in (-1.28, 1.45)] + [box((.055, .055, .90), (0, .60, 2.45))] + [box((.15, .02, .52), (s * TRK / 2, .90, 0)) for s in (1, -1)]
    return finish(out, T, [p, j, tyre('wheel_r', -TRK / 2), tyre('wheel_l', TRK / 2)], ('wheel_r', 'wheel_l'), 1750, (0, 1.10, .14), 1300, sh, 3.40, 2.72, TRK, (('axle', 0),), 420, 3000, ((.53, .64, 1.40), (.53, .64, -1.28)), '[0.96, 0.77, 0.16]')

def make(out): return [poles(out), wire(out), generator(out)]
