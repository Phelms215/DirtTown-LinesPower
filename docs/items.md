# The items of Lines & Power

Written by `tools/docs.py` from the built items: change those, not this file. The mod reads the same points from `figures.toml`, beside its models.

- Metres, kilograms, degrees. +x is left, +y up, +z ahead, the ground is y = 0.
- A point is given as it stands with every joint at 0 and moves with its body.
- Ram X_ram moves joint X. All rams are hand pumps, so they hold without an engine or a driver. Force is N for a sliding joint and Nm for a hinge.
- The bodies of one machine pass through each other in the game. Only the mod's code keeps them apart, by the rules given with each truck.

## `lp_bucket_truck`: Bucket Truck, 14 m

Light truck, bucket at the end of two booms.

**How it moves.** Zero is stowed: both booms lie back over the bed. `lower` raises the first, `upper` opens the second from it, `level` = `upper` - `lower`.

**Keep to this, or parts stick through one another** (`[bucket_truck.guard]` in `figures.toml`; `allowed` in `tools/rig.py` is the same in code; a turn counts the same to both sides):
- Turned 0 to 0.5 degrees: `lower` at least 0.
- Turned 0.5 to 115 degrees: `lower` at least 4.
- Turned 115 to 180 degrees: `lower` at least 20.
- `lower` over 30: `upper` at least `lower` - 10. `reach` only from `upper` 60 on.

**Legs and tipping.** The feet touch flat ground 0.502 m down; more lifts the truck. Then their middles are 2.911 m apart sideways and 5.45 m lengthwise. The truck with its wheels is 16200 kg. With 450 kg at 10 m from the middle of the turntable, in the worst direction and with the booms as they weigh most, 141 kNm hold it and 105 kNm tip it: 1.34 to 1. Flat ground, nothing moving; tipping lines run through the middles of the feet.

What may hang or stand at the end with a third to spare (`carry` below, the same sum; the list stops at 3000 kg; farthest reach 12.5 m):

| m out | 4 | 6 | 8 | 10 | 12.4 |
|---|---|---|---|---|---|
| kg | 2570 | 1280 | 760 | 450 | 290 |

| body | kg | on | solid boxes |
|---|---|---|---|
| chassis | 12500 |  | 12 |
| leg_fl | 140 | chassis | 2 |
| leg_fr | 140 | chassis | 2 |
| leg_rl | 140 | chassis | 2 |
| leg_rr | 140 | chassis | 2 |
| turret | 1100 | chassis | 2 |
| lower | 650 | turret | 1 |
| upper | 320 | lower | 1 |
| tip | 130 | upper | 2 |
| basket | 260 | tip | 5 |

4 wheels of 170 kg each.

| joint | does |  | at | axis | range | ram speed | ram force |
|---|---|---|---|---|---|---|---|
| leg_fl | leg | slides | (1.28, 0.47, 0.7) | (0.35, -0.937, 0) | 0 to 0.88 m | 0.3 m/s | 320000 |
| leg_fr | leg | slides | (-1.28, 0.47, 0.7) | (-0.35, -0.937, 0) | 0 to 0.88 m | 0.3 m/s | 320000 |
| leg_rl | leg | slides | (1.28, 0.47, -4.75) | (0.35, -0.937, 0) | 0 to 0.88 m | 0.3 m/s | 320000 |
| leg_rr | leg | slides | (-1.28, 0.47, -4.75) | (-0.35, -0.937, 0) | 0 to 0.88 m | 0.3 m/s | 320000 |
| slew | turns the boom | turns | (0, 1.8, -0.7) | (0, 1, 0) | -175 to 175 | 16 deg/s | 90000 |
| lower | first boom up | turns | (0, 3.15, -0.7) | (1, 0, 0) | 0 to 85 | 11 deg/s | 380000 |
| upper | second boom up | turns | (0, 3.15, -5.4) | (-1, 0, 0) | 0 to 170 | 15 deg/s | 200000 |
| reach | boom longer | slides | (0.5, 3.15, -0.6) | (0, 0, 1) | 0 to 3 m | 0.65 m/s | 46000 |
| level | keeps what hangs at the boom's end level | turns | (0.84, 3.15, -0.6) | (1, 0, 0) | -110 to 175 | 60 deg/s | 30000 |

| control | label | keys | kind | - / + |
|---|---|---|---|---|
| throttle | Drive | W / S | axis | reverse / forward |
| steer | Steer | A / D | axis | right / left |
| handbrake | Brake / handbrake | Space | hold |  |
| legs | Legs | Delete / Insert | axis | up / down |
| slew | Turn boom | J / L | axis | right / left |
| lower | Lower boom up / down | I / K | axis | down / up |
| upper | Upper boom up / down | Up / Down | axis | down / up |
| reach | Boom longer / shorter | Right / Left | axis | shorter / longer |
| fine | Slow and careful, on / off | O | press |  |
| stow | Stow everything | P | press |  |
| hitch | Hitch / unhitch trailer | H | press |  |

| point | on | at | what it is |
|---|---|---|---|
| reel_stand | chassis | (-0.62, 1.96, -2.9) | middle of the reel on its stand, its shaft along z |
| bucket_floor | basket | (1.37, 2.176, -0.6) | middle of the bucket's floor, where one stands |
| bucket_levers | basket | (1.8, 3.42, -0.6) | the levers on the rim |
| tool_hook_1 | basket | (1.59, 3.099, 0.069) | a tool hangs here, its back to the wall |
| tool_hook_2 | basket | (1.15, 3.099, 0.069) | a tool hangs here, its back to the wall |
| tool_hook_3 | basket | (1.59, 3.099, -1.269) | a tool hangs here, its back to the wall |
| tool_hook_4 | basket | (1.15, 3.099, -1.269) | a tool hangs here, its back to the wall |

Chains and hooks take hold at: front eye (0.55, 1, 5.24), front eye (-0.55, 1, 5.24), rear eye (0.55, 0.8, -5.75), rear eye (-0.55, 0.8, -5.75).

## `lp_bucket_crane`: Bucket and Crane Truck with Auger

Heavy truck with one telescopic boom. At its end a bucket, the hook, the claws and the auger.

**How it moves.** Zero is stowed: the boom lies back over the bed. `lower` raises it, `level` = -`lower`. The auger hangs straight down when `auger_swing` = 90 - `lower`. Its point is `auger_feed` lower than with the feed at 0. The hook is `hoist` lower than with the hoist at 0. Claws: 0 is shut, 60 is open.

**Keep to this, or parts stick through one another** (`[bucket_crane.guard]` in `figures.toml`; `allowed` in `tools/rig.py` is the same in code; a turn counts the same to both sides):
- Turned 0 to 0.5 degrees: `lower` at least 0.
- Turned 0.5 to 40 degrees: `lower` at least 2.
- Turned 40 to 118 degrees: `lower` at least -5.
- Turned 118 to 180 degrees: `lower` at least 22.
- While the auger swings out or back: up to 60 degrees and with 2 m or more slid out `lower` at least 12; up to 60 degrees `lower` at least 34; up to 118 degrees `lower` at least 4; up to 180 degrees `lower` at least 40. The first that fits counts.
- While it hangs: up to 40 degrees and with 1.5 m or more slid out `lower` at least 2; up to 40 degrees `lower` at least 26; up to 118 degrees `lower` at least -5; up to 180 degrees `lower` at least 28. The first that fits counts.
- Feed the auger down, and lower a pole, only with the auger's point or the pole outside the truck: x beyond 1.9 m or z behind -6.6 or before 5.6.
- Let the hook down over the truck itself only so far that its point stays 0.12 m above what is there (`tops`: x to both sides, z from, z to, height): (1.7, -6.45, 1.15, 2); (0.75, -1.6, 0.25, 3.65); (0.45, -4.5, -3.8, 3.2); (1.9, 1.15, 3.3, 3.85); (1.7, 3.3, 5.4, 2.6).
- Claws open more than 15 only with the bucket turned 140 or less.

**Legs and tipping.** The feet touch flat ground 0.502 m down; more lifts the truck. Then their middles are 2.911 m apart sideways and 5.68 m lengthwise. The truck with its wheels is 29570 kg. With 450 kg at 10 m from the middle of the turntable, in the worst direction and with the booms as they weigh most, 365 kNm hold it and 193 kNm tip it: 1.90 to 1. Flat ground, nothing moving; tipping lines run through the middles of the feet.

What may hang or stand at the end with a third to spare (`carry` below, the same sum; the list stops at 3000 kg; farthest reach 14.7 m):

| m out | 4 | 6 | 8 | 10 | 12 | 14 | 14.7 |
|---|---|---|---|---|---|---|---|
| kg | 3000 | 3000 | 2290 | 1370 | 780 | 380 | 300 |

How deep the auger gets beside the truck on flat ground, all the way down, the truck lifted 10 cm on its legs. It swings out from 4 degrees up; for a deep hole the boom goes down again after that:

| boom up, degrees | 0 | 2 | 4 | 6 | 8 | 12 |
|---|---|---|---|---|---|---|
| 0 m slid out | 2.90 m | 2.69 m | 2.48 m | 2.28 m | 2.07 m | 1.66 m |
| 2 m slid out | 2.90 m | 2.62 m | 2.34 m | 2.07 m | 1.79 m | 1.24 m |
| 4 m slid out | 2.90 m | 2.55 m | 2.20 m | 1.86 m | 1.51 m | 0.83 m |

