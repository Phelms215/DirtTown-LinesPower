"""Poses every truck and looks for anything that sticks through anything else; also what the game asks of item files, the lift rams' lengths
and the tipping moment. usage: check.py <models folder> <items folder>          Ends with 1 when something is wrong."""
import collections, itertools, math, os, random, re, sys, tomllib
from concurrent.futures import ProcessPoolExecutor
from quiet import workers
sys.dont_write_bytecode = True
import numpy as np
from overlap import boxes_meet, triangles_meet
from rig import Item, allowed, even, over, parts, rot
M, S = (sys.argv[1:3] if len(sys.argv) > 2 else ('build/lines_power/lines_power_models', 'build/lines_power_items/official/lines_power'))
TRUCKS = ('bucket_truck', 'bucket_crane', 'crane_digger', 'cherry_picker')
CRANES = ('bucket_crane', 'crane_digger')
F = tomllib.load(open(f'{M}/figures.toml', 'rb')); ITEMS = {}; OPEN = 60
def item(n):
    if n not in ITEMS: ITEMS[n] = Item(S, 'lp_' + n)
    return ITEMS[n]

def tube(a, b, r, n=8):
    """A closed tube of triangles between two points: a rope or a pole that is not part of the item."""
    a, b = np.array(a, float), np.array(b, float); z = (b - a) / np.linalg.norm(b - a); x = np.cross((1, 0, 0) if abs(z[0]) < .9 else (0, 1, 0), z); x /= np.linalg.norm(x); y = np.cross(z, x)
    c = [r * (math.cos(t) * x + math.sin(t) * y) for t in np.arange(n) * 2 * math.pi / n]; T = []
    for i in range(n): p, q = c[i], c[(i + 1) % n]; T += [[a + p, a + q, b + q], [a + p, b + q, b + p], [a, a + q, a + p], [b, b + p, b + q]]
    return np.array(T)

# Bodies that are meant to be in one another: the sections of a boom, and what hangs in a line on small pins. Their drawn parts are still tested, only not their solid boxes.
NEST = [{'lower', 'mid', 'tip'}, {'lower', 'ext_a', 'ext_b', 'ext_c', 'tip'}, {'swivel', 'hanger', 'block', 'head'}, {'swivel', 'tip'}, {'mast', 'kelly', 'auger'}]
def sides(t, z):
    """Without the ends: a boom's section goes through the closed end of the one round it, a rod through its barrel's."""
    n = np.cross(t[:, 1] - t[:, 0], t[:, 2] - t[:, 0]); return t[np.abs(n @ z) < .99 * np.linalg.norm(n, axis=1)]
def lift(P, T):
    """The lift ram against the boom and the turret, but not against the two pins it hangs on."""
    B, R = P['lift_barrel'][1], P['lift_rod'][1]; a, b = B.mean((0, 1)), R.mean((0, 1)); z = (b - a) / np.linalg.norm(b - a); x = [triangles_meet(sides(B, z), sides(R, z)), triangles_meet(B, P['lower'][1])]
    y = triangles_meet(B, P['turret'][1]); e = B.reshape(-1, 3); foot = e[np.argmin(e @ z)]; return np.concatenate(x + [y[np.linalg.norm(y - foot, axis=1) > .45] if len(y) else y])
