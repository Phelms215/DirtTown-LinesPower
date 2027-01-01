"""Poses the finished trucks and writes where hook, bucket and auger are then, for test/reach.cpp. usage: poses.py <folder of items> <figures.toml> <out>"""
import sys, tomllib
from rig import Item, even
store, fig, out = sys.argv[1:]; F = tomllib.load(open(fig, 'rb')); L = []
SLEWS = (-150, -70, 0, 40, 120)
for name in ('bucket_truck', 'bucket_crane', 'crane_digger', 'cherry_picker'):
    it, f = Item(store, 'lp_' + name), F[name]
    slides = [j for j in ('reach', 'reach_a', 'reach_b', 'reach_c', 'reach_d') if j in it.joints]
    for i, slew in enumerate(SLEWS):
        for lower, upper, share, turn, hoist, feed in ((25, 80, 0, 0, .5, .1), (48, 130, .5, 45, 3, .6), (60, 150, 1, 90, 6, 1.2)):
            for what, point in enumerate(('hook', 'bucket_floor', 'auger_tip')):
                if point not in f or (what == 2 and name not in ('bucket_crane', 'crane_digger')): continue
                q = {'slew': slew, 'lower': lower}; n = 3.0 if name == 'bucket_truck' else 6.6 if name == 'cherry_picker' else 4.4
                if 'upper' in it.joints: q['upper'] = upper
                for s in slides: q[s] = share * n
                if 'turn' in it.joints: q['turn'] = turn
                if 'hoist' in it.joints: q['hoist'] = hoist
                if what == 2: q['auger_feed'] = feed; q['hang'] = True
                p = it.place(it.pose(**even(it, f, q)), f[point]['body'], f[point]['at'])
                L.append(f"lp_{name} {what} {slew} {lower} {upper if 'upper' in it.joints else 0} {share * n * len(slides)} {turn if 'turn' in it.joints else 0} {hoist if 'hoist' in it.joints else 0} {feed if what == 2 else 0} " + ' '.join(f'{v:.5f}' for v in p))
open(out, 'w').write('\n'.join(L) + '\n')
