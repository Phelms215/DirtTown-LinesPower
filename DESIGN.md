# Lines & Power: how it is built

A mod of its own, one for lines and power together. It needs Hand Tools (drill, cutters, remote, reels and boxes are carried through its SDK). Economy, Planner and Concrete are used when they are there, through their SDKs. Nothing of `core/` is linked in; `rope.h` moves over with its tests. Everything native; no script anywhere.

## Never
- Nothing pops into place. No "press here, then go there". A pole that lies is the same pole that stands later.
- No step asks for one certain truck, for two trucks, or for two people. Any truck with the right gear does it.
- Never "the" truck, "the" line, "the" player. Each truck, reel, line and pole keeps its own state, so several can be busy at once.
- Tools, boxes and reels one carries are never vehicles.

## Setting a pole
1. **One item, `lp_pole`:** 12 m of wood, about 450 kg, a crossarm bolted on, an eye for the hook a third from the top. Bought one by one or as a bundle of 6 that fits the pole trailer. Loaded with a crane, tied down with the game's own chains, towed.
2. **The hole:** the auger digs where its tip is, as deep as it is fed, in the game's own ground. What comes up lies round the hole. Rock and concrete stop it, and it says so.
3. **Lifting:** hook on, lift, swing, lower into the hole. The claws at the boom's head keep it upright. All of it is the game's own physics.
4. **Filling in:** the spoil goes back with a shovel, a machine, or from the truck with the auger's own scraper; or concrete from a mixer. 
5. **It holds** when it stands within 3 degrees of upright, its foot is at least 1.5 m under the ground round it, and the ground (or hard concrete) is closed round it. Then it stands firm and wire may hang on it. Before that it leans on the claws and falls when it is let go. Dug free, or knocked with enough force, it is loose again and what hangs on it comes down.
6. Mending a line uses the same: the fallen pole is loose, a new one goes in the hole.

## Trucks and trailers (settled by the user; models from the old mod, new names, every ram that has to hold on a hand pump)
| Item | Does |
|---|---|
| `lp_bucket_truck` | light, bucket at the end of two booms: insulators, wire, bolts |
| `lp_bucket_crane` | the do-it-all: heavy telescopic boom, bucket at its end, winch line beside the bucket, auger folded along the arm that swings down when it is wanted |
| `lp_crane_digger` | the same boom without a bucket: holes, poles, and its winch pulls wire |
| `lp_cherry_picker` | bucket for tall structures |
| `lp_pole_trailer`, `lp_pole_bundle` | tows 6 poles |
| `lp_wire_trailer`, `lp_big_reel` | 1000 m of wire on a shaft, with a brake |

- One routine moves any of them: `boom::Step(truck, wish)`. A wish comes from the driver's seat, from whoever stands in the bucket, or from the **remote control** in somebody's hands. Guards are the same for all: legs down first, not over the cab, not beyond what the crane may carry at that reach, slower near the end.
- Outriggers: they go down until each bears (its joint stops moving under a push), and level the truck.
- In the bucket one stands on its floor and moves with it. Hooks on its rim carry the drill, cutters, fastener bag and remote: look at one and it glows, press to take it or hang it back.

## Up on the pole
- Insulator: take one out of the bag, hold it at the empty hole of the crossarm, drill it tight.
- Transformer: 250 kg, lies on the ground or on a truck. Hook on, crane it up to its bracket, hold it there, drill in two bolts, let the hook go. It stays where the crane holds it; without the bolts it goes down with the hook.
- Wire: the way we have it. Guide line walked from pole to pole and hung in rollers, the wire coupled to it at the trailer, any winch pulls it through, sag set with the winch, then clamped at each pole from a bucket. Several lines can be in the making at once.
- Cutters: cut a wire (it comes down if nobody holds it), take a splice out of the bag and join two ends.
- Spans over 75 m: the card says so when the pole is stood up and before the guide line is walked on.
- A pole or trailer that goes away in the middle of the work: the line drops to the ground there, nothing is lost from the reel.