| body | kg | on | solid boxes |
|---|---|---|---|
| chassis | 22000 |  | 12 |
| leg_fl | 160 | chassis | 2 |
| leg_fr | 160 | chassis | 2 |
| leg_rl | 160 | chassis | 2 |
| leg_rr | 160 | chassis | 2 |
| turret | 2400 | chassis | 2 |
| lower | 1100 | turret | 2 |
| drum | 120 | lower | 1 |
| mid | 560 | lower | 1 |
| tip | 420 | mid | 2 |
| mast | 120 | tip | 1 |
| kelly | 70 | mast | 1 |
| auger | 260 | kelly | 1 |
| head | 170 | tip | 2 |
| basket | 240 | head | 5 |
| swivel | 60 | head | 1 |
| hanger | 90 | swivel | 1 |
| block | 130 | hanger | 1 |
| claw_l | 25 | head | 3 |
| claw_r | 25 | head | 3 |

6 wheels of 190 kg each.

| joint | does |  | at | axis | range | ram speed | ram force |
|---|---|---|---|---|---|---|---|
| leg_fl | leg | slides | (1.28, 0.47, 0.7) | (0.35, -0.937, 0) | 0 to 0.88 m | 0.3 m/s | 380000 |
| leg_fr | leg | slides | (-1.28, 0.47, 0.7) | (-0.35, -0.937, 0) | 0 to 0.88 m | 0.3 m/s | 380000 |
| leg_rl | leg | slides | (1.28, 0.47, -4.98) | (0.35, -0.937, 0) | 0 to 0.88 m | 0.3 m/s | 380000 |
| leg_rr | leg | slides | (-1.28, 0.47, -4.98) | (-0.35, -0.937, 0) | 0 to 0.88 m | 0.3 m/s | 380000 |
| slew | turns the boom | turns | (0, 1.8, -0.55) | (0, 1, 0) | -175 to 175 | 9 deg/s | 240000 |
| lower | first boom up | turns | (0, 3.3, 0.2) | (1, 0, 0) | -5 to 72 | 6 deg/s | 1600000 |
| reach_a | first section out | slides | (0, 3.3, -4.8) | (0, 0, -1) | 0 to 4.4 m | 0.5 m/s | 120000 |
| reach_b | second section out | slides | (0, 3.3, -4.8) | (0, 0, -1) | 0 to 4.4 m | 0.5 m/s | 120000 |
| level | keeps what hangs at the boom's end level | turns | (0, 3.3, -6.25) | (1, 0, 0) | -90 to 30 | 40 deg/s | 40000 |
| turn | turns the bucket | turns | (0.92, 3.09, -6.25) | (0, 1, 0) | 0 to 180 | 30 deg/s | 9000 |
| plumb | free: the line swings along the boom | turns | (0, 3.3, -6.45) | (1, 0, 0) | -60 to 60 | none |  |
| sway | free: the line swings sideways | turns | (0, 3.3, -6.45) | (0, 0, 1) | -50 to 50 | none |  |
| hoist | hook down | slides | (0, 2.95, -6.45) | (0, -1, 0) | 0 to 19.5 m | 0.8 m/s | 60000 |
| auger_swing | auger from its place on the boom to hanging | turns | (-0.5, 3.3, -5.77) | (1, 0, 0) | 0 to 105 | 25 deg/s | 40000 |
| spin | auger turns, no end stops | turns | (-0.72, 3.3, -5.47) | (0, 0, 1) | endless | 300 deg/s | 9000 |
| auger_feed | auger down | slides | (-0.72, 3.3, -2.27) | (0, 0, 1) | 0 to 2.8 m | 0.6 m/s | 14000 |
| claw_l | left claw open | turns | (0.28, 3.18, -6.55) | (0, -1, 0) | 0 to 60 | 60 deg/s | 2500 |
| claw_r | right claw open | turns | (-0.28, 3.18, -6.55) | (0, 1, 0) | 0 to 60 | 60 deg/s | 2500 |
| winch | winch drum, no end stops | turns | (0, 3.92, -0.42) | (1, 0, 0) | endless | 180 deg/s | 20000 |

| control | label | keys | kind | - / + |
|---|---|---|---|---|
| throttle | Drive | W / S | axis | reverse / forward |
| steer | Steer | A / D | axis | right / left |
| handbrake | Brake / handbrake | Space | hold |  |
| legs | Legs | Delete / Insert | axis | up / down |
| slew | Turn boom | J / L | axis | right / left |
| lower | Boom up / down | I / K | axis | down / up |
| reach | Boom longer / shorter | Right / Left | axis | shorter / longer |
| turn | Turn bucket | , / . | axis | back / out |
| hoist | Hook down / up | PageDown / PageUp | axis | up / down |
| winch | Winch | Up / Down | axis | let out / pull in |
| auger | Swing the auger out / put it away | ' | press |  |
| feed | Auger down / up | Z / Q | axis | up / down |
| spin | Auger on / off | ; | press |  |
| fill | Push the dirt back in | Y | hold |  |
| claws | Claws | X | press |  |
| unhook | Open the hook | N | press |  |
| fine | Slow and careful, on / off | O | press |  |
| stow | Stow everything | P | press |  |
| hitch | Hitch / unhitch trailer | H | press |  |

| point | on | at | what it is |
|---|---|---|---|
| bucket_post | head | (0.92, 3.3, -6.25) | the bucket turns about this post |
| bucket_floor | basket | (0.92, 2.206, -5.65) | middle of the bucket's floor, where one stands |
| bucket_levers | basket | (0.92, 3.45, -6.05) | the levers on the rim |
| tool_hook_1 | basket | (1.389, 3.129, -5.87) | a tool hangs here, its back to the wall |
| tool_hook_2 | basket | (1.389, 3.129, -5.43) | a tool hangs here, its back to the wall |
| tool_hook_3 | basket | (1.12, 3.129, -5.101) | a tool hangs here, its back to the wall |
| tool_hook_4 | basket | (0.72, 3.129, -5.101) | a tool hangs here, its back to the wall |
| hook | block | (0, 2.62, -6.45) | middle of the hook |
| hook_top | block | (0, 2.95, -6.45) | top of the block: the line ends here |
| line_end | hanger | (0, 2.95, -6.45) | the mod draws the hook line from here to hook_top |
| line_drop | head | (0, 3.3, -6.45) | where the line leaves the sheave, straight down |
| line_drum | lower | (0, 4.117, -0.42) | where the line comes off the winch |
| line_roller | tip | (0, 3.685, -5.765) | the line passes over this roller |
| line_sheave | tip | (0, 3.485, -6.25) | and over the sheave |
| auger_tip | auger | (-0.72, 3.3, -2.27) | the point of the auger. It is this deep when auger_feed is this far out |
| auger_pin | tip | (-0.5, 3.3, -5.77) | the auger hangs from here |
| claw_middle | head | (0, 3.18, -6.79) | middle of a pole in the claws |

Chains and hooks take hold at: front eye (0.55, 1, 5.24), front eye (-0.55, 1, 5.24), rear eye (0.55, 0.8, -6.32), rear eye (-0.55, 0.8, -6.32), left front bed tie-down (0.98, 1.5, -1.75), left rear bed tie-down (0.98, 1.5, -4.05), right front bed tie-down (-0.98, 1.5, -1.75), right rear bed tie-down (-0.98, 1.5, -4.05), crane hook (0, 2.59, -6.45).

## `lp_crane_digger`: Crane Truck with Auger

The same truck and boom without the bucket. Its winch also pulls wire.

**How it moves.** Zero is stowed: the boom lies back over the bed. `lower` raises it, `level` = -`lower`. The auger hangs straight down when `auger_swing` = 90 - `lower`. Its point is `auger_feed` lower than with the feed at 0. The hook is `hoist` lower than with the hoist at 0. Claws: 0 is shut, 60 is open.

**Keep to this, or parts stick through one another** (`[crane_digger.guard]` in `figures.toml`; `allowed` in `tools/rig.py` is the same in code; a turn counts the same to both sides):
- Turned 0 to 0.5 degrees: `lower` at least 0.
- Turned 0.5 to 40 degrees: `lower` at least 2.
- Turned 40 to 118 degrees: `lower` at least -5.
- Turned 118 to 180 degrees: `lower` at least 22.
- While the auger swings out or back: up to 60 degrees and with 2 m or more slid out `lower` at least 12; up to 60 degrees `lower` at least 34; up to 118 degrees `lower` at least 4; up to 180 degrees `lower` at least 40. The first that fits counts.
- While it hangs: up to 40 degrees and with 1.5 m or more slid out `lower` at least 2; up to 40 degrees `lower` at least 26; up to 118 degrees `lower` at least -5; up to 180 degrees `lower` at least 28. The first that fits counts.
- Feed the auger down, and lower a pole, only with the auger's point or the pole outside the truck: x beyond 1.9 m or z behind -6.6 or before 5.6.
- Let the hook down over the truck itself only so far that its point stays 0.12 m above what is there (`tops`: x to both sides, z from, z to, height): (1.7, -6.45, 1.15, 2); (0.75, -1.6, 0.25, 3.65); (0.45, -4.5, -3.8, 3.2); (1.9, 1.15, 3.3, 3.85); (1.7, 3.3, 5.4, 2.6).

