"""How far the trucks are from tipping over on their legs. For check.py and docs.py."""
import math
import numpy as np
from rig import even

# A foot's pad is 54 x 48 cm; here it is a point in its middle, which errs to the safe side.
def middle(b):
    """A body's centre of mass: the one its file gives, else the middle of its boxes by volume."""
    if 'center_of_mass' in b: return np.array(b['center_of_mass'], float)
    v = np.array([np.prod(s['box']) for s in b['shape']]); return (np.array([s['at'] for s in b['shape']], float) * v[:, None]).sum(0) / v.sum()
def feet(it, f):
    s = f['leg_stroke_to_ground']; T = it.pose(**{'leg_' + n: s for n in ('fl', 'fr', 'rl', 'rr')}); return {n: it.place(T, 'leg_' + n, it.joints['leg_' + n]['at']) for n in ('fl', 'fr', 'rr', 'rl')}
def masses(it, T):
    """(kg, middle) of every body and of the wheels."""
    M = [(b['mass'], it.place(T, n, middle(b))) for n, b in it.bodies.items()]; kg = it.D['wheels']['mass']
    return M + [(kg, np.array([s * a['track'] / 2, .62, a['z']])) for a in it.D['axle'] for s in (1, -1)]
def ratio(it, f, q, loads):
    """The moment that holds the truck over the one that tips it, for the worst of the four lines between its feet. loads: [(kg, at)]."""
    T = it.pose(**even(it, f, q)); M = masses(it, T) + [(m, np.array(a, float)) for m, a in loads]; F = list(feet(it, f).values()); c = sum(F) / 4; worst = (1e9, 0, 0)
    for a, b in zip(F, F[1:] + F[:1]):
        e = b - a; n = np.array([-e[2], 0, e[0]]); n /= np.linalg.norm(n); n = n if (c - a) @ n > 0 else -n      # n points in, over the truck
        m = [(k * 9.81 * ((p - a) @ n)) for k, p in M]; hold, tip = sum(x for x in m if x > 0), -sum(x for x in m if x < 0); worst = min(worst, (hold / max(tip, 1), hold / 1000, tip / 1000))
    return worst
def load_at(it, f, q):
    """Where a load hangs or stands: the crane's hook, or the bucket's floor; and how far that is from the slewing middle over the ground."""
    k = 'hook' if 'hook' in f else 'bucket_floor'; T = it.pose(**even(it, f, q)); p = it.place(T, f[k]['body'], f[k]['at']); c = it.joints['slew']['at']; return p, math.hypot(p[0] - c[0], p[2] - c[2])
def arms(it, f):
    """Ways to hold the boom: flat to steep, shorter to longer; the light truck's upper boom stretched on from the lower one."""
    R = [n for n in it.joints if n.startswith('reach')]; hi = it.limits(it.joints['lower'])[1]
    for l in np.arange(0, hi + .1, 5):
        for k in np.linspace(0, 1, 41): yield {'lower': l, **{n: it.limits(it.joints[n])[1] * k for n in R}, **({'upper': 170.} if 'upper' in it.joints else {})}
        if 'upper' in it.joints:
            for u in range(int(l) + 60, 170, 10): yield {'lower': l, 'reach': 3., 'upper': float(u)}
