"""Writes docs/items.md from the built items. usage: docs.py <models folder> <items folder> <file>"""
import math, sys, tomllib
sys.dont_write_bytecode = True
import numpy as np
import tipping
from rig import Item
M, S, OUT = sys.argv[1:4]; F = tomllib.load(open(f'{M}/figures.toml', 'rb')); ids = [i['id'] for i in tomllib.load(open(f'{S}/mod.toml', 'rb'))['item']]
import goods, lights, plant, station, things, towers, trailers, trucks, tempfile
with tempfile.TemporaryDirectory() as d: NOTE = {T.item: T for T in trucks.make(d) + trailers.make(d) + things.make(d, d) + towers.make(d) + station.make(d, d) + plant.make(d) + lights.make(d, d)}        # what each point is, in words
num = lambda v: ('%.3f' % v).rstrip('0').rstrip('.').replace('-0', '0') if abs(v) < .0005 else ('%.3f' % v).rstrip('0').rstrip('.')
vec = lambda a: '(' + ', '.join(num(x) for x in a) + ')'
def table(head, rows): return '| ' + ' | '.join(head) + ' |\n|' + '---|' * len(head) + '\n' + ''.join('| ' + ' | '.join(str(c) for c in r) + ' |\n' for r in rows) + '\n'
WHAT = dict(lp_tower_base='Lies along z with its top ahead. Its legs go 1.2 m into the ground.', lp_tower_middle='Lies along z with its top ahead. The peg of the one below goes into its foot.', lp_tower_top='The same, smaller.', lp_tower_arm='Lies as it stands, along z. It is hauled on its side.', lp_flatbed='Nine metres of deck for two sections of a tower.', lp_hv_source='Side a is all it has. Its wires may leave any way.', lp_hv_switch='The mod draws `lp_hv_blade.mesh` at `blade_1` to `blade_3`, tipped up by `open_deg` when it is open.', lp_hv_breaker='Side a is to -z, side b to +z.', lp_hv_transformer='High voltage on side a, to -z, the 12 kV of the street on side b.', lp_hv_frame='The wires hang under its beam, 7.6 m up.', lp_hv_bus='Its tubes run along z.', lp_hv_house='The mod shows a card at `board`.', lp_hv_reel='Fits the wire trailer as `lp_big_reel` does.',
    lp_bucket_truck='Light truck, bucket at the end of two booms.', lp_bucket_crane='Heavy truck with one telescopic boom. At its end a bucket, the hook, the claws and the auger.', lp_crane_digger='The same truck and boom without the bucket. Its winch also pulls wire.',
    lp_cherry_picker='Four sections slide out of the first boom. The bucket hangs low in front of the bumper, so one can step in from the ground.', lp_pole_trailer='Two cradles for the bundle of 6.', lp_wire_trailer='A shaft for the big reel. The mod draws the turning reel on it.', lp_generator_trailer='The generator on one axle.',
    lp_pole='One body. It lies along z with its top ahead and the crossarm up.', lp_pole_bundle='One body. The mod turns it into six `lp_pole`; `poles` in `figures.toml` says where each lies.', lp_transformer='Stands on its feet. The two lugs at its back (-z) fit the bracket of the pole.', lp_big_reel='1000 m of wire on chocks. The mod takes it onto the trailer.',
    lp_reels='Two reels of guide line on a pallet.', lp_cables='Two reels of service cable on a pallet.', lp_insulators='Two boxes of twelve insulators on a pallet.', lp_splices='Four splice kits on a pallet, each for one wire of three strands.', lp_tools='Drill, cutters, bag of bolts and remote control in an open box.', lp_supply='Where the power comes from. Fixed switchgear on a slab.', lp_generator='60 kVA on skids.', lp_house='A small house with a meter box and a breaker panel outside.', lp_workshop='A hall with a meter box and a breaker panel outside.',
    lp_hookup_house='A power hookup on its pallet. The mod sets it down as one part that is carried and goes on a wall.', lp_hookup_shop='A power hookup on its pallet, in one part.', lp_hookup_warehouse='A power hookup on its pallet, in three parts.',
    lp_light_trailer='The base of the generator\'s trailer with a mast of two sections. The mod works its rams, and lays `lp_lit_trailer.mesh` over its lamps while they shine.', lp_road_light='A crane sets it down on its own foot. The road runs along z, its arm goes out to +x.',
    lp_flood_lights='Two flood lights on a pallet, folded.', lp_wall_lanterns='Two wall lanterns on a pallet.', lp_post_lamps='Two post lamps on a pallet, lying.', lp_path_lights='Four path lights on a pallet.',
    lp_plant_switchgear='The main switch of a factory. A crane sets it on its place, on its own foot.', lp_plant_transformer='Between the frame and the switchgear of a factory.', lp_plant_frame='The power line is tied to its top. It stands over the transformer.')
