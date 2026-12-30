"""The heavy chassis with two rear axles, under the crane trucks and the cherry picker."""
from kit import *
AXLES = (AX_F, -2.75, -4.05); TF, TR = 2.60, 2.36
LEGS = {'fl': (1, 0.70), 'fr': (-1, 0.70), 'rl': (1, -4.98), 'rr': (-1, -4.98)}
REAR = -6.10

def chassis(b, part, tur=None):
    for s in (1, -1):
        b.box((s * .45, 1.02, -.60), (.06, .15, 5.40), BLACK)
        b.tube((s * 1.12, .82, .95), (s * 1.12, .82, 1.75), .27, STEEL, 24)
        for z in (1.15, 1.55): b.box((s * 1.12, .82, z), (.275, .275, .02), DARK)
        b.cbox((s * 1.22, .62, 2.25), (.22, .03, .32), DARK, .02, 2); b.cbox((s * 1.27, 1.02, 2.25), (.17, .03, .32), DARK, .02, 2)
        for z, h, y, hh in ((-1.00, .97, 1.42, .53), (-3.40, 1.42, 1.72, .23), (-5.60, .46, 1.42, .53)):
            b.cbox((s * 1.36, y, z), (.24, hh, h), WHITE, .035, 2)
        for z, h, y, hh in ((-1.47, .44, 1.42, .47), (-.53, .44, 1.42, .47), (-2.46, .43, 1.72, .17), (-3.40, .43, 1.72, .17), (-4.34, .43, 1.72, .17), (-5.60, .40, 1.42, .47)):
            b.box((s * 1.602, y, z), (.008, hh, h), OFFWHITE); b.box((s * 1.612, y + hh * .55, z), (.012, .035, .09), BLACK)
        for z, h in ((-1.00, .95), (-5.60, .44)): b.box((s * 1.605, .96, z), (.008, .035, h), ORANGE); b.box((s * 1.604, 1.88, z), (.007, .028, h), BLUE)
        b.box((s * 1.18, 1.05, -4.76), (.38, .32, .015), BLACK)
        for k, (q, z) in LEGS.items():
            if q == s: b.cbox((s * 1.10, 1.05, z), (.15, .42, .13), DARK, .03, 1); b.cbox((s * .82, 1.02, z), (.36, .10, .11), DARK, .02, 0)
        b.box((s * 1.36, 1.12, REAR - .035), (.09, .13, .02), RED); b.box((s * 1.16, 1.12, REAR - .035), (.07, .13, .02), LAMP)
        for x in (.45, .60): b.tube((s * x, 1.08, 5.22), (s * x, 1.08, 5.27), .06, LAMP, 16)
        b.box((s * 1.405, 2.40, 2.33), (.006, .04, .76), BLUE); b.tube((s * .98, 2.0, 4.93), (s * .98, 2.0, 4.99), .03, CHROME, 12)
        b.tube((s * 1.42, 2.0, 1.50), (s * 1.42, 3.0, 1.50), .02, CHROME, 10)
    b.tube((-1.1, HUB, AX_F), (1.1, HUB, AX_F), .09, BLACK, 14)
    for z in AXLES[1:]: b.tube((-1.0, HUB, z), (1.0, HUB, z), .12, BLACK, 14); b.tube((0, HUB, z - .24), (0, HUB, z + .24), .24, BLACK, 18)
    b.tube((0, .85, 2.4), (0, .66, AXLES[1]), .055, DARK, 12); b.tube((0, .66, AXLES[1]), (0, .66, AXLES[2]), .055, DARK, 12)
    b.box((0, 1.40, -2.97), (1.12, .04, 3.10), DARK)
    for i in range(14): b.box((0, 1.445, -5.8 + i * .33), (1.10, .006, .02), BLACK)
    b.cbox((0, 1.22, REAR + .03), (1.60, .24, .06), WHITE, .02, 0); b.cbox((0, .80, REAR - .09), (1.50, .10, .12), YELLOW, .02, 0)
    for i in range(-6, 7, 2): b.box((i * .22, .80, REAR - .214), (.11, .095, .005), BLACK)
    if tur is not None: b.cbox((0, 1.58, tur[2]), (.62, .15, .62), DARK, .06, 1); b.tube((0, 1.70, tur[2]), (0, 1.80, tur[2]), .58, STEEL, 32)
    cab(b)
    b.cbox((0, 1.70, 5.012), (.70, .035, .012), CHROME, .01, 0); b.cbox((0, 2.08, 4.985), (.70, .03, .03), CHROME, .01, 0)
    n = 0
    for z, tr, dual in ((AXLES[0], TF, False), (AXLES[1], TR, True), (AXLES[2], TR, True)):
        for s, side in ((-1, 'r'), (1, 'l')): wheel(part, 'wheel_%d%s' % (n, side), s * tr / 2, z, dual)
        n += 1

def bodies(mass):
    return body('chassis', mass, [
        box((.52, .20, 5.40), (0, 1.02, -.60)), box((1.36, 1.05, .80), (0, 2.42, 2.36)), box((1.00, .55, .92), (0, 1.85, 4.05)), box((1.58, .19, .13), (0, 1.08, 5.10)),
        *[box((.24, hh, h), (s * 1.36, y, z)) for s in (1, -1) for z, h, y, hh in ((-1.00, .97, 1.42, .53), (-3.40, 1.42, 1.72, .23), (-5.60, .46, 1.42, .53))],
        box((1.12, .05, 3.10), (0, 1.39, -2.97)), box((1.58, .26, .12), (0, 1.12, REAR + .02))],
        extra='center_of_mass = [0.0, 1.05, -0.60]\ninertia_box = [1.5, 0.95, 5.0]\ndamping = { linear = 0.0, angular = 0.2 }\nhull = true\ngrains = true\n' + FIRM)

RUNNING = '''[[axle]]
name = "front"
body = "chassis"
z = %g
y = 0.73
track = %g

[[axle]]
name = "rear_a"
body = "chassis"
z = %g
y = 0.73
track = %g

[[axle]]
name = "rear_b"
body = "chassis"
z = %g
y = 0.73
track = %g

[[bogie]]
name = "rear_pair"
axles = ["rear_a", "rear_b"]
pitch_max_deg = 6
rate = 0.6

''' % (AXLES[0], TF, AXLES[1], TR, AXLES[2], TR)
WHEELS = ['wheel_%d%s' % (n, s) for n in range(3) for s in 'rl']
