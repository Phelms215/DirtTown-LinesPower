"""What the trucks and trailers share: colours, the cab, wheels, voices, and writers for the item files. From concrete/tools."""
import math, os
import numpy as np

WHITE, GREY, DARK, BLACK = (232, 234, 232), (150, 156, 158), (52, 57, 62), (26, 28, 31)
ORANGE, YELLOW, RED, STEEL = (236, 112, 26), (246, 196, 40), (186, 32, 26), (178, 184, 188)
GLASSFIB, LAMP, SEAT = (238, 226, 176), (255, 245, 214), (62, 68, 78)
OFFWHITE, WOOD, TREAD, BLUE = (214, 217, 216), (166, 124, 78), (38, 40, 43), (28, 84, 150)

CHROME = (206, 212, 216)

AX_F, HUB = 3.75, 0.62                   # the front axle, and every wheel's radius at rest
CAB = (0.62, 1.93, 2.12)                 # the operator's seat, the figure's eye 1.016 over it
WH = (CAB[0], CAB[1] + .687, CAB[2] + .332); WA = np.array([0, -.39, .92]); WA = WA / np.linalg.norm(WA); WU = np.array([0, .92, .39]) / np.linalg.norm([.92, .39])      # the steering wheel

def cab(b):
    # ---- cab: a floor, doors, pillars and a roof, the windows open so nothing blocks the view
    for s in (1, -1):
        b.cbox((s * 1.34, 1.92, 2.33), (.06, .60, .78), WHITE, .03, 2)               # door
        b.box((s * 1.403, 2.22, 1.80), (.012, .025, .10), BLACK); b.box((s * 1.402, 1.92, 1.62), (.004, .56, .006), DARK); b.box((s * 1.402, 1.92, 2.98), (.004, .56, .006), DARK)
        b.box((s * 1.408, 1.62, 2.33), (.006, .05, .76), ORANGE)
        b.cbox((s * 1.33, 2.925, 1.60), (.06, .435, .07), WHITE, .02, 1)               # rear pillar
        b.prism([(3.02, 2.50), (3.14, 2.50), (2.90, 3.36), (2.78, 3.36)], s * 1.33 - .06, s * 1.33 + .06, WHITE)          # windscreen pillar
        b.cbox((s * 1.33, 2.51, 2.30), (.055, .03, .76), BLACK, .01, 2)
        b.cbox((s * 1.66, 2.80, 3.05), (.13, .27, .05), BLACK, .03, 1); b.box((s * 1.66, 2.80, 2.996), (.11, .24, .006), STEEL)                         # mirrors
        b.tube((s * 1.36, 3.00, 3.0), (s * 1.62, 3.00, 3.05), .02, BLACK, 8); b.tube((s * 1.36, 2.60, 3.0), (s * 1.62, 2.60, 3.05), .02, BLACK, 8)
        # the seats: the driver's is drawn here and stays when the operator goes aloft
        b.cbox((s * CAB[0], 2.30, 2.12), (.27, .10, .27), SEAT, .05, 0); b.cbox((s * CAB[0], 2.72, 1.80), (.26, .40, .08), SEAT, .05, 1); b.cbox((s * CAB[0], 3.17, 1.79), (.14, .09, .05), SEAT, .03, 0)
        b.box((s * CAB[0], 2.14, 2.08), (.20, .07, .20), BLACK)
    b.cbox((0, 3.42, 2.20), (1.36, .08, .72), WHITE, .06, 0); b.cbox((0, 1.92, 1.58), (1.30, .60, .06), WHITE, .03, 0)
    b.box((0, 3.33, 1.60), (1.30, .06, .06), WHITE); b.box((0, 2.05, 2.30), (1.28, .03, .72), BLACK)
    b.prism([(2.72, 3.34), (2.92, 3.34), (3.16, 3.24), (3.14, 3.20)], -1.30, 1.30, BLACK)                               # sun visor
    b.prism([(2.74, 2.30), (3.12, 2.30), (3.12, 2.52), (2.84, 2.52)], -1.28, 1.28, DARK)                                # dash
    b.box((CAB[0], 2.49, 2.765), (.24, .07, .012), BLACK)
    ringp = [np.array(WH) + .19 * (math.cos(t) * np.array([1, 0, 0]) + math.sin(t) * WU) for t in np.linspace(0, 2 * math.pi, 25)]
    for a, c in zip(ringp, ringp[1:]): b.tube(a, c, .016, BLACK, 8)
    for t in (90, 210, 330): b.tube(np.array(WH) + .02 * WA, np.array(WH) + .19 * (math.cos(math.radians(t)) * np.array([1, 0, 0]) + math.sin(math.radians(t)) * WU), .014, DARK, 6)
    b.tube(WH, np.array(WH) + .34 * WA, .035, BLACK, 12)
    # ---- bonnet, grille and wings
    b.convex([[(-1.02, 1.35, 3.12), (1.02, 1.35, 3.12), (1.02, 2.30, 3.12), (.86, 2.50, 3.12), (-.86, 2.50, 3.12), (-1.02, 2.30, 3.12)],
              [(-.92, 1.35, 4.95), (.92, 1.35, 4.95), (.92, 1.98, 4.95), (.76, 2.16, 4.95), (-.76, 2.16, 4.95), (-.92, 1.98, 4.95)],
              *[[p, q, r2, t] for p, q, r2, t in [((-1.02, 1.35, 3.12), (1.02, 1.35, 3.12), (.92, 1.35, 4.95), (-.92, 1.35, 4.95)), ((1.02, 1.35, 3.12), (1.02, 2.30, 3.12), (.92, 1.98, 4.95), (.92, 1.35, 4.95)),
               ((1.02, 2.30, 3.12), (.86, 2.50, 3.12), (.76, 2.16, 4.95), (.92, 1.98, 4.95)), ((.86, 2.50, 3.12), (-.86, 2.50, 3.12), (-.76, 2.16, 4.95), (.76, 2.16, 4.95)),
               ((-.86, 2.50, 3.12), (-1.02, 2.30, 3.12), (-.92, 1.98, 4.95), (-.76, 2.16, 4.95)), ((-1.02, 2.30, 3.12), (-1.02, 1.35, 3.12), (-.92, 1.35, 4.95), (-.92, 1.98, 4.95))]]], WHITE)
    b.cbox((0, 1.70, 4.97), (.66, .34, .03), BLACK, .05, 2)
    for i in range(6): b.box((0, 1.45 + i * .10, 5.005), (.62, .016, .01), STEEL)
    b.cbox((0, 1.08, 5.10), (1.58, .19, .13), CHROME, .05, 0); b.box((0, 1.08, 5.235), (.34, .08, .006), LAMP)
    for s in (1, -1):
        for k in range(6):                                                          # the wing, over the wheel
            t0, t1 = math.radians(10 + k * 27), math.radians(10 + (k + 1) * 27)
            q = [(AX_F + rr * math.cos(t), HUB + .08 + rr * math.sin(t)) for t, rr in ((t0, .74), (t1, .74), (t1, .82), (t0, .82))]
            b.prism(q, s * 1.28 - .30, s * 1.28 + .30, WHITE)
        b.cbox((s * 1.20, 1.50, 4.72), (.32, .20, .22), WHITE, .06, 0); b.cbox((s * 1.22, 1.52, 4.95), (.22, .12, .02), LAMP, .03, 2); b.box((s * 1.47, 1.52, 4.945), (.04, .11, .011), ORANGE)
    b.cbox((0, 3.55, 2.35), (.80, .05, .15), DARK, .03, 0)
    for x in (-.62, .62): b.tube((x, 3.58, 2.35), (x, 3.74, 2.35), .11, YELLOW, 18)
    b.tube((-1.18, 1.0, 1.42), (-1.18, 3.55, 1.42), .07, CHROME, 16)                 # exhaust stack
    b.tube((-1.18, 1.7, 1.42), (-1.18, 2.7, 1.42), .11, DARK, 16)

    b.cbox((0, 3.56, 3.02), (.95, .045, .05), BLACK, .015, 0)                    # LED bar and corner lights
    for i in range(12): b.box((-.86 + i * .1564, 3.56, 3.074), (.062, .03, .005), LAMP)