**Legs and tipping.** The feet touch flat ground 0.502 m down; more lifts the truck. Then their middles are 2.911 m apart sideways and 5.68 m lengthwise. The truck with its wheels is 29830 kg. With 450 kg at 10 m from the middle of the turntable, in the worst direction and with the booms as they weigh most, 372 kNm hold it and 174 kNm tip it: 2.14 to 1. Flat ground, nothing moving; tipping lines run through the middles of the feet.

What may hang or stand at the end with a third to spare (`carry` below, the same sum; the list stops at 3000 kg; farthest reach 14.7 m):

| m out | 4 | 6 | 8 | 10 | 12 | 14 | 14.7 |
|---|---|---|---|---|---|---|---|
| kg | 3000 | 3000 | 2570 | 1640 | 1040 | 640 | 560 |

How deep the auger gets beside the truck on flat ground, all the way down, the truck lifted 10 cm on its legs. It swings out from 4 degrees up; for a deep hole the boom goes down again after that:

| boom up, degrees | 0 | 2 | 4 | 6 | 8 | 12 |
|---|---|---|---|---|---|---|
| 0 m slid out | 2.90 m | 2.69 m | 2.48 m | 2.28 m | 2.07 m | 1.66 m |
| 2 m slid out | 2.90 m | 2.62 m | 2.34 m | 2.07 m | 1.79 m | 1.24 m |
| 4 m slid out | 2.90 m | 2.55 m | 2.20 m | 1.86 m | 1.51 m | 0.83 m |

| body | kg | on | solid boxes |
|---|---|---|---|
| chassis | 22500 |  | 12 |
| leg_fl | 160 | chassis | 2 |
| leg_fr | 160 | chassis | 2 |
| leg_rl | 160 | chassis | 2 |
| leg_rr | 160 | chassis | 2 |
| turret | 2400 | chassis | 2 |
| lower | 1100 | turret | 2 |
| drum | 120 | lower | 1 |
| mid | 560 | lower | 1 |
| tip | 420 | mid | 2 |
| mast | 120 | tip | 1 |
| kelly | 70 | mast | 1 |
| auger | 260 | kelly | 1 |
| head | 170 | tip | 1 |
| swivel | 60 | head | 1 |
| hanger | 90 | swivel | 1 |
| block | 130 | hanger | 1 |
| claw_l | 25 | head | 3 |
| claw_r | 25 | head | 3 |

6 wheels of 190 kg each.

| joint | does |  | at | axis | range | ram speed | ram force |
|---|---|---|---|---|---|---|---|
| leg_fl | leg | slides | (1.28, 0.47, 0.7) | (0.35, -0.937, 0) | 0 to 0.88 m | 0.3 m/s | 380000 |
| leg_fr | leg | slides | (-1.28, 0.47, 0.7) | (-0.35, -0.937, 0) | 0 to 0.88 m | 0.3 m/s | 380000 |
| leg_rl | leg | slides | (1.28, 0.47, -4.98) | (0.35, -0.937, 0) | 0 to 0.88 m | 0.3 m/s | 380000 |
| leg_rr | leg | slides | (-1.28, 0.47, -4.98) | (-0.35, -0.937, 0) | 0 to 0.88 m | 0.3 m/s | 380000 |
| slew | turns the boom | turns | (0, 1.8, -0.55) | (0, 1, 0) | -175 to 175 | 9 deg/s | 240000 |
| lower | first boom up | turns | (0, 3.3, 0.2) | (1, 0, 0) | -5 to 72 | 6 deg/s | 1600000 |
| reach_a | first section out | slides | (0, 3.3, -4.8) | (0, 0, -1) | 0 to 4.4 m | 0.5 m/s | 120000 |
| reach_b | second section out | slides | (0, 3.3, -4.8) | (0, 0, -1) | 0 to 4.4 m | 0.5 m/s | 120000 |
| level | keeps what hangs at the boom's end level | turns | (0, 3.3, -6.25) | (1, 0, 0) | -90 to 30 | 40 deg/s | 40000 |
| plumb | free: the line swings along the boom | turns | (0, 3.3, -6.45) | (1, 0, 0) | -60 to 60 | none |  |
| sway | free: the line swings sideways | turns | (0, 3.3, -6.45) | (0, 0, 1) | -50 to 50 | none |  |
| hoist | hook down | slides | (0, 2.95, -6.45) | (0, -1, 0) | 0 to 19.5 m | 0.8 m/s | 60000 |
| auger_swing | auger from its place on the boom to hanging | turns | (-0.5, 3.3, -5.77) | (1, 0, 0) | 0 to 105 | 25 deg/s | 40000 |
| spin | auger turns, no end stops | turns | (-0.72, 3.3, -5.47) | (0, 0, 1) | endless | 300 deg/s | 9000 |
| auger_feed | auger down | slides | (-0.72, 3.3, -2.27) | (0, 0, 1) | 0 to 2.8 m | 0.6 m/s | 14000 |
| claw_l | left claw open | turns | (0.28, 3.18, -6.55) | (0, -1, 0) | 0 to 60 | 60 deg/s | 2500 |
| claw_r | right claw open | turns | (-0.28, 3.18, -6.55) | (0, 1, 0) | 0 to 60 | 60 deg/s | 2500 |
| winch | winch drum, no end stops | turns | (0, 3.92, -0.42) | (1, 0, 0) | endless | 180 deg/s | 20000 |

| control | label | keys | kind | - / + |
|---|---|---|---|---|
| throttle | Drive | W / S | axis | reverse / forward |
| steer | Steer | A / D | axis | right / left |
| handbrake | Brake / handbrake | Space | hold |  |
| legs | Legs | Delete / Insert | axis | up / down |
| slew | Turn boom | J / L | axis | right / left |
| lower | Boom up / down | I / K | axis | down / up |
| reach | Boom longer / shorter | Right / Left | axis | shorter / longer |
| hoist | Hook down / up | PageDown / PageUp | axis | up / down |
| winch | Winch | Up / Down | axis | let out / pull in |
| auger | Swing the auger out / put it away | ' | press |  |
| feed | Auger down / up | Z / Q | axis | up / down |
| spin | Auger on / off | ; | press |  |
| fill | Push the dirt back in | Y | hold |  |
| claws | Claws | X | press |  |
| unhook | Open the hook | N | press |  |
| fine | Slow and careful, on / off | O | press |  |
| stow | Stow everything | P | press |  |
| hitch | Hitch / unhitch trailer | H | press |  |

| point | on | at | what it is |
|---|---|---|---|
| hook | block | (0, 2.62, -6.45) | middle of the hook |
| hook_top | block | (0, 2.95, -6.45) | top of the block: the line ends here |
| line_end | hanger | (0, 2.95, -6.45) | the mod draws the hook line from here to hook_top |
| line_drop | head | (0, 3.3, -6.45) | where the line leaves the sheave, straight down |
| line_drum | lower | (0, 4.117, -0.42) | where the line comes off the winch |
| line_roller | tip | (0, 3.685, -5.765) | the line passes over this roller |
| line_sheave | tip | (0, 3.485, -6.25) | and over the sheave |
| auger_tip | auger | (-0.72, 3.3, -2.27) | the point of the auger. It is this deep when auger_feed is this far out |
| auger_pin | tip | (-0.5, 3.3, -5.77) | the auger hangs from here |
| claw_middle | head | (0, 3.18, -6.79) | middle of a pole in the claws |

Chains and hooks take hold at: front eye (0.55, 1, 5.24), front eye (-0.55, 1, 5.24), rear eye (0.55, 0.8, -6.32), rear eye (-0.55, 0.8, -6.32), left front bed tie-down (0.98, 1.5, -1.75), left rear bed tie-down (0.98, 1.5, -4.05), right front bed tie-down (-0.98, 1.5, -1.75), right rear bed tie-down (-0.98, 1.5, -4.05), crane hook (0, 2.59, -6.45).

## `lp_cherry_picker`: Cherry Picker, 38 m

Four sections slide out of the first boom. The bucket hangs low in front of the bumper, so one can step in from the ground.

**How it moves.** Zero is stowed: the boom lies forward over the cab. `lower` raises it, `level` = `lower`.

**Keep to this, or parts stick through one another** (`[cherry_picker.guard]` in `figures.toml`; `allowed` in `tools/rig.py` is the same in code; a turn counts the same to both sides):
- Turned 0 to 0.5 degrees: `lower` at least 0.
- Turned 0.5 to 180 degrees: `lower` at least 2.
- Bucket turned out of its middle: `lower` at least 8 while the boom is within 25 degrees of straight ahead, else at least 2.

**Legs and tipping.** The feet touch flat ground 0.502 m down; more lifts the truck. Then their middles are 2.911 m apart sideways and 5.68 m lengthwise. The truck with its wheels is 28950 kg. With 450 kg at 10 m from the middle of the turntable, in the worst direction and with the booms as they weigh most, 369 kNm hold it and 159 kNm tip it: 2.32 to 1. Flat ground, nothing moving; tipping lines run through the middles of the feet.

What may hang or stand at the end with a third to spare (`carry` below, the same sum; the list stops at 3000 kg; farthest reach 36.8 m):

| m out | 4 | 6 | 8 | 10 | 12 | 14 | 16 | 18 | 20 | 22 |
|---|---|---|---|---|---|---|---|---|---|---|
| kg | 3000 | 3000 | 3000 | 1810 | 1220 | 820 | 520 | 300 | 120 | 0 |

**Not everywhere.** Where it says under 250 kg, the code must stop the boom: two people in the bucket would be too much there.

