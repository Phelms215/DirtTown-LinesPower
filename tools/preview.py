"""Draws the built models as PNG pictures, to look at them without the game.
usage: preview.py <models folder> <items folder> <folder for the pictures> [name ...]"""
import os, struct, sys, zlib
from concurrent.futures import ProcessPoolExecutor
from quiet import workers
import tomllib
import numpy as np
sys.dont_write_bytecode = True
from rig import Item, even, parts, rot

def load(path): P = parts(path); return np.concatenate([p[2] for p in P.values()]), np.concatenate([p[3] for p in P.values()])
def put(mesh, at=(0, 0, 0), yaw=0, scale=(1, 1, 1), pitch=0): R = rot((0, 1, 0), yaw) @ rot((1, 0, 0), pitch); return (mesh[0] * scale) @ R.T + at, mesh[1]
def ground(x0, x1, z0, z1, n=1.0, y=-.002):
    T, C = [], []
    for i, x in enumerate(np.arange(x0, x1, n)):
        for k, z in enumerate(np.arange(z0, z1, n)):
            a, b, c, d = (x, y, z), (x, y, z + n), (x + n, y, z + n), (x + n, y, z); T += [(a, b, c), (a, c, d)]; C += [(146, 120, 88) if (i + k) % 2 else (140, 114, 83)] * 2
    return np.array(T, float), np.array(C, float)

def draw(meshes, eye, at, w=900, h=640, f=2.1, fine=2):
    T = np.concatenate([m[0] for m in meshes]); C = np.concatenate([m[1] for m in meshes]); W, H = w * fine, h * fine
    eye, at = np.array(eye, float), np.array(at, float); z = at - eye; z /= np.linalg.norm(z); x = np.cross(z, (0, 1, 0)); x /= np.linalg.norm(x); y = np.cross(x, z)
    N = np.cross(T[:, 1] - T[:, 0], T[:, 2] - T[:, 0]); N /= np.linalg.norm(N, axis=1)[:, None] + 1e-12; keep = ((T - eye) @ z > .02).all(1) & (np.einsum('ij,ij->i', N, T[:, 0] - eye) < 0)
    T, C, N = T[keep], C[keep], N[keep]; L = np.array([.45, .8, .4]); L /= np.linalg.norm(L); col = C * (.45 + .55 * np.clip(N @ L, 0, 1))[:, None]
    Q = T - eye; cz = Q @ z; X = W / 2 + Q @ x / cz * f * H / 2; Y = H / 2 - Q @ y / cz * f * H / 2; img = np.full((H, W, 3), (176, 198, 214), float); zb = np.zeros((H, W))
    for i in range(len(T)):
        px, py, iz = X[i], Y[i], 1 / cz[i]; x0, x1, y0, y1 = max(int(px.min()), 0), min(int(px.max()) + 1, W - 1), max(int(py.min()), 0), min(int(py.max()) + 1, H - 1)
        if x0 > x1 or y0 > y1: continue
        d = (px[1] - px[0]) * (py[2] - py[0]) - (px[2] - px[0]) * (py[1] - py[0])
        if abs(d) < 1e-9: continue
        gx, gy = np.arange(x0, x1 + 1)[None] + .5, np.arange(y0, y1 + 1)[:, None] + .5
        u = ((gx - px[0]) * (py[2] - py[0]) - (px[2] - px[0]) * (gy - py[0])) / d; v = ((px[1] - px[0]) * (gy - py[0]) - (gx - px[0]) * (py[1] - py[0])) / d
        q = iz[0] + u * (iz[1] - iz[0]) + v * (iz[2] - iz[0]); zz = zb[y0:y1 + 1, x0:x1 + 1]; m = (u >= 0) & (v >= 0) & (u + v <= 1) & (q > zz); zz[m] = q[m]; img[y0:y1 + 1, x0:x1 + 1][m] = col[i]
    return img.reshape(h, fine, w, fine, 3).mean((1, 3)).clip(0, 255).astype('u1')