def clash(n, q, pole=False, boxes=True):
    """[(body, body, what, where)] of everything that meets in this pose."""
    it, f = item(n), F[n]; T = it.pose(**even(it, f, q)); P = it.mesh(T, True); tri = collections.defaultdict(list); out = []
    for part, (b, w, _) in P.items(): tri[b].append(w)
    tri = {b: np.concatenate(w) for b, w in tri.items()}; at = lambda k: it.place(T, f[k]['body'], f[k]['at']); extra = {}; B = {}; box = lambda b: B[b] if b in B else B.setdefault(b, it.boxes(T, b))
    if n in CRANES:
        extra['line'] = np.concatenate([tube(at('line_drum') + (0, .012, 0), at('line_roller'), .011), tube(at('line_roller'), at('line_sheave') + (0, .02, 0), .011)] + ([tube(at('line_end'), at('hook_top'), .011)] if q.get('hoist', 0) > .02 else []))
        if pole:                                                                # it stands in the claws, its eye at the hook's height
            c = at('claw_middle'); up = at('hook')[1] - 9.2; z = T['turret'][0] @ (0, 0, -1); extra['pole'] = np.concatenate([tube((c[0], up, c[2]), (c[0], up + 12, c[2]), .14, 12), tube(np.array((c[0], up + 11.55, c[2])) + z * .175 - np.cross((0, 1, 0), z) * 1.2, np.array((c[0], up + 11.55, c[2])) + z * .175 + np.cross((0, 1, 0), z) * 1.2, .06)])
    for a, b in itertools.combinations(tri, 2):
        if {a, b} == {'turret', 'lower'}: x = lift(P, T); out += [(a, b, 'ram', x.mean(0))] if len(x) else []
        if it.jointed(a, b):                                                    # may touch round their own joint
            j = it.J[a] if a in it.J and it.J[a]['parent'] == b else it.J[b]
            if j['kind'] != 'hinge': continue
            x = triangles_meet(*[np.concatenate([w for p, (b_, w, _) in P.items() if b_ == b and not p.startswith('lift_')]) for b in (a, b)])
            if len(x):
                R, t = T[j['parent']]; o, d = R @ np.array(j['at'], float) + t, R @ np.array(j['axis'], float); r = np.linalg.norm(np.cross(x - o, d / np.linalg.norm(d)), axis=1)
                if (r > .60).any(): out.append((a, b, 'drawn', x[r > .60].mean(0)))
            continue
        u, v = tri[a], tri[b]
        if any({a, b} <= s for s in NEST[:2]): z = T['lower'][0] @ (0, 0, 1.); u, v = sides(u, z), sides(v, z)
        x = triangles_meet(u, v)
        if len(x): out.append((a, b, 'drawn', x.mean(0)))
        elif boxes and not any({a, b} <= s for s in NEST):
            for i in box(a):
                k = [j for j in box(b) if boxes_meet(i, j, .03) > 0]
                if k: out.append((a, b, 'solid', i[0] * .5 + k[0][0] * .5)); break
    for e, w in extra.items():
        for b in tri:
            if (e == 'line' and b in ('drum', 'tip', 'block', 'hanger', 'swivel')) or (e == 'pole' and b in ('claw_l', 'claw_r', 'block')): continue
            x = triangles_meet(tri[b], w)
            if len(x): out.append((b, e, 'drawn', x.mean(0)))
    return out