| body | kg | on | solid boxes |
|---|---|---|---|
| chassis | 21000 |  | 12 |
| leg_fl | 160 | chassis | 2 |
| leg_fr | 160 | chassis | 2 |
| leg_rl | 160 | chassis | 2 |
| leg_rr | 160 | chassis | 2 |
| turret | 2600 | chassis | 2 |
| lower | 1300 | turret | 1 |
| ext_a | 700 | lower | 1 |
| ext_b | 520 | ext_a | 1 |
| ext_c | 380 | ext_b | 1 |
| tip | 320 | ext_c | 2 |
| head | 90 | tip | 1 |
| basket | 260 | head | 5 |

6 wheels of 190 kg each.

| joint | does |  | at | axis | range | ram speed | ram force |
|---|---|---|---|---|---|---|---|
| leg_fl | leg | slides | (1.28, 0.47, 0.7) | (0.35, -0.937, 0) | 0 to 0.88 m | 0.3 m/s | 380000 |
| leg_fr | leg | slides | (-1.28, 0.47, 0.7) | (-0.35, -0.937, 0) | 0 to 0.88 m | 0.3 m/s | 380000 |
| leg_rl | leg | slides | (1.28, 0.47, -4.98) | (0.35, -0.937, 0) | 0 to 0.88 m | 0.3 m/s | 380000 |
| leg_rr | leg | slides | (-1.28, 0.47, -4.98) | (-0.35, -0.937, 0) | 0 to 0.88 m | 0.3 m/s | 380000 |
| slew | turns the boom | turns | (0, 1.8, -4.2) | (0, 1, 0) | -175 to 175 | 5 deg/s | 260000 |
| lower | first boom up | turns | (0, 4.1, -5) | (-1, 0, 0) | 0 to 80 | 4 deg/s | 1600000 |
| reach_a | first section out | slides | (0, 4.1, 5.05) | (0, 0, 1) | 0 to 6.6 m | 0.35 m/s | 90000 |
| reach_b | second section out | slides | (0, 4.1, 5.05) | (0, 0, 1) | 0 to 6.6 m | 0.35 m/s | 90000 |
| reach_c | third section out | slides | (0, 4.1, 5.05) | (0, 0, 1) | 0 to 6.6 m | 0.35 m/s | 90000 |
| reach_d | fourth section out | slides | (0, 4.1, 5.05) | (0, 0, 1) | 0 to 6.6 m | 0.35 m/s | 90000 |
| level | keeps what hangs at the boom's end level | turns | (0, 1.66, 5.31) | (1, 0, 0) | -20 to 100 | 40 deg/s | 40000 |
| turn | turns the bucket | turns | (0, 1.36, 5.47) | (0, 1, 0) | -90 to 90 | 30 deg/s | 9000 |

| control | label | keys | kind | - / + |
|---|---|---|---|---|
| throttle | Drive | W / S | axis | reverse / forward |
| steer | Steer | A / D | axis | right / left |
| handbrake | Brake / handbrake | Space | hold |  |
| legs | Legs | Delete / Insert | axis | up / down |
| slew | Turn boom | J / L | axis | right / left |
| lower | Boom up / down | I / K | axis | down / up |
| reach | Boom longer / shorter | Right / Left | axis | shorter / longer |
| turn | Turn bucket | , / . | axis | back / out |
| fine | Slow and careful, on / off | O | press |  |
| stow | Stow everything | P | press |  |
| hitch | Hitch / unhitch trailer | H | press |  |

| point | on | at | what it is |
|---|---|---|---|
| bucket_floor | basket | (0, 0.756, 6.13) | middle of the bucket's floor, where one stands |
| bucket_levers | basket | (0.36, 2, 5.69) | the levers on the rim |
| tool_hook_1 | basket | (0.649, 1.679, 6.33) | a tool hangs here, its back to the wall |
| tool_hook_2 | basket | (0.649, 1.679, 5.93) | a tool hangs here, its back to the wall |
| tool_hook_3 | basket | (-0.649, 1.679, 6.33) | a tool hangs here, its back to the wall |
| tool_hook_4 | basket | (-0.649, 1.679, 5.93) | a tool hangs here, its back to the wall |
| bucket_post | head | (0, 1.36, 5.47) | the bucket turns about this post |

Chains and hooks take hold at: front eye (0.55, 1, 5.24), front eye (-0.55, 1, 5.24), rear eye (0.55, 0.8, -6.32), rear eye (-0.55, 0.8, -6.32).

## `lp_pole_trailer`: Pole Trailer

Two cradles for the bundle of 6.

| body | kg | on | solid boxes |
|---|---|---|---|
| frame | 1250 |  | 12 |
| jack_leg | 30 | frame | 1 |

4 wheels of 28 kg each.

| joint | does |  | at | axis | range | ram speed | ram force |
|---|---|---|---|---|---|---|---|
| jack | jack down | slides | (0, 0.6, 5.2) | (0, -1, 0) | 0 to 0.5 m | 0.1 m/s | 30000 |

| point | on | at | what it is |
|---|---|---|---|
| cradle_front | frame | (0, 0.985, 3.3) | the top of a cradle, 1.76 m between its posts |
| cradle_rear | frame | (0, 0.985, -2.3) | the top of a cradle, 1.76 m between its posts |
| bundle | frame | (0, 0.785, 0.5) | origin of lp_pole_bundle when it lies here, turned half round: its bearers hang between the cradles |
| tow_eye | frame | (0, 0.56, 7) | goes on the truck's hitch |

Chains and hooks take hold at: left front tie-down (0.86, 0.88, 3.05), left rear tie-down (0.86, 0.88, -2.05), right front tie-down (-0.86, 0.88, 3.05), right rear tie-down (-0.86, 0.88, -2.05).

Tow eye at (0, 0.56, 7); it goes on the hitch of any of the trucks.

## `lp_wire_trailer`: Wire Trailer

A shaft for the big reel. The mod draws the turning reel on it.

| body | kg | on | solid boxes |
|---|---|---|---|
| frame | 980 |  | 9 |
| jack_leg | 30 | frame | 1 |

2 wheels of 28 kg each.

| joint | does |  | at | axis | range | ram speed | ram force |
|---|---|---|---|---|---|---|---|
| jack | jack down | slides | (0, 0.6, 2.72) | (0, -1, 0) | 0 to 0.5 m | 0.1 m/s | 30000 |

| point | on | at | what it is |
|---|---|---|---|
| shaft | frame | (0, 1.99, 0) | middle of the reel: lp_trailer_reel.mesh turns about x here |
| wire_out | frame | (0, 1.43, -1.62) | the wire leaves the trailer between the two rollers |
| reel_top | frame | (0, 2.852, 0) | the wire comes off the full reel here |
| brake | frame | (0.9, 1.95, 0.42) | the grip of the reel's brake |
| tow_eye | frame | (0, 0.56, 3.46) | goes on the truck's hitch |

Chains and hooks take hold at: left front tie-down (0.86, 0.72, 1.3), left rear tie-down (0.86, 0.72, -1.4), right front tie-down (-0.86, 0.72, 1.3), right rear tie-down (-0.86, 0.72, -1.4).

Tow eye at (0, 0.56, 3.46); it goes on the hitch of any of the trucks.

## `lp_generator_trailer`: Generator on a Trailer, 60 kVA

The generator on one axle.

| body | kg | on | solid boxes |
|---|---|---|---|
| frame | 1750 |  | 8 |
| jack_leg | 30 | frame | 1 |

2 wheels of 28 kg each.

| joint | does |  | at | axis | range | ram speed | ram force |
|---|---|---|---|---|---|---|---|
| jack | jack down | slides | (0, 0.6, 2.72) | (0, -1, 0) | 0 to 0.5 m | 0.1 m/s | 30000 |

| point | on | at | what it is |
|---|---|---|---|
| plug_1 | frame | (0.6, 1.21, 0.62) | a cable goes in here |
| plug_2 | frame | (0.6, 1.21, 0.75) | a cable goes in here |
| plug_3 | frame | (0.6, 1.21, 0.88) | a cable goes in here |
| breaker | frame | (0.566, 1.39, 0.985) | its breaker: lp_breaker.mesh, +x is out of the wall |
| start | frame | (0.565, 1.57, 0.84) | the start button |
| exhaust | frame | (0, 2.21, -0.8) | smoke comes out here |
| tow_eye | frame | (0, 0.56, 3.4) | goes on the truck's hitch |

Chains and hooks take hold at: left front tie-down (0.53, 0.64, 1.4), left rear tie-down (0.53, 0.64, -1.28), right front tie-down (-0.53, 0.64, 1.4), right rear tie-down (-0.53, 0.64, -1.28).

Tow eye at (0, 0.56, 3.4); it goes on the hitch of any of the trucks.

## `lp_pole`: Wood Pole, 12 m

One body. It lies along z with its top ahead and the crossarm up.

| body | kg | on | solid boxes |
|---|---|---|---|
| thing | 450 |  | 7 |