def png(path, a):
    h, w, _ = a.shape; raw = b''.join(b'\0' + a[i].tobytes() for i in range(h)); c = lambda t, d: struct.pack('>I', len(d)) + t + d + struct.pack('>I', zlib.crc32(t + d))
    with open(path, 'wb') as f: f.write(b'\x89PNG\r\n\x1a\n' + c(b'IHDR', struct.pack('>2I5B', w, h, 8, 2, 0, 0, 0)) + c(b'IDAT', zlib.compress(raw)) + c(b'IEND', b''))
def sheet(path, pictures, across=2):
    rows = [np.concatenate(pictures[i:i + across], 1) for i in range(0, len(pictures), across)]; png(path, np.concatenate([r for r in rows if r.shape == rows[0].shape], 0))

def flicker(meshes, near=.0012):
    """Pairs of faces that look the same way, lie in one plane, overlap, and differ in colour: those shimmer in the game."""
    T = np.concatenate([m[0] for m in meshes]); C = np.concatenate([m[1] for m in meshes]); N = np.cross(T[:, 1] - T[:, 0], T[:, 2] - T[:, 0]); A = np.linalg.norm(N, axis=1); ok = A > 1e-8; T, C, N = T[ok], C[ok], N[ok] / A[ok][:, None]
    D = np.einsum('ij,ij->i', N, T[:, 0]); order = np.argsort(D); bad = []
    for a_, i in enumerate(order):
        for j in order[a_ + 1:]:
            if D[j] - D[i] > near: break
            if N[i] @ N[j] < .9999 or np.abs(C[i] - C[j]).max() < 1: continue
            u = T[i][1] - T[i][0]; u /= np.linalg.norm(u); v = np.cross(N[i], u); a, b = [np.stack([t @ u, t @ v], 1) for t in (T[i], T[j])]; apart = False
            for s, o in ((a, b), (b, a)):                                       # do they overlap by more than a millimetre?
                for k in range(3):
                    e = s[(k + 1) % 3] - s[k]; m = np.array([-e[1], e[0]]) / (np.linalg.norm(e) + 1e-12); p, q = s @ m, o @ m
                    apart |= p.max() < q.min() + .001 or q.max() < p.min() + .001
            if not apart: bad.append((T[i].mean(0).round(3).tolist(), C[i].tolist(), C[j].tolist()))
    return bad