JOINT = dict(leg='leg', slew='turns the boom', lower='first boom up', upper='second boom up', reach='boom longer', reach_a='first section out', reach_b='second section out', reach_c='third section out', reach_d='fourth section out', level='keeps what hangs at the boom\'s end level', turn='turns the bucket', plumb='free: the line swings along the boom', sway='free: the line swings sideways',
    hoist='hook down', auger_swing='auger from its place on the boom to hanging', spin='auger turns, no end stops', auger_feed='auger down', claw_l='left claw open', claw_r='right claw open', winch='winch drum, no end stops', jack='jack down', mast_a='lower section of the mast up', mast_b='upper section of the mast up')
def truck_text(n, it, f):
    b, g = f, f['guard']; t = '**How it moves.** '
    if n == 'cherry_picker': t += 'Zero is stowed: the boom lies forward over the cab. `lower` raises it, `level` = `lower`.\n\n'
    elif n == 'bucket_truck': t += 'Zero is stowed: both booms lie back over the bed. `lower` raises the first, `upper` opens the second from it, `level` = `upper` - `lower`.\n\n'
    else: t += 'Zero is stowed: the boom lies back over the bed. `lower` raises it, `level` = -`lower`. The auger hangs straight down when `auger_swing` = 90 - `lower`. Its point is `auger_feed` lower than with the feed at 0. The hook is `hoist` lower than with the hoist at 0. Claws: 0 is shut, %d is open.\n\n' % f['claws_open_deg']
    t += '**Keep to this, or parts stick through one another** (`[%s.guard]` in `figures.toml`; `allowed` in `tools/rig.py` is the same in code; a turn counts the same to both sides):\n' % n
    a = 0
    for s, m in g['lower_min']: t += '- Turned %s to %s degrees: `lower` at least %s.\n' % (num(a), num(s), num(m)); a = s
    if 'upper_from' in g: t += '- `lower` over %d: `upper` at least `lower` - %d. `reach` only from `upper` %d on.\n' % (g['upper_from'], g['upper_lag'], g['upper_out'])
    if 'turn' in g: t += '- Bucket turned out of its middle: `lower` at least %d while the boom is within %d degrees of straight ahead, else at least %d.\n' % (g['turn'][0][2], g['turn'][0][0], g['turn'][1][2])
    if 'auger_swing' in g:
        for k, w in (('auger_swing', 'While the auger swings out or back'), ('auger_hang', 'While it hangs')): t += '- %s: %s. The first that fits counts.\n' % (w, '; '.join('up to %s degrees%s `lower` at least %s' % (num(r[0]), ' and with %s m or more slid out' % num(r[1]) if r[1] else '', num(r[2])) for r in g[k]))
        w, z0, z1 = g['footprint']; t += '- Feed the auger down, and lower a pole, only with the auger\'s point or the pole outside the truck: x beyond %s m or z behind %s or before %s.\n' % (num(w), num(z0), num(z1))
    if 'tops' in g: t += '- Let the hook down over the truck itself only so far that its point stays 0.12 m above what is there (`tops`: x to both sides, z from, z to, height): %s.\n' % '; '.join(vec(r) for r in g['tops'])
    if 'claws_ajar' in g: t += '- Claws open more than %d only with the bucket turned %d or less.\n' % (g['claws_ajar'], g['claws_turn_max'])
    ft = tipping.feet(it, f); T = it.pose(); kg = sum(m for m, _ in tipping.masses(it, T)); w = tipping.worst(it, f, 450, 10); far = tipping.farthest(it, f); C = tipping.chart(it, f)
    t += '\n**Legs and tipping.** The feet touch flat ground %s m down; more lifts the truck. Then their middles are %s m apart sideways and %s m lengthwise. The truck with its wheels is %d kg. ' % (num(f['leg_stroke_to_ground']), num(ft['fl'][0] - ft['fr'][0]), num(ft['fl'][2] - ft['rl'][2]), round(kg))
    t += 'With 450 kg at 10 m from the middle of the turntable, in the worst direction and with the booms as they weigh most, %.0f kNm hold it and %.0f kNm tip it: %.2f to 1. Flat ground, nothing moving; tipping lines run through the middles of the feet.\n\n' % (w[1], w[2], w[0])
    t += 'What may hang or stand at the end with a third to spare (`carry` below, the same sum; the list stops at 3000 kg; farthest reach %.1f m):\n\n' % far + table(['m out'] + [num(c[0]) for c in C], [['kg'] + [c[1] for c in C]])
    if any(c[1] < 250 for c in C): t += '**Not everywhere.** Where it says under 250 kg, the code must stop the boom: two people in the bucket would be too much there.\n\n'
    if 'auger_tip' in f:
        L = (0, 2, 4, 6, 8, 12); t += 'How deep the auger gets beside the truck on flat ground, all the way down, the truck lifted 10 cm on its legs. It swings out from 4 degrees up; for a deep hole the boom goes down again after that:\n\n' + table(['boom up, degrees'] + list(map(str, L)), [['%d m slid out' % r] + ['%.2f m' % tipping.deep(it, f, l, r) for l in L] for r in (0, 2, 4)])
    return t, C