| point | on | at | what it is |
|---|---|---|---|
| butt | thing | (0, 0.165, -5.2) | middle of the lower end |
| top | thing | (0, 0.165, 6.8) | middle of the upper end |
| eye | thing | (0, 0.347, 4) | the lifting eye |
| claws | thing | (0, 0.165, 3.3) | where the claws hold it |
| insulator_1 | thing | (-1.12, 0.34, 6.41) | an insulator's bolt goes in here |
| insulator_2 | thing | (0.45, 0.34, 6.41) | an insulator's bolt goes in here |
| insulator_3 | thing | (1.12, 0.34, 6.41) | an insulator's bolt goes in here |
| transformer | thing | (0, 0.165, 4.7) | origin of lp_transformer_hung.mesh, on the pole's middle line |
| transformer_bolt_1 | thing | (0, 0.31, 4.95) | upper bolt |
| transformer_bolt_2 | thing | (0, 0.31, 4.45) | lower bolt |
| service | thing | (0, 0.293, 3.7) | the cable to a house starts here |

Chains and hooks take hold at: lifting eye (0, 0.347, 4), middle eye (0, 0.363, 0), butt eye (0, 0.383, -4.6), lifting band, left side (0.182, 0.165, 4), middle band, left side (0.198, 0.165, 0), butt band, left side (0.217, 0.165, -4.6), lifting band, right side (-0.182, 0.165, 4), middle band, right side (-0.198, 0.165, 0), butt band, right side (-0.217, 0.165, -4.6), lifting band, underside (0, -0.017, 4), middle band, underside (0, -0.033, 0), butt band, underside (0, -0.052, -4.6).

## `lp_pole_bundle`: 6 Wood Poles, 12 m

One body. The mod turns it into six `lp_pole`; `poles` in `figures.toml` says where each lies.

| body | kg | on | solid boxes |
|---|---|---|---|
| thing | 2740 |  | 8 |

| point | on | at | what it is |
|---|---|---|---|
| pole_1 | thing | (-0.335, 0.53, -0.16) | origin of lp_pole, turned half round about z |
| pole_2 | thing | (0, 0.53, 0) | origin of lp_pole, turned half round about z |
| pole_3 | thing | (0.335, 0.53, 0.16) | origin of lp_pole, turned half round about z |
| pole_4 | thing | (-0.335, 0.535, -0.16) | origin of lp_pole |
| pole_5 | thing | (0, 0.535, 0) | origin of lp_pole |
| pole_6 | thing | (0.335, 0.535, 0.16) | origin of lp_pole |

Chains and hooks take hold at: middle, top (0, 0.939, 0), front end, top (0, 0.939, 1.2), back end, top (0, 0.939, -1.2), middle, left side (0.574, 0.534, 0), front end, left side (0.574, 0.534, 1.2), back end, left side (0.574, 0.534, -1.2), middle, right side (-0.574, 0.534, 0), front end, right side (-0.574, 0.534, 1.2), back end, right side (-0.574, 0.534, -1.2), middle, underside (0, 0.13, 0), front end, underside (0, 0.13, 1.2), back end, underside (0, 0.13, -1.2).

## `lp_transformer`: Pole Transformer, 25 kVA

Stands on its feet. The two lugs at its back (-z) fit the bracket of the pole.

| body | kg | on | solid boxes |
|---|---|---|---|
| thing | 250 |  | 3 |

| point | on | at | what it is |
|---|---|---|---|
| eye | thing | (0, 1.42, 0) | the lifting eye |
| pole | thing | (0, 0.5, -0.5) | comes to lie on the pole's point `transformer`, z to the pole's front |
| bolt_1 | thing | (0, 0.75, -0.355) | upper bolt |
| bolt_2 | thing | (0, 0.25, -0.355) | lower bolt |
| high_1 | thing | (0.12, 1.24, 0.05) | the lead from the line goes on here |
| high_2 | thing | (-0.12, 1.24, 0.05) | the lead from the line goes on here |
| low_1 | thing | (0.09, 0.72, 0.33) | the cable side: power comes off here |
| low_2 | thing | (0, 0.72, 0.33) | the cable side: power comes off here |
| low_3 | thing | (-0.09, 0.72, 0.33) | the cable side: power comes off here |
| fuse | thing | (0.31, 0.8, 0) | its fuse |

Chains and hooks take hold at: lifting eye (0, 1.42, 0).

## `lp_big_reel`: Reel of Power Wire, 1000 m

1000 m of wire on chocks. The mod takes it onto the trailer.

| body | kg | on | solid boxes |
|---|---|---|---|
| thing | 640 |  | 3 |

| point | on | at | what it is |
|---|---|---|---|
| shaft | thing | (0, 1.02, 0) | middle of the reel, its shaft along x |

Chains and hooks take hold at: lifting eye (0, 2.02, 0).

## `lp_reels`: Guide Line, 2 reels of 500 m

Two reels of guide line on a pallet.

| body | kg | on | solid boxes |
|---|---|---|---|
| thing | 80 |  | 2 |

| point | on | at | what it is |
|---|---|---|---|
| piece_1 | thing | (0, 0.374, 0.29) | middle of a reel, its shaft along z |
| piece_2 | thing | (0, 0.374, -0.29) | middle of a reel, its shaft along z |

Chains and hooks take hold at: lifting eye (0.28, 0.5, 0).

## `lp_cables`: Service Cable, 2 reels of 60 m

Two reels of service cable on a pallet.

| body | kg | on | solid boxes |
|---|---|---|---|
| thing | 105 |  | 2 |

| point | on | at | what it is |
|---|---|---|---|
| piece_1 | thing | (0, 0.374, 0.29) | middle of a reel, its shaft along z |
| piece_2 | thing | (0, 0.374, -0.29) | middle of a reel, its shaft along z |

Chains and hooks take hold at: lifting eye (0.28, 0.5, 0).

## `lp_insulators`: Insulators, 2 boxes of 12

Two boxes of twelve insulators on a pallet.

| body | kg | on | solid boxes |
|---|---|---|---|
| thing | 60 |  | 2 |

| point | on | at | what it is |
|---|---|---|---|
| piece_1 | thing | (0.31, 0.104, 0) | middle of a box, at its foot |
| piece_2 | thing | (-0.31, 0.104, 0) | middle of a box, at its foot |

Chains and hooks take hold at: lifting eye (0.6, 0.3, 0).

## `lp_splices`: Wire Splice Kits, 4

Four splice kits on a pallet, each for one wire of three strands.

| body | kg | on | solid boxes |
|---|---|---|---|
| thing | 34 |  | 2 |

| point | on | at | what it is |
|---|---|---|---|
| piece_1 | thing | (0.205, 0.116, 0.145) | middle of a kit, at its foot |
| piece_2 | thing | (-0.205, 0.116, 0.145) | middle of a kit, at its foot |
| piece_3 | thing | (0.205, 0.116, -0.145) | middle of a kit, at its foot |
| piece_4 | thing | (-0.205, 0.116, -0.145) | middle of a kit, at its foot |

Chains and hooks take hold at: lifting eye (0.4, 0.2, 0).

## `lp_tools`: Line Tools: drill, cutters, bolts, remote control

Drill, cutters, bag of bolts and remote control in an open box.

| body | kg | on | solid boxes |
|---|---|---|---|
| thing | 45 |  | 2 |

| point | on | at | what it is |
|---|---|---|---|
| drill | thing | (-0.04, 0.189, 0.22) | where the drill lies |
| cutters | thing | (-0.13, 0.179, -0.05) | where the cutters lies |
| bag | thing | (0.28, 0.429, -0.3) | where the bag lies |
| remote | thing | (-0.18, 0.239, -0.29) | where the remote lies |

Chains and hooks take hold at: lifting eye (0.42, 0.304, 0).

## `lp_supply`: Grid Supply, 12 kV 500 kVA

Where the power comes from. Fixed switchgear on a slab.

| body | kg | on | solid boxes |
|---|---|---|---|
| thing | 2200 |  | 1 |

| point | on | at | what it is |
|---|---|---|---|
| high_1 | thing | (-0.55, 2.78, -0.45) | a wire of the line is tied here |
| high_2 | thing | (-0.55, 2.78, 0) | a wire of the line is tied here |
| high_3 | thing | (-0.55, 2.78, 0.45) | a wire of the line is tied here |
| breaker | thing | (1.245, 1.2, 0.3) | its breaker: lp_breaker.mesh, +x is out of the wall |

Chains and hooks take hold at: lifting eye (1.2, 2.1, 0).

## `lp_generator`: Generator, 60 kVA

60 kVA on skids.

| body | kg | on | solid boxes |
|---|---|---|---|
| thing | 1400 |  | 1 |

| point | on | at | what it is |
|---|---|---|---|
| plug_1 | thing | (0.6, 0.7, 0.62) | a cable goes in here |
| plug_2 | thing | (0.6, 0.7, 0.75) | a cable goes in here |
| plug_3 | thing | (0.6, 0.7, 0.88) | a cable goes in here |
| breaker | thing | (0.566, 0.88, 0.985) | its breaker: lp_breaker.mesh, +x is out of the wall |
| start | thing | (0.565, 1.06, 0.84) | the start button |
| exhaust | thing | (0, 1.7, -0.8) | smoke comes out here |

Chains and hooks take hold at: lifting eye (0, 1.46, 0.62).

## `lp_house`: House, 8 x 6 m

A small house with a meter box and a breaker panel outside.

| body | kg | on | solid boxes |
|---|---|---|---|
| thing | 60000 |  | 3 |

| point | on | at | what it is |
|---|---|---|---|
| meter | thing | (4.126, 1.5, 0) | lp_meter.mesh, +x is out of the wall |
| panel | thing | (4.022, 1.45, -0.55) | lp_panel.mesh, +x is out of the wall |
| service | thing | (4.17, 5.88, 0) | the cable from the pole is tied here |
| service_in | thing | (4.24, 6.21, 0) | and goes into the mast here |
| where_one_stands | thing | (4.9, 0, -0.25) | in front of the meter and the panel |