def wheel(part, name, x, z, dual):
    p = part(name, (x, HUB, z)); s = 1 if x > 0 else -1
    for off in ((-.19, .19) if dual else (0,)):
        c = x + off
        p.tube((c - .13, HUB, z), (c + .13, HUB, z), .60, BLACK, 36)
        for e in (1, -1): p.tube((c + e * .13, HUB, z), (c + e * .165, HUB, z), .60, BLACK, 36, .53)
        for k in range(30):
            t = k * math.pi / 15; y, zz = HUB + .60 * math.sin(t), z + .60 * math.cos(t); p.tube((c - .14, y, zz), (c + .14, y, zz), .026, TREAD, 6)
    f = x + s * ((.19 if dual else 0) + .166)
    p.tube((f - s * .035, HUB, z), (f, HUB, z), .35, STEEL, 28); p.tube((f, HUB, z), (f + s * .012, HUB, z), .26, GREY, 24); p.tube((f - s * .02, HUB, z), (f + s * .10, HUB, z), .12, DARK, 18)
    for k in range(10):
        t = k * math.pi / 5; y, zz = HUB + .20 * math.sin(t), z + .20 * math.cos(t); p.tube((f - s * .01, y, zz), (f + s * .035, y, zz), .022, DARK, 6)

# ---- the item files
def box(h, at, extra=''): return '{ box = [%s], at = [%s]%s }' % (', '.join('%.4g' % v for v in h), ', '.join('%.4g' % v for v in at), extra)
def vec(v): return '[' + ', '.join('%.5g' % x for x in v) + ']'
CALM = ('turret', 'lower', 'mid', 'ext_a', 'ext_b', 'ext_c', 'upper', 'tip', 'head', 'basket')
def body(name, mass, shapes, origin=None, extra=''):
    o = '[[body]]\nname = "%s"\npart = "%s"\n' % (name, 'body' if name == 'chassis' else name)
    if origin is not None: o += 'origin = %s\n' % vec(origin)
    if origin is not None and 'bears' not in extra:   # the game fixes a bearing body's sleep, damping, friction and solver steps itself
        o += 'drawn = "joint"\ninertia = "shapes"\nsleeps = false\nsolver = { velocity_steps = 40, position_steps = 8 }\n'
        if name in CALM: o += 'damping = { linear = 0.0, angular = 0.85 }\n'      # calms the boom's sway
    return o + 'mass = %g\n%sshape = [\n  %s,\n]\n\n' % (mass, extra, ',\n  '.join(shapes))