doc = '''# The items of Lines & Power

Written by `tools/docs.py` from the built items: change those, not this file. The mod reads the same points from `figures.toml`, beside its models.

- Metres, kilograms, degrees. +x is left, +y up, +z ahead, the ground is y = 0.
- A point is given as it stands with every joint at 0 and moves with its body.
- Ram X_ram moves joint X. All rams are hand pumps, so they hold without an engine or a driver. Force is N for a sliding joint and Nm for a hinge.
- The bodies of one machine pass through each other in the game. Only the mod's code keeps them apart, by the rules given with each truck.

'''
carry = {}
for i in ids:
    n = i[3:]; it = Item(S, i); f = F[n]; D = it.D; T = NOTE[i]; doc += '## `%s`: %s\n\n%s\n\n' % (i, D['name'], WHAT[i]); truck = n in ('bucket_truck', 'bucket_crane', 'crane_digger', 'cherry_picker')
    if truck: t, carry[n] = truck_text(n, it, f); doc += t
    J = {j['child']: j for j in D.get('joint', [])}; R = {r['joint']: r for r in D.get('ram', [])}
    doc += table(['body', 'kg', 'on', 'solid boxes'], [[b['name'], num(b['mass']), J[b['name']]['parent'] if b['name'] in J else '', len(b['shape'])] for b in D['body']])
    if 'axle' in D: doc += '%d wheels of %s kg each.\n\n' % (2 * len(D['axle']), num(D['wheels']['mass']))
    rows = []
    for j in D.get('joint', []):
        d = '_deg' if j['kind'] == 'hinge' else ''; r = R.get(j['name']); k = 'leg' if j['name'].startswith('leg') else j['name']
        rows.append([j['name'], JOINT[k], 'turns' if d else 'slides', vec(j['at']), vec(j['axis']), '%s to %s%s' % (num(j['min' + d]), num(j['max' + d]), '' if d else ' m') if 'min' + d in j else 'endless', (num(r['rate_deg']) + ' deg/s' if 'rate_deg' in r else num(r['rate']) + ' m/s') if r else 'none', '%d' % r['relief'] if r else ''])
    if rows: doc += table(['joint', 'does', '', 'at', 'axis', 'range', 'ram speed', 'ram force'], rows)
    if D.get('control'): doc += table(['control', 'label', 'keys', 'kind', '- / +'], [[c['name'], c['label'], c['key'], c['kind'], ' / '.join(c['ends']) if 'ends' in c else ''] for c in D['control']])
    if T.points: doc += table(['point', 'on', 'at', 'what it is'], [[k, b, vec(a), w] for k, (b, a, w) in T.points.items()])
    if D.get('recovery'): doc += 'Chains and hooks take hold at: %s.\n\n' % ', '.join('%s %s' % (r.get('name') or (r['side'] + ' eye'), vec(r['at'])) for r in D['recovery'])
    if D.get('tow_eye'): e = D['tow_eye']; e = e[0] if isinstance(e, list) else e; doc += 'Tow eye at %s; it goes on the hitch of any of the trucks.\n\n' % vec(e['eye'])