Chains and hooks take hold at: lifting eye (4, 2.7, 0).

## `lp_workshop`: Workshop, 14 x 9 m

A hall with a meter box and a breaker panel outside.

| body | kg | on | solid boxes |
|---|---|---|---|
| thing | 90000 |  | 2 |

| point | on | at | what it is |
|---|---|---|---|
| meter | thing | (7.126, 1.5, 0) | lp_meter.mesh, +x is out of the wall |
| panel | thing | (7.022, 1.45, -0.55) | lp_panel.mesh, +x is out of the wall |
| service | thing | (7.17, 6.51, 0) | the cable from the pole is tied here |
| service_in | thing | (7.24, 6.84, 0) | and goes into the mast here |
| where_one_stands | thing | (7.9, 0, -0.25) | in front of the meter and the panel |

Chains and hooks take hold at: lifting eye (7, 4.4, 0).

## `lp_hookup_house`: Power Hookup, House, 200 A

A power hookup on its pallet. The mod sets it down as one part that is carried and goes on a wall.

| body | kg | on | solid boxes |
|---|---|---|---|
| thing | 24 |  | 2 |

| point | on | at | what it is |
|---|---|---|---|
| piece_house | thing | (0, 0.334, 0) | the middle of its box |

Chains and hooks take hold at: lifting eye (0, 0.629, 0).

## `lp_hookup_shop`: Power Hookup, Shop, 400 A

A power hookup on its pallet, in one part.

| body | kg | on | solid boxes |
|---|---|---|---|
| thing | 44 |  | 2 |

| point | on | at | what it is |
|---|---|---|---|
| piece_shop | thing | (0, 0.559, 0) | the middle of its box |

Chains and hooks take hold at: lifting eye (0, 1.079, 0).

## `lp_hookup_warehouse`: Power Hookup, Warehouse, 1200 A

A power hookup on its pallet, in three parts.

| body | kg | on | solid boxes |
|---|---|---|---|
| thing | 124 |  | 4 |

| point | on | at | what it is |
|---|---|---|---|
| piece_meter | thing | (-0.38, 0.809, -0.2) | the middle of its meter cabinet |
| piece_main | thing | (0.5, 0.684, -0.2) | the middle of its main switch |
| piece_gutter | thing | (0, 0.209, 0.3) | the middle of its wire gutter |

Chains and hooks take hold at: lifting eye (0, 1.589, -0.2).

## `lp_tower_base`: Tower Section 1, Base

Lies along z with its top ahead. Its legs go 1.2 m into the ground.

| body | kg | on | solid boxes |
|---|---|---|---|
| thing | 1100 |  | 27 |

| point | on | at | what it is |
|---|---|---|---|
| foot | thing | (0, 1.29, -2.4) | the middle of its foot. The base: level with the ground |
| head | thing | (0, 1.29, 3.6) | the foot of the next section comes here |
| under_rear | thing | (0, 0.04, -3.6) | what it lies on, at the foot |
| under_front | thing | (0, 0.29, 3.6) | what it lies on, at the top |
| over_rear | thing | (0, 2.54, -2.4) | what lies on it, at the foot |
| over_front | thing | (0, 2.29, 3.6) | what lies on it, at the top |
| middle | thing | (0, 1.29, -0.15) | where its weight is |
| eye | thing | (0, 1.29, 4.16) | the lifting eye |
| tie_1 | thing | (1.052, 0.328, 2.1) | a tie-down goes on here |
| tie_2 | thing | (1.177, 0.203, -0.9) | a tie-down goes on here |
| tie_3 | thing | (-1.052, 0.328, 2.1) | a tie-down goes on here |
| tie_4 | thing | (-1.177, 0.203, -0.9) | a tie-down goes on here |

Chains and hooks take hold at: lifting eye (0, 1.29, 4.16), left front leg (1.052, 0.328, 2.1), left rear leg (1.177, 0.203, -0.9), right front leg (-1.052, 0.328, 2.1), right rear leg (-1.177, 0.203, -0.9).

## `lp_tower_middle`: Tower Section 2, Middle

Lies along z with its top ahead. The peg of the one below goes into its foot.

| body | kg | on | solid boxes |
|---|---|---|---|
| thing | 800 |  | 27 |

| point | on | at | what it is |
|---|---|---|---|
| foot | thing | (0, 1.04, -3) | the middle of its foot. The base: level with the ground |
| head | thing | (0, 1.04, 3) | the foot of the next section comes here |
| under_rear | thing | (0, 0.04, -3) | what it lies on, at the foot |
| under_front | thing | (0, 0.3, 3) | what it lies on, at the top |
| over_rear | thing | (0, 2.04, -3) | what lies on it, at the foot |
| over_front | thing | (0, 1.78, 3) | what lies on it, at the top |
| middle | thing | (0, 1.04, -0.15) | where its weight is |
| eye | thing | (0, 1.04, 3.56) | the lifting eye |
| tie_1 | thing | (0.795, 0.335, 1.5) | a tie-down goes on here |
| tie_2 | thing | (0.925, 0.205, -1.5) | a tie-down goes on here |
| tie_3 | thing | (-0.795, 0.335, 1.5) | a tie-down goes on here |
| tie_4 | thing | (-0.925, 0.205, -1.5) | a tie-down goes on here |

Chains and hooks take hold at: lifting eye (0, 1.04, 3.56), left front leg (0.795, 0.335, 1.5), left rear leg (0.925, 0.205, -1.5), right front leg (-0.795, 0.335, 1.5), right rear leg (-0.925, 0.205, -1.5).

## `lp_tower_top`: Tower Section 3, Top

The same, smaller.

| body | kg | on | solid boxes |
|---|---|---|---|
| thing | 500 |  | 27 |

| point | on | at | what it is |
|---|---|---|---|
| foot | thing | (0, 0.78, -2.5) | the middle of its foot. The base: level with the ground |
| head | thing | (0, 0.78, 2.5) | the foot of the next section comes here |
| under_rear | thing | (0, 0.04, -2.5) | what it lies on, at the foot |
| under_front | thing | (0, 0.26, 2.5) | what it lies on, at the top |
| over_rear | thing | (0, 1.52, -2.5) | what lies on it, at the foot |
| over_front | thing | (0, 1.3, 2.5) | what lies on it, at the top |
| middle | thing | (0, 0.78, -0.15) | where its weight is |
| eye | thing | (0, 0.78, 3.06) | the lifting eye |
| tie_1 | thing | (0.565, 0.305, 1.25) | a tie-down goes on here |
| tie_2 | thing | (0.675, 0.195, -1.25) | a tie-down goes on here |
| tie_3 | thing | (-0.565, 0.305, 1.25) | a tie-down goes on here |
| tie_4 | thing | (-0.675, 0.195, -1.25) | a tie-down goes on here |

Chains and hooks take hold at: lifting eye (0, 0.78, 3.06), left front leg (0.565, 0.305, 1.25), left rear leg (0.675, 0.195, -1.25), right front leg (-0.565, 0.305, 1.25), right rear leg (-0.675, 0.195, -1.25).

## `lp_tower_arm`: Tower Section 4, Crossarm

Lies as it stands, along z. It is hauled on its side.

| body | kg | on | solid boxes |
|---|---|---|---|
| thing | 600 |  | 29 |

| point | on | at | what it is |
|---|---|---|---|
| pin_1 | thing | (0, 2.16, -4.5) | a wire lies here, along x |
| pin_2 | thing | (0, 2.16, 0) | a wire lies here, along x |
| pin_3 | thing | (0, 2.16, 4.5) | a wire lies here, along x |
| roller | thing | (0, 0.83, 1) | a roller stands here while a wire is pulled |
| foot | thing | (0, 0, 0) | the middle of its foot |
| under_rear | thing | (-0.47, 0.62, -1.2) | it is hauled on its side: what it lies on then |
| under_front | thing | (-0.47, 0.62, 1.2) | the same, at its other end |
| middle | thing | (0, 0.62, 0.2) | where its weight is |
| eye | thing | (0, 1.93, 0.2) | the lifting eye |
| tie_1 | thing | (0, 0.055, 1) | a tie-down goes on here |
| tie_2 | thing | (0, 0.055, -1) | a tie-down goes on here |
| tie_3 | thing | (0, 0.88, 1) | a tie-down goes on here |
| tie_4 | thing | (0, 0.88, -1) | a tie-down goes on here |

Chains and hooks take hold at: lifting eye (0, 1.93, 0.2), lower front beam (0, 0.055, 1), lower rear beam (0, 0.055, -1), upper front beam (0, 0.88, 1), upper rear beam (0, 0.88, -1).

## `lp_flatbed`: Tower Flatbed

Nine metres of deck for two sections of a tower.

| body | kg | on | solid boxes |
|---|---|---|---|
| frame | 1900 |  | 4 |
| jack_leg | 30 | frame | 1 |

4 wheels of 28 kg each.

| joint | does |  | at | axis | range | ram speed | ram force |
|---|---|---|---|---|---|---|---|
| jack | jack down | slides | (0, 0.6, 5.35) | (0, -1, 0) | 0 to 0.5 m | 0.1 m/s | 30000 |