## Power
A thing has power or it has not. Nothing else counts, and there is no limit to how many hang on one transformer.
- A line is live when it is joined, over poles, to a grid supply that is switched on. A transformer gives power when both its bolts are in, its lead is on a live line and its fuse is shut. A generator gives power when it runs. A building has power when a cable joins it to one of the two and its main breaker is on.
- `src/net/grid` works that out in one walk over what is joined, with its tests in `test/grid.cpp`. `mains.cpp` says twice a second what there is, and at once when something is switched; it is only worked out again when something is different.
- Supply, generator (also on a trailer), the transformer's fuse and the main breaker are plain switches. Only the player changes them, or another mod through the SDK. A building's main breaker comes on, all else comes off, and a save keeps only those that are different. What older saves say of blown fuses, burnt transformers and heat is left alone.
- Nobody works on a live line, and the card says why. Nothing hurts anybody.
- A wire that came down is no line any more: what is behind it is dark.

### Put off on purpose
Not decided yet, so nothing is built for them:
- fires from shorts
- players getting hurt
- how realistic failures are: phases, volts, overload
- where generation comes in

The git tag `full-power` has the detailed calculation: volts, amps, heat, fuses that blow and wires that are dangerous on the ground.

## For other mods
`sdk/power.h`, told in `docs/sdk.md`, with an example in `sdk/example`: buildings that take power, sources on a cable or on the line, asking what is live, clamps on poles, and news. Fiber for the Data mod hangs on the same poles through it.
- What others brought is in `src/net/guests`, with numbers from 0x10000000 on, so that a cable or a wire can end there as at a thing of our own. `src/api.cpp` only hands it on.
- A save keeps all of it. After loading it waits, cables and wires and all, until its mod adds it again. Without that mod the cable stays, and can be taken off by hand.
- The top of every pole, from 1 m under where the service cable starts, is ours, even when nothing hangs there yet. Others get what is below, and our own work never asks them.
- Nobody is called in the middle of our work. `src/net/news` compares poles and wires with how they were, and `api::Tick` tells it last of all.

## Economy and Planner
- Prices, shop department "Line work" and the existing jobs as data files. Counts: `poles`, `line_m`, `transformers`, `powered`, `broken`. `Lays("power.")` puts down a contract's poles and wires. `Hauls` sends poles, reels and what is on a truck along.
- Planner: the section "Power" (`src/plan.cpp`, all sums in `src/net/layout.cpp`, tried in `test/plan.cpp`): pole, line, transformer, service cable, grid supply, house, workshop, generator. Lines hang on the plan as `wires.cpp` hangs them, with the same tie points, slack and longest span. Who will have power comes from the same walk as on the map, with the plan and what stands taken together and all of it switched on.
  - Checks: span and cable too long, wire too near the ground, a line without a supply or without a transformer, things nothing is joined to, a crossarm more than 15 degrees off its line. Only where something is still to be built.
  - What stands on the map is matched to the plan once a second, whether Planner is open or shut: by a mark on the piece (`power.stands`), else by what is nearest. Built when it stands, damaged when it comes down. What stands there and was never planned comes on the plan as built while Planner is open, so a planned line can begin at it, and goes again with the thing.
  - Planner cannot turn or move a piece for us. A row turns its poles square to it by itself; at a corner the plan says how far to turn the pole.
  - Shopping list: `mod/lines_power.planner.toml` has the names and prices of `lines_power.prices.toml`. Holograms: `lp_plan_*.mesh` from `tools/holograms.py`.

## To be tried in the game before anything is built on it
1. The auger's hole in dirt: how wide do its sides fall in, does a 12 m pole stand in it.
2. A pole on the crane's hook: lifted at its eye, swung, lowered into the hole, let go after filling in.
3. The game's own chains: does the player hook on with the belt's chain, and can a mod let go of the hook.
4. Making a standing pole firm and loose again (`Anchor` of core), over a save.
5. Standing in a bucket that moves, with rams on hand pumps and no script.
6. Crowded pole: one crane truck and three bucket trucks round one pole (asked for by the user), early with the old models, again at the end.