doc += '## Plain models\n\nDrawn by the mod\'s code, in the folder of `figures.toml`. Where hands go and where a hook takes them is there too.\n\n'
SAY = [('lp_insulator', 'its foot at 0, on the crossarm; the wire lies in the groove %s m up' % num(goods.INS_GROOVE)), ('lp_insulator_box', 'twelve, 54 x 30 x 40 cm, a grip at each end'), ('lp_transformer_hung', '0 on the pole\'s middle line, +z away from the pole'), ('lp_bolt', 'its head at 0, the shaft back along -z'), ('lp_drill', '0 in the hand, it drills along +z'), ('lp_drill_bit', 'the turning part, about z through y = 0.088'), ('lp_cutters, lp_cutters_shut', 'a hand on each handle, 55 cm long'), ('lp_bag', 'bolts and splices, hangs from its grip'), ('lp_remote', 'the box with six sticks, a hand on the bar at each end'),
    ('lp_roller', '0 in its groove, its foot 0.2 m lower on the crossarm'), ('lp_board', 'what the three wires hang on behind the guide line'), ('lp_splice', 'over two ends of wire, along z; the mod draws it thicker, to go over the wire'), ('lp_splice_kit', 'a tool box, 38 x 22 x 17 cm, 0 in its middle, the handle along x'), ('lp_reel, lp_reel_empty', 'a carried reel of wire, shaft along z'), ('lp_guide_reel, lp_guide_reel_empty', 'the same with guide line'), ('lp_trailer_reel, lp_trailer_reel_empty', 'the big reel, turns about x'), ('lp_trailer_bar', 'the bar that reel turns on, along x: on the empty trailer or in the reel that hangs over it'), ('lp_wire, lp_guide_line, lp_hook_line, lp_cable', '1 m long along z with a radius of 1 m, to be stretched to size'),
    ('lp_meter', '0 on the wall, +x out of it'), ('lp_panel', 'the breaker panel, door open'), ('lp_panel_breaker', 'one for each place in `panel.breakers`'), ('lp_breaker', 'the big lever of the supply and the generator; off is -110 degrees about z'), ('lp_wall_house, lp_wall_shop, lp_wall_meter, lp_wall_main, lp_wall_gutter', 'the parts of the hookups on a wall. 0 is the middle, +z out of the wall'), ('lp_wall_pipe, lp_wall_strap', 'the pipe over them and a clamp round it: 1 m long along z with a radius of 1 m'), ('lp_wall_cap', 'the bent cap on the pipe, for a radius of 1 m, +y up and +z out of the wall'), ('lp_house_lit, lp_workshop_lit', 'the windows with light in them, laid over the building'),
    ('lp_lamp_flood, lp_lamp_post, lp_lamp_path', 'a light as it stands, its foot at 0'), ('lp_lamp_lantern', '0 is the middle of its back, on the wall, +z out of it'), ('lp_lamp_*_carried', 'the same as one carries it, 0 in the middle'), ('lp_lit_*', 'the glass of a light while it shines, laid over it'),
    ('lp_plan_*, lp_plan_*_solid', 'what Planner shows of a planned thing: bright bars, and the same with see-through faces. A pole stands with its foot in the ground, a transformer has 0 where its own foot is')]
doc += table(['model', ''], [['`' + a.replace(', ', '`, `') + '`', b] for a, b in SAY]); open(OUT, 'w').write(doc)
p = f'{M}/figures.toml'; t = open(p).read()
for n, C in carry.items(): t = t.replace('\n[%s.guard]\n' % n, '\n[%s.guard]\ncarry = [%s]          # metres out, kg\n' % (n, ', '.join('[%g, %d]' % tuple(c) for c in C)))
tomllib.loads(t); open(p, 'w').write(t)