def joint(name, kind, parent, child, at, axis, lo=None, hi=None):
    """A hinge with no stops turns for ever."""
    d = '_deg' if kind == 'hinge' else ''
    if lo is None: return '[[joint]]\nname = "%s"\nkind = "hinge"\nparent = "%s"\nchild = "%s"\nat = %s\naxis = %s\nturns = true\n\n' % (name, parent, child, vec(at), vec(axis))
    return '[[joint]]\nname = "%s"\nkind = "%s"\nparent = "%s"\nchild = "%s"\nat = %s\naxis = %s\nmin%s = %g\nmax%s = %g\n\n' % (name, kind, parent, child, vec(at), vec(axis), d, lo, d, hi)
def ram(name, rate, relief, inertia=None, deg=True, pump='hand'):
    return '[[ram]]\nname = "%s_ram"\njoint = "%s"\npump = "%s"\n%s = %g\nrelief = %g\n%s\n' % (name, name, pump, 'rate_deg' if deg else 'rate', rate, relief, 'inertia = %g\n' % inertia if inertia else '')
def control(name, label, kind, key, ends=None, extra=''):
    return '[[control]]\nname = "%s"\nlabel = "%s"\nkind = "%s"\n%skey = "%s"\n%s\n' % (name, label, kind, 'ends = ["%s", "%s"]\n' % ends if ends else '', key, extra)

def stout(name, mass, at, shapes, mid, inertia, damp):
    """A small body that a heavy load hangs on: its inertia is given, so that the joints hold."""
    return '[[body]]\nname = "%s"\npart = "%s"\norigin = %s\ndrawn = "joint"\nmass = %g\ncenter_of_mass = %s\ninertia = %s\ndamping = { linear = %g, angular = %g }\nsleeps = false\n%sshape = [\n  %s,\n]\n\n' % (name, name, vec(at), mass, vec(mid), vec(inertia), *damp, FIRM, ',\n  '.join(shapes))
FIRM = 'solver = { velocity_steps = 40, position_steps = 8 }\n'

REVS = (700, 1200, 1800, 2500)
VOICES = '''[warning_light]
part = "body"
at = [0.62, 3.76, 2.35]

[[engine_voice]]
engine = "engine"
name = "diesel"
gain = 0.014
load_lift = 0.2
cylinders = 6
strokes = 4
ignition = "compression"
firing_order = [1, 5, 3, 6, 2, 4]
runners_m = [0.7, 0.6, 0.5, 0.5, 0.6, 0.7]
pipe_m = 1.9
muffler_m = 0.95
muffler_area = 7.0
stack_m = 1.6
packing_hz = 720
outlet_hz = 1000
knock = 0.2
block_modes_hz = [300, 520, 860, 1300, 1900]
valves = 0.2
turbo = 0.065
spool_s = 0.8
fan = 0.2
wander = 0.010
samples = [%s]
sample_gain = 0.55
sample_load_db = 3.0
start = { file = "lp_start.wav", gain = 0.5, fade_s = 0.4 }

[[jolt_voice]]
bodies = ["chassis"]
jolt_klonks = ["lp_thud_1.wav", "lp_thud_2.wav"]
jolt_gain = 0.35
jolt_from = 0.4
jolt_hard = 1.2
crash_from = 1.6
crash_hard = 3.5
crash_gain = 0.25
land_from = 0.6
land_hard = 2.0
land_rattle_s = 0.05

[[drive_voice]]
driveline_whine = 0.006
driveline_hiss = 0.038
driveline_hz = 725
driveline_speed = 8.0

''' % ', '.join('{ file = "lp_diesel_%d.wav", rpm = %d }' % (r, r) for r in REVS)

