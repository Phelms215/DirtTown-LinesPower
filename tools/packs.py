#!/usr/bin/env python3
"""The game reads at most 32 items from one pack (mods/<pack>/mod.toml) and refuses the whole pack when there are more. This splits official/<pack> into packs of at most 32.
packs.py <the folder official> <pack> <list>       the list has a line "pack item" for each item. A save names the pack a thing came from, so a line once released is never changed.
packs.py ... --add                                 puts items that are not in the list yet at its end, in the last pack that has room"""
import sys, os, re, shutil, tomllib
MOST = 32
off, first, listing = sys.argv[1:4]; off = os.path.abspath(off); src = os.path.join(off, first); D = tomllib.load(open(f'{src}/mod.toml', 'rb')); ids = [i['id'] for i in D['item']]; file = {i['id']: i['file'] for i in D['item']}
rows = [l.split() for l in open(listing)] if os.path.exists(listing) else []; where = {i: p for p, i in rows}; packs = list(dict.fromkeys([first] + [p for p, _ in rows]))
new = [i for i in ids if i not in where]
if '--add' in sys.argv:
    for i in new:
        if sum(p == packs[-1] for p in where.values()) >= MOST: packs.append(f'{first}_{chr(ord("a") + len(packs))}')
        where[i] = packs[-1]; rows.append([packs[-1], i])
    open(listing, 'w').write(''.join(f'{p} {i}\n' for p, i in rows)); new = []
if new: sys.exit(f'not in {listing}: {" ".join(new)}. Run with --add')
gone = [i for i in where if i not in ids]
if gone: sys.exit(f'in {listing} but not made any more: {" ".join(gone)}')
def needs(name, got):                                              # a file and all it names
    if name in got or not os.path.isfile(f'{src}/{name}'): return got
    got.add(name)
    if name.endswith('.toml'):
        for n in re.findall(r'"([^"/\\]+\.(?:toml|mesh|coarse|wav|png|luau))"', open(f'{src}/{name}').read()): needs(n, got)
    return got
made = {}; used = set()
for p in packs:
    mine = [i for i in ids if where[i] == p]
    if len(mine) > MOST: sys.exit(f'{p} has {len(mine)} items, the game takes {MOST}')
    files = set()
    for i in mine: needs(file[i], files)
    made[p] = (mine, files); used |= files
left = set(os.listdir(src)) - used - {'mod.toml'}
if left: sys.exit(f'no item uses {" ".join(sorted(left))}')
tmp = os.path.join(os.path.dirname(off), 'packs_made'); shutil.rmtree(tmp, ignore_errors=True)
for k, (p, (mine, files)) in enumerate(made.items()):
    os.makedirs(f'{tmp}/{p}')
    for f in files: shutil.copy(f'{src}/{f}', f'{tmp}/{p}/{f}')
    name = D['name'] + (f', part {k + 1}' if k else '')
    open(f'{tmp}/{p}/mod.toml', 'w').write(f'format = {D["format"]}\nid = "{p}"\nname = "{name}"\nauthor = "{D["author"]}"\nversion = {D["version"]}\n' + ''.join(f'\n[[item]]\nid = "{i}"\nfile = "{file[i]}"\n' for i in mine))
shutil.rmtree(off); os.rename(tmp, off); print('packs: ' + ', '.join(f'{p} {len(m)}' for p, (m, _) in made.items()))