| point | on | at | what it is |
|---|---|---|---|
| deck | frame | (0, 0.99, 0.05) | the middle of its deck, on the wood |
| tie_1 | frame | (1.15, 1.02, 3.6) | a tie-down goes on here |
| tie_2 | frame | (1.15, 1.02, -3.4) | a tie-down goes on here |
| tie_3 | frame | (-1.15, 1.02, 3.6) | a tie-down goes on here |
| tie_4 | frame | (-1.15, 1.02, -3.4) | a tie-down goes on here |
| tow_eye | frame | (0, 0.56, 7) | goes on the truck's hitch |

Chains and hooks take hold at: left front tie-down (1.15, 1.02, 3.6), left rear tie-down (1.15, 1.02, -3.4), right front tie-down (-1.15, 1.02, 3.6), right rear tie-down (-1.15, 1.02, -3.4).

Tow eye at (0, 0.56, 7); it goes on the hitch of any of the trucks.

## `lp_hv_source`: Off-Map Power Source, 138 kV

Side a is all it has. Its wires may leave any way.

| body | kg | on | solid boxes |
|---|---|---|---|
| thing | 1500 |  | 10 |

| point | on | at | what it is |
|---|---|---|---|
| breaker | thing | (2.166, 1.26, 0) | its switch: lp_breaker.mesh, +x is out of the wall |
| a_1 | thing | (-1.6, 3.98, 0) | a wire is tied here, on side a |
| a_2 | thing | (0, 3.98, 0) | a wire is tied here, on side a |
| a_3 | thing | (1.6, 3.98, 0) | a wire is tied here, on side a |
| eye | thing | (0.8, 2.7, 0) | the lifting eye |
| middle | thing | (0, 1, 0) | where its weight is |

Chains and hooks take hold at: lifting eye (0.8, 2.7, 0).

## `lp_hv_switch`: Disconnect Switch, 138 kV

The mod draws `lp_hv_blade.mesh` at `blade_1` to `blade_3`, tipped up by `open_deg` when it is open.

| body | kg | on | solid boxes |
|---|---|---|---|
| thing | 900 |  | 16 |

| point | on | at | what it is |
|---|---|---|---|
| blade_1 | thing | (-1.6, 3.8, 0.75) | the hinge of a blade, lp_hv_blade.mesh: it lies along -z when it is shut |
| blade_2 | thing | (0, 3.8, 0.75) | the hinge of a blade, lp_hv_blade.mesh: it lies along -z when it is shut |
| blade_3 | thing | (1.6, 3.8, 0.75) | the hinge of a blade, lp_hv_blade.mesh: it lies along -z when it is shut |
| breaker | thing | (1.936, 1.11, 0) | its switch: lp_breaker.mesh, +x is out of the wall |
| a_1 | thing | (-1.6, 3.76, -0.88) | a wire is tied here, on side a |
| a_2 | thing | (0, 3.76, -0.88) | a wire is tied here, on side a |
| a_3 | thing | (1.6, 3.76, -0.88) | a wire is tied here, on side a |
| b_1 | thing | (-1.6, 3.76, 0.88) | a wire is tied here, on side b |
| b_2 | thing | (0, 3.76, 0.88) | a wire is tied here, on side b |
| b_3 | thing | (1.6, 3.76, 0.88) | a wire is tied here, on side b |
| eye | thing | (0.8, 2.7, 0) | the lifting eye |
| middle | thing | (0, 1.7, 0) | where its weight is |

Chains and hooks take hold at: lifting eye (0.8, 2.7, 0).

## `lp_hv_breaker`: Circuit Breaker, 138 kV

Side a is to -z, side b to +z.

| body | kg | on | solid boxes |
|---|---|---|---|
| thing | 1800 |  | 27 |

| point | on | at | what it is |
|---|---|---|---|
| breaker | thing | (2.046, 0.68, 0) | its switch: lp_breaker.mesh, +x is out of the wall |
| a_1 | thing | (-1.6, 3.388, -0.945) | a wire is tied here, on side a |
| a_2 | thing | (0, 3.388, -0.945) | a wire is tied here, on side a |
| a_3 | thing | (1.6, 3.388, -0.945) | a wire is tied here, on side a |
| b_1 | thing | (-1.6, 3.388, 0.945) | a wire is tied here, on side b |
| b_2 | thing | (0, 3.388, 0.945) | a wire is tied here, on side b |
| b_3 | thing | (1.6, 3.388, 0.945) | a wire is tied here, on side b |
| eye | thing | (0.8, 2.12, 0) | the lifting eye |
| middle | thing | (0, 1.1, 0) | where its weight is |

Chains and hooks take hold at: lifting eye (0.8, 2.12, 0).

## `lp_hv_transformer`: Substation Transformer, 138 to 12 kV

High voltage on side a, to -z, the 12 kV of the street on side b.

| body | kg | on | solid boxes |
|---|---|---|---|
| thing | 2900 |  | 18 |

| point | on | at | what it is |
|---|---|---|---|
| a_1 | thing | (-1, 4.075, -0.45) | a wire is tied here, on side a |
| a_2 | thing | (0, 4.075, -0.45) | a wire is tied here, on side a |
| a_3 | thing | (1, 4.075, -0.45) | a wire is tied here, on side a |
| b_1 | thing | (-1, 3.175, 0.52) | a wire is tied here, on side b |
| b_2 | thing | (0, 3.175, 0.52) | a wire is tied here, on side b |
| b_3 | thing | (1, 3.175, 0.52) | a wire is tied here, on side b |
| eye | thing | (0.5, 3.62, 0.04) | the lifting eye |
| middle | thing | (0, 1.25, 0) | where its weight is |

Chains and hooks take hold at: lifting eye (0.5, 3.62, 0.04).

## `lp_hv_frame`: Dead-End Frame, 9 m

The wires hang under its beam, 7.6 m up.

| body | kg | on | solid boxes |
|---|---|---|---|
| thing | 2200 |  | 14 |

| point | on | at | what it is |
|---|---|---|---|
| a_1 | thing | (-2.6, 7.62, 0) | a wire is tied here, on side a |
| a_2 | thing | (0, 7.62, 0) | a wire is tied here, on side a |
| a_3 | thing | (2.6, 7.62, 0) | a wire is tied here, on side a |
| eye | thing | (0, 9.78, 0) | the lifting eye |
| middle | thing | (0, 2.6, 0) | where its weight is |

Chains and hooks take hold at: lifting eye (0, 9.78, 0).

## `lp_hv_bus`: Bus Stand, 6 m

Its tubes run along z.

| body | kg | on | solid boxes |
|---|---|---|---|
| thing | 520 |  | 11 |

| point | on | at | what it is |
|---|---|---|---|
| a_1 | thing | (-1.6, 3.73, -2.95) | a wire is tied here, on side a |
| a_2 | thing | (0, 3.73, -2.95) | a wire is tied here, on side a |
| a_3 | thing | (1.6, 3.73, -2.95) | a wire is tied here, on side a |
| b_1 | thing | (-1.6, 3.73, 2.95) | a wire is tied here, on side b |
| b_2 | thing | (0, 3.73, 2.95) | a wire is tied here, on side b |
| b_3 | thing | (1.6, 3.73, 2.95) | a wire is tied here, on side b |
| eye | thing | (0.8, 2.76, 0) | the lifting eye |
| middle | thing | (0, 1.7, 0) | where its weight is |

Chains and hooks take hold at: lifting eye (0.8, 2.76, 0).

## `lp_hv_house`: Substation Control House

The mod shows a card at `board`.

| body | kg | on | solid boxes |
|---|---|---|---|
| thing | 2800 |  | 5 |

| point | on | at | what it is |
|---|---|---|---|
| board | thing | (1.436, 1.55, -0.7) | the board on its wall |
| eye | thing | (0, 3.03, 0) | the lifting eye |
| middle | thing | (0, 1.25, 0) | where its weight is |

Chains and hooks take hold at: lifting eye (0, 3.03, 0).

## `lp_hv_reel`: Reel of High-Voltage Wire, 1000 m

Fits the wire trailer as `lp_big_reel` does.

| body | kg | on | solid boxes |
|---|---|---|---|
| thing | 780 |  | 3 |

| point | on | at | what it is |
|---|---|---|---|
| shaft | thing | (0, 1.02, 0) | middle of the reel, its shaft along x |

Chains and hooks take hold at: lifting eye (0, 2.02, 0).

## `lp_plant_switchgear`: Factory Hookup: Switchgear, 3000 A

The main switch of a factory. A crane sets it on its place, on its own foot.

| body | kg | on | solid boxes |
|---|---|---|---|
| thing | 2400 |  | 4 |

| point | on | at | what it is |
|---|---|---|---|
| breaker | thing | (2.196, 1.26, 0) | its switch: lp_breaker.mesh, +x is out of the wall |
| eye | thing | (0, 2.58, 0) | the lifting eye |
| middle | thing | (0, 1.05, 0) | where its weight is |

Chains and hooks take hold at: lifting eye (0, 2.58, 0).

## `lp_plant_transformer`: Factory Hookup: Transformer

Between the frame and the switchgear of a factory.

| body | kg | on | solid boxes |
|---|---|---|---|
| thing | 2800 |  | 9 |

