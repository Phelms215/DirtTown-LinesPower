"""Makes the models and the station's items. usage: models.py <models folder> <items folder>
The first gets what the mod's DLL loads and figures.toml, the second the items of the game's own store, whose id is that folder's
name. Metres, +x left, +y up, +z forward."""
import os, sys, tomllib
sys.dont_write_bytecode = True
import goods, holograms, sounds, things, trailers, trucks
MOD = 'format = 2\nid = "%s"\nname = "Lines & Power"\nauthor = "Phelms215"\nversion = 1\n'

def val(a):
    if isinstance(a, bool): return 'true' if a else 'false'
    if isinstance(a, str): return '"%s"' % a
    if hasattr(a, '__len__'): return '[' + ', '.join(val(x) for x in a) + ']'
    return '%.5g' % (round(float(a), 5) + 0)
def figures(made):
    t = '# Written by tools/models.py: change it there. Metres in the frame of the item or the model: +x left, +y up, +z forward.\n'
    t += '# A point moves with the body named beside it; it is given as it stands with every joint at 0. docs/items.md says what each is.\n'
    for T in made:
        n = T.item[3:]; t += '\n[%s]\n' % n + ''.join('%s = %s\n' % (k, val(v)) for k, v in T.info.items())
        if getattr(T, 'boom', None): t += ''.join('%s = %s\n' % (k, val(v) if not isinstance(v, dict) else '{ ' + ', '.join('%s = %g' % q for q in v.items()) + ' }') for k, v in T.boom.items())
        t += ''.join('%s = { body = "%s", at = %s }\n' % (k, b, val(a)) for k, (b, a, _) in T.points.items())
        if getattr(T, 'guard', None): t += '\n[%s.guard]\n' % n + ''.join('%s = %s\n' % (k, val(v)) for k, v in T.guard.items())
    t += '\n# ---- the plain models. hang: the point that lies on a hook; hang_up and hang_out: which way of the model then looks up, and away from the wall\n'
    for k, d in goods.HAND.items(): t += '\n[%s]\n' % k[3:] + ''.join('%s = %s\n' % (a, val(b)) for a, b in d.items())
    t += '\n[insulator]\ngroove = %s\n\n[reel]\nradius = %g\nhalf_width = %g\n\n[roller]\ngroove = [0, 0, 0]\nfoot = -0.2\n\n[transformer_hung]\nbolts = [[0, 0.25, 0.145], [0, -0.25, 0.145]]\n' % (val([0, goods.INS_GROOVE, 0]), goods.GUIDE_R, goods.GUIDE_W)
    t += '\n[panel]                       # lp_panel_breaker.mesh goes in each; the first is the main one. off_deg: turned about z\nbreakers = %s\noff_deg = -110\n' % val([[.055, *goods.PANEL_MAIN]] + [[.055, *r] for r in goods.PANEL_ROWS]); t += holograms.figures(); tomllib.loads(t); return t

def build(mod, store):
    for d in (mod, store): os.makedirs(d, exist_ok=True)
    goods.make(mod); made = trucks.make(store) + trailers.make(store) + things.make(store, mod); holograms.make(mod, made); sounds.make(store)
    with open(os.path.join(mod, 'figures.toml'), 'w') as f: f.write(figures(made))
    with open(os.path.join(store, 'mod.toml'), 'w') as f: f.write(MOD % os.path.basename(os.path.abspath(store)) + ''.join('\n[[item]]\nid = "%s"\nfile = "%s.toml"\n' % (T.item, T.item) for T in made))
    return made

if __name__ == '__main__':
    if len(sys.argv) != 3: sys.exit(__doc__)
    build(*sys.argv[1:])