def job(a): return a, clash(a[0], a[1], **(a[2] if len(a) > 2 else {}))
def run(jobs):
    with ProcessPoolExecutor(workers()) as X: return list(X.map(job, jobs, chunksize=max(1, min(16, len(jobs) // 64))))
def tell(R):
    by = collections.OrderedDict()
    for a, h in R:
        for x, y, w, c in h: by.setdefault((a[0], x, y, w), []).append((a[1:], c))
    for k, v in by.items(): print('  MEET %-14s %-9s %-9s %-6s %4d poses, first %s at %s' % (*k, len(v), v[0][0], np.round(v[0][1], 2)))
    return len(by)

def corners(n):
    """The poses worth looking at on purpose: stowed, the boom at its limits turned to eight sides, the auger down, claws open and shut, the bucket turned, a pole held."""
    it, f, J = item(n), F[n], [(n, {})]; R = [k for k in it.joints if k.startswith('reach')]; full = lambda k: {r: it.limits(it.joints[r])[1] * k for r in R}; lo, hi = it.limits(it.joints['lower']); add = lambda q, **k: J.append((n, q, k)) if allowed(f, q, it) else None
    for s in (-175, -135, -90, -45, -20, 0, 20, 45, 90, 135, 175):
        for l in sorted({lo, 0, 2, 4, 8, 12, 20, 22, 28, 34, 40, 60, hi} & set(range(-90, 91)) | {lo, hi}):
            for k in (0, .5, 1):
                q = dict(slew=s, lower=l, **full(k))
                if n == 'bucket_truck':
                    for u in (0, 20, 45, 60, 90, 130, 170): add(dict(q, upper=u))
                elif n == 'cherry_picker':
                    for t in (-90, 0, 90): add(dict(q, turn=t))
                else:
                    for t in ((0, 90, 180) if n == 'bucket_crane' else (None,)):
                        p = dict(q, **({} if t is None else dict(turn=t)))
                        for c in (0, OPEN): add(dict(p, claw_l=c, claw_r=c, hoist=.5))
                        add(dict(p, hang=True)); add(dict(p, hang=True, auger_feed=2.8))
                        if not over(f, item(n).place(it.pose(**even(it, f, p)), 'head', f['claw_middle']['at'])): add(p, pole=True)
    return J
def chance(n, N, seed=7):
    """N poses drawn by lot from all that the guards allow, the joints' limits more often than the rest."""
    R = random.Random(seed); it, f, J = item(n), F[n], []
    while len(J) < N:
        q = {}
        for k in it.joints:
            if k in ('level', 'plumb', 'sway', 'spin', 'winch', 'auger_swing', 'auger_feed', 'hoist') or k.startswith('leg'): continue
            lo, hi = it.limits(it.joints[k]); q[k] = R.choice((lo, hi, R.uniform(lo, hi), R.uniform(lo, hi)))
        if R.random() < .4: q['lower'] = R.uniform(0, 30)
        if n in CRANES:
            q['claw_l'] = q['claw_r'] = R.choice((0, R.uniform(0, OPEN), OPEN)); q['hoist'] = R.uniform(0, 3); m = R.random()
            if m < .4: q.update(hang=True, auger_feed=R.choice((0, R.uniform(0, 2.8), 2.8)))
            elif m < .7: q['auger_swing'] = max(0, 90 - q['lower']) * R.random()
        if allowed(f, q, it): J.append((n, q))
    return J

def files():
    """What the game asks of the files, and that no name can meet another mod's."""
    bad = 0; D = tomllib.load(open(f'{S}/mod.toml', 'rb')); listed = [i['id'] for i in D['item']]
    def wrong(t): nonlocal bad; bad += 1; print('  WRONG', t)
    for i in D['item']:
        t = tomllib.load(open(f"{S}/{i['file']}", 'rb'))
        if set(i) != {'id', 'file'} or i['file'] != i['id'] + '.toml' or re.search(r'_\d+$', i['id']) or not i['id'].startswith('lp_'): wrong(('name', i))
        if 'scripts' in t or 'drawbar' in t: wrong((i['id'], 'has scripts or a drawbar'))
        for b in t['body']:
            if not 5 <= b['mass'] <= 100000 or len(b['shape']) > 60: wrong((i['id'], b['name'], b['mass'], len(b['shape'])))
        if len(t.get('control', [])) > 32 or len(t.get('joint', [])) > 32: wrong((i['id'], 'too many controls or joints'))
        have = {b['name'] for b in t['body']}; mesh = parts(f"{S}/{t['model']['file']}")
        for b in t['body']:
            if b.get('part', 'body') not in mesh: wrong((i['id'], 'no part', b['part']))
        for j in t.get('joint', []):
            if not {j['parent'], j['child']} <= have: wrong((i['id'], j['name']))
        J = {j['name'] for j in t.get('joint', [])}
        for r in t.get('ram', []):
            if r['joint'] not in J or r['pump'] != 'hand': wrong((i['id'], 'ram', r['name']))
            if set(r) - {'name', 'joint', 'pump', 'rate', 'rate_deg', 'relief', 'inertia'}: wrong((i['id'], r['name'], 'the game refuses float_relief and the like on a hand pump', set(r)))
        free = J - {r['joint'] for r in t.get('ram', [])} - {'plumb', 'sway'}
        if free: wrong((i['id'], 'joints without a ram', free))
        if 'recovery' in t and len({r.get('name') for r in t['recovery'] if r.get('name')}) != len([r for r in t['recovery'] if r.get('name')]): wrong((i['id'], 'two places of the same name'))
        n = i['id'][3:]
        for k, v in F.get(n, {}).items():
            if isinstance(v, dict) and 'body' in v and v['body'] not in have: wrong((n, k, v['body']))
    for f in os.listdir(S) + os.listdir(M):
        if not f.startswith('lp_') and f not in ('mod.toml', 'figures.toml'): wrong(f)
    both = set(os.listdir(S)) & set(os.listdir(M))
    if both: wrong(('in both folders', both))
    print('files: %d items, %d wrong' % (len(listed), bad)); return bad

def bundle():
    """The six poles among themselves, and the bundle on its trailer; the reel on its trailer; the transformer on its pole."""
    bad = 0; tri = lambda p: np.concatenate([q[2] for q in parts(p).values()]); half = np.diag([-1., 1., -1.])
    def meet(what, a, b, eps=2e-3):
        nonlocal bad; x = triangles_meet(a, b, eps); print('  %-34s %s' % (what, 'clear' if not len(x) else 'MEETS at %s' % x.mean(0).round(2))); bad += len(x) > 0
    B = tri(f'{S}/lp_pole_bundle.mesh') @ half.T + F['pole_trailer']['bundle']['at']; t = item('pole_trailer'); P = t.mesh(t.pose())[0]; z = B[:, :, 2]
    meet('bundle on the pole trailer', B, P)
    w = item('wire_trailer'); keep = [v[1] for n, v in w.mesh(w.pose(), True).items() if n != 'body']; full = tri(f'{M}/lp_trailer_reel.mesh') + F['wire_trailer']['shaft']['at']; body = w.mesh(w.pose(), True)['body'][1]
    k = np.linalg.norm(body[:, :, 1:] - np.array(F['wire_trailer']['shaft']['at'])[1:], axis=2).max(1) > .06                                   # but for the shaft it turns on
    meet('reel on the wire trailer', full, np.concatenate([body[k]] + keep))
    pole = tri(f'{S}/lp_pole.mesh'); up = rot((1, 0, 0), 90); hung = (tri(f'{M}/lp_transformer_hung.mesh') @ np.diag([-1., 1., -1.]).T) @ up.T + F['pole']['transformer']['at']
    meet('transformer on its pole', hung, pole)
    return bad

if __name__ == '__main__':
    import tipping
    bad = files() + bundle()
    for n in TRUCKS:
        it, f = item(n), F[n]; lo, hi = it.limits(it.joints['lower']); D = []
        for l in np.linspace(lo, hi, 60): T = it.pose(lower=l); D.append(np.linalg.norm(it.place(T, 'lower', it.P['lift_rod'][1]) - it.place(T, 'turret', it.P['lift_barrel'][1])))
        b, r = f['lift_ram']; ok = b <= min(D) + .01 and r <= min(D) + .01 and b + r >= max(D) + .05; bad += not ok; print('%s: lift ram %.2f to %.2f m between its pins, barrel %.2f + rod %.2f: %s' % (n, min(D), max(D), b, r, 'fits' if ok else 'DOES NOT FIT'))
        w = tipping.worst(it, f, 450, 10); ok = w[0] > 1; bad += not ok; print('  450 kg 10 m out: holds %.0f kNm against %.0f, %.2f times%s' % (w[1], w[2], w[0], '' if ok else ' IT TIPS'))
        for k in ('lower', 'upper'):
            if k in it.joints: need, has = tipping.strain(it, f, k), next(r['relief'] for r in it.D['ram'] if r['joint'] == k); ok = has > 1.25 * need; bad += not ok; print('  ram of %s: needs %.0f kNm at most, has %.0f%s' % (k, need / 1000, has / 1000, '' if ok else ' TOO WEAK'))
        if n in CRANES: d = tipping.deep(it, f, 4, 1); bad += d < 2.2; print('  auger: %.2f m deep with the boom 4 degrees up, 1 m out and the truck lifted 10 cm%s' % (d, '' if d >= 2.2 else ' TOO LITTLE'))
        J = corners(n) + chance(n, 1500); bad += tell(run(J)); print('  %d poses looked at' % len(J), flush=True)
    print('all well' if not bad else '%d things wrong' % bad); sys.exit(bool(bad))