TURNS = np.radians(np.arange(-175, 176, 5))
def _sums(it, f):
    """For every way to hold the boom: how far out the load is, and for each turn and each line between two feet the holding and the tipping
    moment of the truck itself (Nm) and the load's arm (m, negative when it tips)."""
    if hasattr(it, '_sums'): return it._sums
    F_ = list(feet(it, f).values()); c = sum(F_) / 4; E = []
    for a, b in zip(F_, F_[1:] + F_[:1]): e = b - a; n = np.array([-e[2], 0, e[0]]); n /= np.linalg.norm(n); E.append((a, n if (c - a) @ n > 0 else -n))
    still = {'chassis', *('leg_' + n for n in ('fl', 'fr', 'rl', 'rr'))}; ax = np.array(it.joints['slew']['at'], float); out = []; fixed = [(b['mass'], middle(b)) for n, b in it.bodies.items() if n in still] + masses(it, it.pose())[len(it.bodies):]
    for q in arms(it, f):
        T = it.pose(**even(it, f, q)); P = [(b['mass'], it.place(T, n, middle(b))) for n, b in it.bodies.items() if n not in still]; at, r = load_at(it, f, q); H, U, A = [], [], []
        turn = lambda p: np.stack([np.cos(TURNS) * (p - ax)[0] + np.sin(TURNS) * (p - ax)[2], 0 * TURNS, -np.sin(TURNS) * (p - ax)[0] + np.cos(TURNS) * (p - ax)[2]], 1) + ax
        for a, n in E:
            m = np.array([[k * 9.81 * ((p - a) @ n)] * len(TURNS) for k, p in fixed] + [k * 9.81 * ((turn(p) - a) @ n) for k, p in P]); H.append(np.where(m > 0, m, 0).sum(0)); U.append(-np.where(m < 0, m, 0).sum(0)); A.append((turn(at) - a) @ n)
        out.append((r, q, np.array(H), np.array(U), np.array(A)))
    it._sums = out; return out
def worst(it, f, kg, radius, tol=.35):
    """The least holding ratio with `kg` as near as may be to `radius` out, over every turn of the boom and every way to hold it: (ratio, kNm, kNm, pose)."""
    W = (1e9, 0, 0, None)
    for r, q, H, U, A in _sums(it, f):
        if abs(r - radius) > tol: continue
        L = kg * 9.81 * A; h, u = H + np.maximum(L, 0), U + np.maximum(-L, 0); x = h / np.maximum(u, 1); i = np.unravel_index(np.argmin(x), x.shape)
        if x[i] < W[0]: W = (x[i], h[i] / 1000, u[i] / 1000, dict(q, slew=float(np.degrees(TURNS[i[1]]))))
    return W
def farthest(it, f): return max(s[0] for s in _sums(it, f))
def chart(it, f, safe=1.33, top=3000):
    """[metres out, kg]: what the boom may carry there with a third of the holding moment to spare. Ends at the first 0."""
    C = []; far = farthest(it, f)
    for R in [x for x in range(4, 40, 2) if x < far - .5] + [far]:
        kg = top
        for r, q, H, U, A in _sums(it, f):
            if abs(r - R) <= .35: m = A < -.01; kg = min([kg, *((H[m] / safe - U[m]) / (-A[m] * 9.81))])
        C.append([math.floor(R * 10) / 10, max(0, int(kg // 10 * 10))])
        if kg <= 0: break
    return C

def deep(it, f, lower, reach, lift=.10):
    """How deep the auger's point gets under flat ground, fed all the way, with the truck lifted that much on its legs."""
    q = dict(lower=lower, reach_a=min(reach, 4.4), reach_b=max(0, reach - 4.4), hang=True, auger_feed=it.joints['auger_feed']['max']); T = it.pose(**even(it, f, q)); return -(it.place(T, 'auger', f['auger_tip']['at'])[1] + lift)
def strain(it, f, joint):
    """The most a boom's hinge has to hold, Nm: the weight beyond it with the load the chart allows there."""
    j = it.joints[joint]; kids = {j['child']}
    for _ in it.bodies: kids |= {c for c, k in it.J.items() if k['parent'] in kids}
    C = chart(it, f); worst_ = 0
    for q in arms(it, f):
        T = it.pose(**even(it, f, q)); at, r = load_at(it, f, q); kg = np.interp(r, [c[0] for c in C], [c[1] for c in C]); o = it.place(T, j['parent'], j['at'])
        if C[-1][1] == 0 and r > C[-1][0]: continue                             # the code does not let the boom go there
        worst_ = max(worst_, abs(sum(m * 9.81 * (p - o)[2] for m, p in [(b['mass'], it.place(T, n, middle(b))) for n, b in it.bodies.items() if n in kids] + [(kg, at)])))
    return worst_