if __name__ == '__main__':
    M, S, OUT = sys.argv[1:4]; only = sys.argv[4:]; os.makedirs(OUT, exist_ok=True); F = tomllib.load(open(f'{M}/figures.toml', 'rb')); JOBS = []
    def add(name, views, across=2, **k):                                        # views: (meshes, eye, at) or (meshes, eye, at, zoom)
        if not only or any(name.startswith(o) for o in only): JOBS.append((name, views, across, k))
    want = lambda n: not only or any(o.startswith(n) or n.startswith(o) for o in only)
    def rod(a, b, r=.011, col=(30, 32, 35)):                                    # a line, as the mod's code will draw it
        T, C = load(f'{M}/lp_hook_line.mesh'); a, b = np.array(a, float), np.array(b, float); L = np.linalg.norm(b - a); z = (b - a) / L; x = np.cross((1, 0, 0) if abs(z[0]) < .9 else (0, 1, 0), z); x /= np.linalg.norm(x); y = np.cross(z, x); return (T * (r, r, L)) @ np.stack([x, y, z]) + (a + b) / 2, np.full(C.shape, col, float)
    def rigged(name, **q):
        """A truck in a pose, with its hook line, standing on its legs when they are down."""
        it, info = Item(S, 'lp_' + name), F[name]; T = it.pose(**even(it, info, q)); out = [it.mesh(T)]
        if 'line_drum' in info: P = [it.place(T, info[k]['body'], info[k]['at']) for k in ('line_drum', 'line_roller', 'line_sheave', 'line_end', 'hook_top')]; out += [rod(P[0], P[1]), rod(P[1], P[2])] + ([rod(P[3], P[4])] if np.linalg.norm(P[4] - P[3]) > .01 else [])
        up = q.get('leg_fl', 0) * .93675 - .50; up = max(up, 0); return [put(m, (0, up, 0)) for m in out]
    LEGS = {n: .60 for n in ('leg_fl', 'leg_fr', 'leg_rl', 'leg_rr')}; far = lambda e, a, k=1.0: tuple(np.array(a) + (np.array(e) - a) * k)
    s = lambda n: load(f'{S}/lp_{n}.mesh'); m = lambda n: load(f'{M}/lp_{n}.mesh')
    for n in ('bucket_truck', 'bucket_crane', 'crane_digger', 'cherry_picker'):
        if not want(n): continue
        g = ground(-9, 9, -11, 10); at = (0, 2.0, -1); st = [g] + rigged(n); add(n + '_stowed', [(st, (9.5, 5.0, 8.5), at), (st, (-8.5, 4.4, -11.5), at), (st, (15, 3.0, -1.2), (0, 2.0, -1.2), 2.2), (st, (4.5, 9.5, -11), (0, 2.4, -2.6))])
        G = ground(-16, 16, -24, 16, 2.0)
        if n == 'bucket_truck':
            a = [G] + rigged(n, **LEGS, slew=-55, lower=62, upper=95, reach=2.0); add(n + '_up', [(a, (17, 6, 13), (1, 4.6, -2)), (a, (-14, 8, -14), (1, 4.6, -2))]); b = [G] + rigged(n, **LEGS, slew=40, lower=35, upper=22); add(n + '_low', [(b, (12, 5, -13), (-1, 2.4, -3)), (b, (-13, 5, -10), (-1, 2.4, -3))])
        if n in ('bucket_crane', 'crane_digger'):
            t = dict(turn=90) if n == 'bucket_crane' else {}
            a = [G] + rigged(n, **LEGS, slew=-50, lower=52, reach_a=3.0, reach_b=3.0, hoist=4.0, **t); add(n + '_up', [(a, (22, 7, 10), (2, 5.2, -4)), (a, (-20, 9, -20), (3, 5.2, -4))])
            b = [G] + rigged(n, **LEGS, slew=0, lower=14, reach_a=1.0, hang=True, auger_feed=.5, claw_l=60, claw_r=60, hoist=.3, **t); add(n + '_auger', [(b, (-13, 4.4, -14), (0, 2.6, -4)), (b, (12, 4, -15), (0, 2.6, -5))]); near = (0, 4.9, -7.2); add(n + '_head', [(b, (3.6, 6.4, -10.8), near), (b, (-4.4, 5.6, -10.2), near), (b, (-3.4, 7.4, -4.6), near), (b, (4.4, 3.6, -8.0), near)])
            z = (0, 3.1, -5.9); add(n + '_rear', [(st, (2.8, 4.8, -9.6), z), (st, (-3.4, 4.6, -9.0), z), (st, (-2.6, 5.6, -3.6), (0, 3.2, -1.4)), (st, (4.6, 4.2, -6.4), z)])
        if n == 'cherry_picker': a = [ground(-20, 20, -24, 40, 4.0)] + rigged(n, **LEGS, slew=-60, lower=62, reach_a=6, reach_b=6, reach_c=6, reach_d=6, turn=40); add(n + '_up', [(a, (52, 16, 26), (-8, 15, -2)), (a, (-40, 10, -40), (-8, 15, 0))]); b = [G] + rigged(n, **LEGS, slew=-40, lower=20, turn=-60); add(n + '_low', [(b, (-15, 6, 13), (-3, 4, 1)), (b, (6, 7, 16), (-3, 4, 1))]); add(n + '_bucket', [(st, (3.2, 3.0, 9.0), (0, 1.8, 5.8)), (st, (.62, 2.946, 2.12), (.4, 2.0, 9.0), 1.3)])
        if n != 'cherry_picker': add(n + '_seat', [(st, (.62, 2.946, 2.12), (.5, 2.0, 9.0), 1.3), (st, (0, 4.6, 3.2), (0, 2.6, -4.0), 1.5)])
    g = ground(-8, 8, -9, 10)
    if want('pole_trailer'):
        it = Item(S, 'lp_pole_trailer'); a = [g, it.mesh(it.pose())]; o = F['pole_trailer']['bundle']['at']; B = [put(s('pole_bundle'), o, 180)]; add('pole_trailer', [(a, (6, 4, 8.5), (0, .8, 1.6)), (a, (-5, 3.2, -6.5), (0, .8, 1.6)), (a + B, (8, 4, 10), (0, 1.0, 0)), (a + B, (-6.5, 3.6, -11), (0, 1.0, 0))])
    if want('pole'):
        a = [g, s('pole')]; add('pole', [(a, (4.5, 3.2, 9.5), (0, .3, 1.5)), (a, (1.6, 1.5, 7.6), (0, .25, 5.2)), (a, (1.0, 1.0, 5.4), (0, .25, 4.2)), (a, (.9, .9, 3.2), (0, .25, 2.3))]); a = [g, s('pole_bundle')]; add('pole_bundle', [(a, (5.5, 3.6, 10), (0, .5, 1.0)), (a, (2.6, 1.7, 8.8), (0, .5, 5.6)), (a, (-4.5, 2.5, -8), (0, .5, -1)), (a, (2.2, 1.7, 1.6), (0, .7, 0))])
        up = lambda p, at=(0, 0, 0): (p[0] @ rot((1, 0, 0), -90).T + at, p[1]); H = 5.20; O = np.array(F['pole']['transformer']['at']); c = lambda q: rot((1, 0, 0), -90) @ np.array(q, float); top = [up(s('pole'))] + [put(m('insulator'), c(F['pole']['insulator_%d' % i]['at'])) for i in (1, 2, 3)] + [put(m('transformer_hung'), c(O), 180)] + [put(m('bolt'), c(F['pole']['transformer_bolt_%d' % i]['at']) + (0, 0, -.06), 180) for i in (1, 2)]
        add('pole_top', [(top, (2.4, 6.6, -3.2), (0, 5.1, 0)), (top, (-1.5, 4.0, -1.6), (0, 4.4, -.3)), (top, (2.2, 5.2, 2.4), (0, 5.1, 0)), (top, (0, 6.0, -2.6), (.4, 5.9, 0))])
    if want('tower') or want('flatbed'):
        P = lambda n, q: np.array(F[n][q]['at']); UP = np.array([[1, 0, 0], [0, 0, -1], [0, 1, 0]], float).T     # a section stood up: its z is up, its y looks back
        def lay(n, rear, front, roll=0):                                        # with what it lies on along the line from rear to front, its middle over the middle of that
            a, b = P(n, 'under_rear'), P(n, 'under_front'); Q = rot((0, 0, 1), roll); a, b = Q @ a, Q @ b; tilt = np.degrees(np.arctan2(front[1] - rear[1], front[2] - rear[2]) - np.arctan2(b[1] - a[1], b[2] - a[2]))
            R = rot((1, 0, 0), -tilt) @ Q; m = R @ P(n, 'middle'); u = R @ P(n, 'under_rear'); z = (rear[2] + front[2]) / 2 - m[2]; y = rear[1] + (front[1] - rear[1]) * (z + u[2] - rear[2]) / (front[2] - rear[2]) - u[1]; return R, np.array([-m[0], y, z])
        def at(n, R, o): T, C = s(n); return T @ R.T + o, C
        d = P('flatbed', 'deck'); deck = (d - (0, 0, 4), d + (0, 0, 4)); it = Item(S, 'lp_flatbed')
        def load_(n, on=None, roll=0):
            R, o = lay(n, *(on or deck), roll); return at(n, R, o), None if n == 'tower_arm' else (R @ P(n, 'over_rear') + o, R @ P(n, 'over_front') + o)
        fg = ground(-8, 8, -9, 10); fb = [fg, it.mesh(it.pose())]; b, over = load_('tower_base'); c, _ = load_('tower_arm', over, 90); m1, over = load_('tower_middle'); t, _ = load_('tower_top', over)
        add('flatbed', [(fb, (6, 4, 8.5), (0, .8, 1.0)), (fb + [b, c], (9, 5, 10), (0, 1.8, 0)), (fb + [b, c], (-3, 3.2, -11), (0, 2.0, 0)), (fb + [m1, t], (9, 5, 10), (0, 1.8, 0))])
        h, up = 0., []
        for n in ('tower_base', 'tower_middle', 'tower_top'): up.append(at(n, UP, np.array([0, h, 0]) - UP @ P(n, 'foot'))); h += F[n]['tall']
        up.append(at('tower_arm', rot((0, 1, 0), 90), np.array([0, h, 0]))); G = ground(-12, 12, -12, 12, 2.0); print('tower: head at %.2f m, wires at %.2f' % (h, h + F['tower_arm']['tall']))
        add('tower', [([G] + up, (16, 13, 26), (0, 9.5, 0)), ([G] + up, (5, 7.5, 6), (0, 6.2, 0)), ([G] + up, (7, 21, 8), (0, 18, 0)), ([G] + [put(s(n), (x, 0, 0)) for n, x in (('tower_base', 4.5), ('tower_middle', 1.2), ('tower_top', -1.8), ('tower_arm', -4.2))], (7, 6, 11), (0, .6, 0))])
    if want('pole_chain'): b = [g, s('pole'), put(m('pole_chain'), (0, .165, 0))]; add('pole_chain', [(b, (1.6, 1.0, 1.4), (0, .2, 0)), (b, (-.9, .7, -.7), (0, .2, 0))])
    if want('bundle_chain'):                                                    # as it was made, and tipped onto its side
        b = [s('pole_bundle'), m('bundle_chain')]; tip = [((T @ rot((0, 0, 1), 90).T) + (.53, .5, 0), C) for T, C in b]; add('bundle_chain', [([g] + b, (3.2, 2.2, 3.4), (0, .5, 0)), ([g] + b, (1.3, 1.5, 1.0), (.1, .7, 0)), ([g] + tip, (3.2, 2.2, 3.4), (0, .5, 0)), ([g] + tip, (-3.0, 1.8, -2.6), (0, .5, 0))])
    if want('wire_trailer'):
        it = Item(S, 'lp_wire_trailer'); a = [g, it.mesh(it.pose()), put(m('trailer_bar'), F['wire_trailer']['shaft']['at'])]; b = a + [put(m('trailer_reel'), F['wire_trailer']['shaft']['at'])]; add('wire_trailer', [(a, (4, 3, 5), (0, 1, .6)), (b, (4, 3, 5), (0, 1.1, .6)), (b, (3.0, 2.6, -4.2), (0, 1.2, 0)), (b, (2.6, 2.5, 1.2), (.7, 1.8, 0))])
    if want('generator'): it = Item(S, 'lp_generator_trailer'); a = [g, it.mesh(it.pose())]; add('generator_trailer', [(a, (4, 2.6, 4.4), (0, 1, .7)), (a, (-3.4, 2.4, -3.6), (0, 1, .4))]); a = [g, s('generator'), put(m('breaker'), F['generator']['breaker']['at'])]; add('generator', [(a, (3, 2, 2.6), (0, .8, 0)), (a, (-2.8, 1.8, -2.4), (0, .8, 0)), (a, (1.8, 1.2, 1.3), (.5, .85, .75)), (a, (0, 3.6, 2.2), (0, .8, 0))])
    if want('station'):                                                         # each by itself, and all of them in a row as one builds it
        def piece(n):
            v = [s(n)]
            if 'breaker' in F[n]: v.append(put(m('breaker'), F[n]['breaker']['at']))
            if n == 'hv_switch': v += [put(m('hv_blade'), F[n]['blade_%d' % i]['at']) for i in (1, 2, 3)]
            return v
        G = ground(-7, 7, -7, 7)
        for n in ('hv_source', 'hv_switch', 'hv_breaker', 'hv_transformer', 'hv_bus', 'hv_house'): a = [G] + piece(n); add('station_' + n[3:], [(a, (6.4, 4.2, 6.0), (0, 1.8, 0)), (a, (-5.5, 3.2, -6.4), (0, 1.8, 0))])
        a = [G, s('hv_frame')]; add('station_frame', [(a, (9, 8, 13), (0, 4.6, 0)), (a, (3, 6.6, 6), (0, 8.6, 0))]); a = [g, s('hv_reel')]; add('station_reel', [(a, (3, 2.4, 2.8), (0, 1, 0)), (a, (-3.6, 1.2, .8), (0, 1, 0))])
        row = [ground(-10, 14, -4, 34, 2.0)]
        for n, z in (('hv_frame', 0), ('hv_switch', 7), ('hv_bus', 13), ('hv_breaker', 19), ('hv_transformer', 26)): row += [(T + (0, 0, z), C) for T, C in piece(n)]
        row += [put(s('hv_house'), (8, 0, 20))]; add('station_all', [(row, (24, 11, -6), (0, 2.5, 14)), (row, (17, 8, 36), (0, 2, 16))])
    if want('hookup'):
        for n in ('house', 'shop', 'warehouse'): a = [ground(-2, 2, -2, 2, .5), s('hookup_' + n)]; k = 1 if n == 'warehouse' else .62; add('hookup_crate_' + n, [(a, (1.9 * k, 1.7 * k, 2.3 * k), (0, .55 * k, 0)), (a, (-1.8 * k, 1.5 * k, -2.0 * k), (0, .55 * k, 0))])
        for n, v in (('house', [('house', 0, .225, .10)]), ('shop', [('shop', 0, .45, .14)]), ('warehouse', [('meter', -.35, .70, .195), ('main', .50, .725, .1475), ('gutter', 0, 1.55, .10)])):
            a = [(np.array([[(-3, -1.2, 0), (3, -1.2, 0), (3, 3, 0)], [(-3, -1.2, 0), (3, 3, 0), (-3, 3, 0)]], float), np.array([(176, 164, 140)] * 2, float))] + [put(m('wall_' + q), (x, y, z)) for q, x, y, z in v]
            for x, r, y in dict(house=[(0, .0275, .45)], shop=[(-.14, .04, .9)], warehouse=[(-.35, .05, 1.65), (-.1, .05, 1.65)])[n]: T, C = m('wall_pipe'); a += [((T * (r, r, 2.6 - y)) @ rot((1, 0, 0), -90).T + (x, (2.6 + y) / 2, .075), C), put(m('wall_cap'), (x, 2.6, .075), 0, (r, r, r))] + [((lambda T, C: ((T * (r * 1.2, r * 1.2, .04)) @ rot((1, 0, 0), -90).T + (x, q, .075), C))(*m('wall_strap'))) for q in (y + .2, 2.3)]
            add('hookup_wall_' + n, [(a, (1.5, 1.7, 2.6), (0, 1.2, 0)), (a, (-1.1, 1.0, 1.5), (0, .8, 0)), (a, (.9, 2.9, 1.0), (-.1, 2.4, 0)), (a, (.6, .7, 1.2), (0, .5, .1))])
        P = {n: s('plant_' + n) for n in ('switchgear', 'transformer', 'frame')}; G = ground(-7, 7, -7, 7); w = [rod((x, 7.65, 1.5), (x, 2.55, 1.5), .015) for x in (-.9, 0, .9)]; a = [G, (P['switchgear'][0] + (0, 0, -1.15), P['switchgear'][1]), (P['transformer'][0] + (0, 0, 1.05), P['transformer'][1]), (P['frame'][0] + (0, 0, 1.5), P['frame'][1]), put(m('breaker'), F['plant_switchgear']['breaker']['at'] + np.array((0, 0, -1.15)))] + w
        add('hookup_factory', [(a, (9, 6, 11), (0, 3.4, 0)), (a, (6, 2.6, 5), (0, 1.3, 0)), (a, (-6, 3.4, -6), (0, 1.3, 0)), (a, (3.4, 8.4, 5), (0, 7, 1.5))])
    if want('supply'): a = [g, s('supply'), put(m('breaker'), F['supply']['breaker']['at'])]; add('supply', [(a, (3.4, 3.0, 3.6), (0, 1.3, 0)), (a, (-3.6, 3.4, 2.2), (0, 1.3, 0))])
    if want('transformer'): a = [g, s('transformer')]; add('transformer', [(a, (1.5, 1.5, 1.7), (0, .7, 0)), (a, (-1.4, 1.2, -1.7), (0, .7, 0))])
    if want('big_reel'): a = [g, s('big_reel')]; add('big_reel', [(a, (3, 2.4, 2.8), (0, 1, 0)), (a, (-3.6, 1.2, .8), (0, 1, 0))])
    for n in ('house', 'workshop'):
        if not want(n): continue
        f = F[n]; x = f['meter']['at'][0]; a = [ground(-12, 12, -10, 10), s(n), put(m('meter'), f['meter']['at']), put(m('panel'), f['panel']['at'])] + [put(m('panel_breaker'), np.array(f['panel']['at']) + b) for b in F['panel']['breakers']]; z = f['meter']['at'][2]
        add(n, [(a, (13 if n == 'house' else 19, 6, 11 if n == 'house' else 15), (0, 1.8, 0)), (a, (-12 if n == 'house' else -18, 6, -11), (0, 1.8, 0)), (a, (x + 3.2, 2.6, z + 2.2), (x, 2.2, z - .3)), (a, (x + 1.1, 1.7, z - .1), (x, 1.45, z - .35))])
    for n, e in (('reels', (1.5, 1.2, 1.6)), ('insulators', (1.4, 1.1, 1.4)), ('splices', (1.0, .9, 1.1)), ('tools', (.8, 1.1, 1.1))):
        if want(n): a = [g, s(n)]; add(n, [(a, e, (0, .22, 0)), (a, (-e[0] * .9, e[1], -e[2] * .8), (0, .22, 0))])
    if want('hand'):
        g2 = ground(-2, 2, -2, 2, .25); row = [put(m(n), at) for n, at in (('drill', (-.55, .16, 0)), ('drill_bit', (-.55, .16, 0)), ('cutters', (-.25, .03, 0)), ('bag', (.05, .30, 0)), ('remote', (.38, .10, 0)), ('insulator', (.68, .18, 0)), ('splice', (.82, .03, 0)), ('splice_kit', (1.20, .111, 0)), ('bolt', (.92, .05, 0)))]
        add('hand_things', [([g2] + row, (.3, 1.0, 1.7), (.12, .1, 0)), ([g2] + row, (-.2, .8, -1.5), (.12, .1, 0)), ([g2] + row, (-.40, .55, .75), (-.35, .12, .05), 2.6), ([g2] + row, (.45, .45, .60), (.42, .12, 0), 2.6)])
        row = [put(m(n), at) for n, at in (('reel', (-1.3, .28, 0)), ('reel_empty', (-.65, .28, 0)), ('guide_reel', (0, .28, 0)), ('guide_reel_empty', (.65, .28, 0)), ('insulator_box', (1.3, 0, 0)), ('roller', (1.8, .21, 0)), ('board', (-1.9, .05, 0)))]; add('line_things', [([g2] + row, (1.2, 1.4, 2.8), (0, .2, 0)), ([g2] + row, (1.9, .9, 1.3), (1.3, .15, 0), 2.4)])
        row = [put(m('meter'), (0, .6, .4)), put(m('panel'), (0, .6, -.3)), put(m('breaker'), (0, .6, .7))] + [put(m('panel_breaker'), np.array((0, .6, -.3)) + b) for b in F['panel']['breakers']]; add('wall_things', [(row, (1.2, .9, .5), (0, .6, .1), 2.4), (row, (1.0, .7, -.6), (0, .6, -.2), 2.4)])
    if want('lights'):
        L = lambda n, at=(0, 0, 0), yaw=0: [put(m('lamp_' + n), at, yaw), put(m('lit_' + n), at, yaw)]; it = Item(S, 'lp_light_trailer'); k = F['light_trailer']['mast_stroke']; G = ground(-9, 9, -9, 10)
        a = [G, it.mesh(it.pose())]; b = [G, it.mesh(it.pose(mast_a=k, mast_b=k)), put(m('lit_trailer'), (0, 2 * k, 0))]; add('lights_trailer', [(a, (4.4, 2.8, 4.8), (0, 1.5, .5)), (a, (3.0, 2.2, -2.6), (0, 1.5, 0)), (b, (8, 4, 9), (0, 3.3, .3)), (b, (1.8, 7.4, 3.2), (0, 6.5, -.3))])
        a = [G, s('road_light'), put(m('lit_road'))]; z = [ground(-12, 12, -9, 36, 2.0)] + [put(q, (0, 0, d)) for d in (0, 15, 30) for q in (s('road_light'), m('lit_road'))] + [rod((0, 5.9, d), (0, 5.9, d + 15), .02) for d in (0, 15)]
        add('lights_road', [(a, (7, 4, 8.5), (.5, 3.4, 0)), (a, (3.8, 5.6, 2.4), (1.2, 6.6, 0)), (a, (-2.0, 1.9, 1.7), (0, .8, 0)), (z, (13, 6, -11), (0, 3.4, 9))])
        wall = (np.array([[(-2, -1.5, 0), (2, -1.5, 0), (2, 1.2, 0)], [(-2, -1.5, 0), (2, 1.2, 0), (-2, 1.2, 0)]], float), np.array([(176, 164, 140)] * 2, float)); g2 = ground(-3, 3, -3, 3, .5)
        add('lights_small', [([g2] + L('flood'), (1.8, 1.9, 2.4), (0, .8, 0)), ([g2] + L('flood'), (-1.4, 1.6, -1.9), (0, .9, 0)), ([wall] + L('lantern'), (.55, .25, .85), (0, 0, .05)), ([g2] + L('post') + [q for i in range(3) for q in L('path', (.9, 0, .9 - i * .9))], (2.6, 1.7, 2.9), (.2, 1.0, 0))])
        add('lights_close', [([g2] + L('post'), (.7, 2.3, .9), (0, 2.0, 0)), ([g2] + L('path'), (.4, .7, .6), (0, .4, 0)), ([g2] + [put(m('lamp_%s_carried' % n), (x, h, 0)) for n, x, h in (('flood', -1.0, .2), ('lantern', -.1, .2), ('path', .3, .32))] + [put(m('lamp_post_carried'), (0, .12, .8))], (.6, 1.5, 2.6), (0, .15, .2)), ([g2, m('lamp_flood')], (.5, 1.9, .8), (0, 1.55, 0))])
        for n in ('flood_lights', 'wall_lanterns', 'post_lamps', 'path_lights'): a = [g2, s(n)]; add('lights_crate_' + n, [(a, (1.3, 1.0, 1.5), (0, .25, 0)), (a, (-1.2, .9, -1.3), (0, .25, 0))])
    from functools import partial
    with ProcessPoolExecutor(workers()) as X:
        R = {}
        for name, views, across, k in JOBS: R[name] = ([X.submit(draw, v[0], v[1], v[2], 760, 540, v[3] if len(v) > 3 else 2.1) for v in views], across)
        for name, (v, across) in R.items(): sheet(f'{OUT}/{name}.png', [q.result() for q in v], across); print('drew', f'{OUT}/{name}.png', flush=True)