RUN = '''[wheels]
radius = 0.62
width = 0.40
mass = 170
suspension_min = 0.0
suspension_max = 0.18
suspension_freq = 1.9
suspension_damping = 0.7
tyre_freq = 3.0
tyre_damping = 0.6
rim_radius = 0.35
friction = 1.0
wear = 4
tyre_pressure = 450
shear_gain = 2
color = [0.1, 0.1, 0.11]
rolling_resistance = 0.02
compact_depth = 0.3

@AXLES@[[engine]]
name = "engine"
seat = "operator"
start_s = 0.9
idle_rpm = 700
rated_rpm = 2600

[[road_drive]]
name = "drive"
engine = "engine"
axles = ["front", "rear"]
throttle = "throttle.value"
park = "handbrake.value"
steer = "steer.value"
engine_torque = 2600
gear_ratios = [7.5, 5.0, 3.4, 2.4, 1.7, 1.25, 0.95]
reverse_ratios = [-7.0]
differential_ratio = 4.6
four_wheel_drive = true
limited_slip = 1.3
steer_max_deg = 40
steer_rate = 1.2
brake_torque = 24000
max_speed = 32
torque_curve = [0.85, 1.0, 0.8]
torque_peak_at = 0.5
shift_up_frac = 0.9
shift_down_idle = 1.5
engine_inertia = 1.3

'''
def running(rows, axles, big):
    """Wheels, axles, engine and drive."""
    t = RUN.replace('@AXLES@', rows).replace('axles = ["front", "rear"]', 'axles = [%s]' % ', '.join('"%s"' % a for a in axles))
    return t.replace('engine_torque = 2600', 'engine_torque = 3400').replace('mass = 170\nsusp', 'mass = 190\nsusp').replace('tyre_pressure = 450', 'tyre_pressure = 600') if big else t
def _driving():
    M = ''
    M += control('throttle', 'Drive', 'axis', 'W / S', ('reverse', 'forward'), 'pad = "RT / LT"\nstick = ["-left y", "pedals x / pedals y"]\n')
    M += control('steer', 'Steer', 'axis', 'A / D', ('right', 'left'), 'pad = "-LS x"\nstick = ["-left x", "-wheel x"]\n')
    M += control('handbrake', 'Brake / handbrake', 'hold', 'Space', extra='pad = "d-pad left"\n')
    return M
DRIVING = _driving()
HEAD = '''# Written by tools/models.py: change it there. +x left, +y up, +z forward, ground at y = 0.
name = "%s"

[model]
file = "@.mesh"
rig = "@_rig.toml"
frames = [{ body = "chassis" }, { body = "turret" }]
color = [0.91, 0.92, 0.91]
trim = [0.2, 0.22, 0.24]

'''
SEAT_ROW = '''[[seat]]
name = "operator"
body = "%s"
part = "cab_seat"
eye = %s
spring = { hz = 2.0, damping = 0.72, travel = 0.003 }
fov_deg = 82
chase_focus = { body = "chassis", at = [0.0, 3.0, -0.6] }
chase_set = "drive"
chase_speed_full = 20
chase_distance_scale = 2.0

'''
AXLE = '''[[axle]]
name = "%s"
body = "chassis"
z = %g
y = 0.73
track = %g

'''
def hitch(z):
    """The coupling at the truck's back, z just behind its bumper."""
    return control('hitch', 'Hitch / unhitch trailer', 'press', 'H') + '[[hitch]]\nname = "pin"\nbody = "chassis"\nat = [0.0, 0.58, %g]\nask_reach = 4.0\nkeep_reach = 8.0\ncouple = "hitch.value"\nbrake = "drive.brake"\nunseated = "brake"\ntakes = ["trailer"]\n\n' % z
def pintle(b, z):
    b.cbox((0, .66, z + .22), (.16, .05, .10), DARK, .01, 0); b.box((0, .60, z + .12), (.09, .09, .02), DARK); b.tube((0, .52, z + .02), (0, .64, z + .02), .03, STEEL, 12); b.box((0, .52, z + .06), (.035, .02, .06), DARK)
DRIVER = '''[[driver]]
seat = "operator"
clip = "Idle_11"
on = "cab_seat"
hands = [{ part = "cab_wheel", mark = "grip_l" }, { part = "cab_wheel", mark = "grip_r" }]
feet = [{}, {}]
[driver.rim]
wheel_ratio = 7.8
wheel_rate_deg = 430

'''