| point | on | at | what it is |
|---|---|---|---|
| bush_1 | thing | (-0.9, 2.55, 0.45) | the wire down from the frame ends here |
| bush_2 | thing | (0, 2.55, 0.45) | the wire down from the frame ends here |
| bush_3 | thing | (0.9, 2.55, 0.45) | the wire down from the frame ends here |
| eye | thing | (0, 2.22, 0) | the lifting eye |
| middle | thing | (0, 1, 0) | where its weight is |

Chains and hooks take hold at: lifting eye (0, 2.22, 0).

## `lp_plant_frame`: Factory Hookup: Line Frame, 7 m

The power line is tied to its top. It stands over the transformer.

| body | kg | on | solid boxes |
|---|---|---|---|
| thing | 1200 |  | 8 |

| point | on | at | what it is |
|---|---|---|---|
| high_1 | thing | (-0.9, 7.67, 0) | a wire is tied here, on side high |
| high_2 | thing | (0, 7.67, 0) | a wire is tied here, on side high |
| high_3 | thing | (0.9, 7.67, 0) | a wire is tied here, on side high |
| eye | thing | (0.45, 7.4, 0) | the lifting eye |
| middle | thing | (0, 3, 0) | where its weight is |

Chains and hooks take hold at: lifting eye (0.45, 7.4, 0).

## `lp_light_trailer`: Light Trailer, 4 Lamps

The base of the generator's trailer with a mast of two sections. The mod works its rams, and lays `lp_lit_trailer.mesh` over its lamps while they shine.

| body | kg | on | solid boxes |
|---|---|---|---|
| frame | 1150 |  | 9 |
| jack_leg | 30 | frame | 1 |
| mast_a | 40 | frame | 1 |
| mast_b | 65 | mast_a | 2 |

2 wheels of 28 kg each.

| joint | does |  | at | axis | range | ram speed | ram force |
|---|---|---|---|---|---|---|---|
| jack | jack down | slides | (0, 0.6, 2.72) | (0, -1, 0) | 0 to 0.5 m | 0.1 m/s | 30000 |
| mast_a | lower section of the mast up | slides | (0, 1.6, -0.55) | (0, 1, 0) | 0 to 1.75 m | 0.22 m/s | 12000 |
| mast_b | upper section of the mast up | slides | (0, 1.6, -0.55) | (0, 1, 0) | 0 to 1.75 m | 0.22 m/s | 12000 |

| point | on | at | what it is |
|---|---|---|---|
| start | frame | (0.492, 1.192, 0.04) | its start button: the generator and the four lamps together |
| winch | frame | (0.25, 1.25, -0.55) | the crank of its winch: mast up and down |
| shine_1 | mast_b | (0.62, 3.03, -0.28) | a lamp shines from here |
| shine_2 | mast_b | (0.21, 3.03, -0.28) | a lamp shines from here |
| shine_3 | mast_b | (-0.21, 3.03, -0.28) | a lamp shines from here |
| shine_4 | mast_b | (-0.62, 3.03, -0.28) | a lamp shines from here |
| tow_eye | frame | (0, 0.56, 3.4) | goes on the truck's hitch |

Chains and hooks take hold at: left front tie-down (0.53, 0.64, 1.08), left rear tie-down (0.53, 0.64, -0.94), right front tie-down (-0.53, 0.64, 1.08), right rear tie-down (-0.53, 0.64, -0.94).

Tow eye at (0, 0.56, 3.4); it goes on the hitch of any of the trucks.

## `lp_road_light`: Road Light with Its Own Pole, 7 m

A crane sets it down on its own foot. The road runs along z, its arm goes out to +x.

| body | kg | on | solid boxes |
|---|---|---|---|
| thing | 980 |  | 3 |

| point | on | at | what it is |
|---|---|---|---|
| service | thing | (0, 5.9, 0) | its service cables are tied here, all of them |
| meter | thing | (-0.105, 0.95, 0) | its hand hole, with the switch |
| shine_1 | thing | (1.72, 6.66, 0) | it shines from here |
| eye | thing | (-0.17, 1.9, 0) | the lifting eye |
| middle | thing | (0.05, 0.7, 0) | where its weight is |

Chains and hooks take hold at: lifting eye (-0.17, 1.9, 0).

## `lp_flood_lights`: Flood Lights, 2 on Stands

Two flood lights on a pallet, folded.

| body | kg | on | solid boxes |
|---|---|---|---|
| thing | 52 |  | 3 |

| point | on | at | what it is |
|---|---|---|---|
| piece_1 | thing | (0, 0.104, 0.165) | middle of a flood light, folded, at its foot |
| piece_2 | thing | (0, 0.104, -0.165) | middle of a flood light, folded, at its foot |

Chains and hooks take hold at: lifting eye (0, 0.481, 0).

## `lp_wall_lanterns`: Wall Lanterns, 2

Two wall lanterns on a pallet.

| body | kg | on | solid boxes |
|---|---|---|---|
| thing | 22 |  | 3 |

| point | on | at | what it is |
|---|---|---|---|
| piece_1 | thing | (0.14, 0.104, 0) | middle of a wall lantern, at its foot |
| piece_2 | thing | (-0.14, 0.104, 0) | middle of a wall lantern, at its foot |

Chains and hooks take hold at: lifting eye (0, 0.561, 0).

## `lp_post_lamps`: Post Lamps, 2

Two post lamps on a pallet, lying.

| body | kg | on | solid boxes |
|---|---|---|---|
| thing | 68 |  | 3 |

| point | on | at | what it is |
|---|---|---|---|
| piece_1 | thing | (0, 0.104, 0.13) | middle of a post lamp, lying, at its foot |
| piece_2 | thing | (0, 0.104, -0.13) | middle of a post lamp, lying, at its foot |

Chains and hooks take hold at: lifting eye (0, 0.391, 0).

## `lp_path_lights`: Path Lights, 4

Four path lights on a pallet.

| body | kg | on | solid boxes |
|---|---|---|---|
| thing | 30 |  | 5 |

| point | on | at | what it is |
|---|---|---|---|
| piece_1 | thing | (0.14, 0.104, 0.14) | middle of a path light, at its foot |
| piece_2 | thing | (-0.14, 0.104, 0.14) | middle of a path light, at its foot |
| piece_3 | thing | (0.14, 0.104, -0.14) | middle of a path light, at its foot |
| piece_4 | thing | (-0.14, 0.104, -0.14) | middle of a path light, at its foot |

Chains and hooks take hold at: lifting eye (0, 0.801, 0).

## Plain models

Drawn by the mod's code, in the folder of `figures.toml`. Where hands go and where a hook takes them is there too.

| model |  |
|---|---|
| `lp_insulator` | its foot at 0, on the crossarm; the wire lies in the groove 0.185 m up |
| `lp_insulator_box` | twelve, 54 x 30 x 40 cm, a grip at each end |
| `lp_transformer_hung` | 0 on the pole's middle line, +z away from the pole |
| `lp_bolt` | its head at 0, the shaft back along -z |
| `lp_drill` | 0 in the hand, it drills along +z |
| `lp_drill_bit` | the turning part, about z through y = 0.088 |
| `lp_cutters`, `lp_cutters_shut` | a hand on each handle, 55 cm long |
| `lp_bag` | bolts and splices, hangs from its grip |
| `lp_remote` | the box with six sticks, a hand on the bar at each end |
| `lp_roller` | 0 in its groove, its foot 0.2 m lower on the crossarm |
| `lp_board` | what the three wires hang on behind the guide line |
| `lp_splice` | over two ends of wire, along z; the mod draws it thicker, to go over the wire |
| `lp_splice_kit` | a tool box, 38 x 22 x 17 cm, 0 in its middle, the handle along x |
| `lp_reel`, `lp_reel_empty` | a carried reel of wire, shaft along z |
| `lp_guide_reel`, `lp_guide_reel_empty` | the same with guide line |
| `lp_trailer_reel`, `lp_trailer_reel_empty` | the big reel, turns about x |
| `lp_trailer_bar` | the bar that reel turns on, along x: on the empty trailer or in the reel that hangs over it |
| `lp_wire`, `lp_guide_line`, `lp_hook_line`, `lp_cable` | 1 m long along z with a radius of 1 m, to be stretched to size |
| `lp_meter` | 0 on the wall, +x out of it |
| `lp_panel` | the breaker panel, door open |
| `lp_panel_breaker` | one for each place in `panel.breakers` |
| `lp_breaker` | the big lever of the supply and the generator; off is -110 degrees about z |
| `lp_wall_house`, `lp_wall_shop`, `lp_wall_meter`, `lp_wall_main`, `lp_wall_gutter` | the parts of the hookups on a wall. 0 is the middle, +z out of the wall |
| `lp_wall_pipe`, `lp_wall_strap` | the pipe over them and a clamp round it: 1 m long along z with a radius of 1 m |
| `lp_wall_cap` | the bent cap on the pipe, for a radius of 1 m, +y up and +z out of the wall |
| `lp_house_lit`, `lp_workshop_lit` | the windows with light in them, laid over the building |
| `lp_lamp_flood`, `lp_lamp_post`, `lp_lamp_path` | a light as it stands, its foot at 0 |
| `lp_lamp_lantern` | 0 is the middle of its back, on the wall, +z out of it |
| `lp_lamp_*_carried` | the same as one carries it, 0 in the middle |
| `lp_lit_*` | the glass of a light while it shines, laid over it |
| `lp_plan_*`, `lp_plan_*_solid` | what Planner shows of a planned thing: bright bars, and the same with see-through faces. A pole stands with its foot in the ground, a transformer has 0 where its own foot is |

