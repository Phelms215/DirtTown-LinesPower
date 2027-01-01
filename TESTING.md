# What was played in the game, with real keys

## Not yet
Lights (0.3.0). Nobody has seen any of this in the game:
- [ ] The light trailer: hitched, towed, parked. Crank: the mast goes up in two sections and stays up, comes down, and is as it was after a save. It does not shake or tip the trailer
- [ ] Its button: the four lamps glow, at the top of the mast, and go out
- [ ] Glow: looks lit by day, is not too much, and no flicker where it lies over the glass
- [ ] Flood light: pallet turns into two, carried, set up, cord to a running generator. Generator off: dark, and the card says why. Hold `R`: in the hands again
- [ ] The same at a power hookup and at a live outlet of Builder
- [ ] Wall lantern on a wall that is built, both sides, not over a door. Post lamp and path light on the ground and on a slab: they stand on it
- [ ] Six path lights, 7 m apart, only the first near power: all lit, one switch
- [ ] Road light on a crane, chained at its eye from the ground: hangs nearly upright, goes to its place on the plan, chain off, stands
- [ ] Service cable from a transformer to a road light, and from light to light: it hangs between them. Three at one light, taken off one by one
- [ ] `E` and `R` at its switch. A row in Planner: 30 m apart, cables between, the arm to the side one wants, turns to built one by one
- [ ] Over a save: all lights, switches and cables. A save of 0.2.0 loads

Splices (0.3.0). Nobody has seen any of this in the game:
- [ ] The pallet of four kits from the shop: it turns into four kits, each can be carried, laid on a truck and hung on a bucket, and is there after a save
- [ ] A wire cut at one pole. Cutters at it where it lies: two cuts, the middle piece wound up
- [ ] Kit in hand at two loose ends side by side: spliced, one wire on the ground, a sleeve on each strand. Picked up and tied on: the house has light again
- [ ] Kit in hand at one end with the wire trailer near: a coil of 30 m at the end, the reel has that much less, and the end can be walked off with
- [ ] Two wires, each tied at its far end, the pole between them gone: joined on the ground, the wire goes up. The same from the bucket, with one end in the hands and the kit on the bucket
- [ ] In the bucket at a pole that is too far: the card says so, and with kit and trailer a piece goes on, then it can be tied
- [ ] Refused: a live line, high-voltage wire to street wire, too short together
- [ ] Over a save: loose and up, the sleeves are where they were. A save of 0.2.0 loads

Hired workers, with Staff 0.3.0 (the log says "3 of 3 jobs for hired workers on the line trucks"). Nobody has seen any of this in the game:
- [ ] Each truck driven by a worker on a level road, and parked at a pole. Legs down, up again before it drives
- [ ] Work with me: hook to where I look, pick up a transformer, hold it at its place, two bolts from a second bucket, chain off, pack up. It hangs still enough to bolt
- [ ] The old transformer: hook to it, chained on, bolts loosened, set down
- [ ] I take the levers in the middle of it, and let go: they wait, then go on
- [ ] Set the planned poles: two holes, poles lying beside, then from a bundle on the trailer. They stand firm
- [ ] Insulators: drill, bag and box on the ground by the truck. Three on, tight. The bag is empty: they say so
- [ ] Bucket and crane truck: a planned transformer hung, bolted, lead clamped. Fuse shut by me, there is light
- [ ] Saved in the middle of each, and loaded. Stop in the middle: legs and boom stay as they are, and the truck is mine

- [ ] Cherry picker: legs, boom, both limits, work from its bucket
- [ ] A tow chain round a bundle: standing up and tipped on its side, from both sides, then on the crane's hook. The chain is drawn round it, and gone when it is taken off
- [ ] A bundle brought over the pole trailer goes onto it by itself and its chains come off, from either side, turned either way. Across it: it says so. It stays there on the road. Chained again it can be lifted off, and goes on again after
- [ ] A tow chain round a single pole, from any side. The card is right while its other end is still in the hand
- [ ] Pole trailer with a bundle: straps cut, a pole taken off with the crane, and with the claws
- [ ] The other trailers on the road: wire trailer, generator trailer
- [ ] A big reel onto the wire trailer
- [ ] Generator: started, a cable on it, a house on it
- [ ] Wire: wound up, off the ground and onto the trailer
- [ ] N with a load on the hook, and without
- [ ] A hole half filled over a save
- [ ] A pole knocked over while the supply is on
- [ ] Main breaker off, over a save
- [ ] The boom stops before the rider bumps into something (the distances are right, the stop was only tried in test/boom.cpp)
- [ ] Planner: planned things turn into built and damaged ones; a row over a hill; a corner; the plan over a save; a contract with it
- [ ] The line job on BidBoard counts, to its payout
- [ ] The SDK's example, the pump house
- [ ] The crowded pole once more, with finished trucks
- [ ] With the loader's extended luau off
- [ ] The setting "write the trucks' state into the log" back to no

- [ ] Tower: sections from the shop, onto the flatbed (both loads), chained down, on the road, over a save, off again
- [ ] Tower: base over its plan and without one, on a slope, each next section, the wrong one first, leaning; with Geländekran RT
- [ ] Tower: stands again over a save, comes apart from the top, its plan turns into built
- [ ] High-voltage wire: its reel onto the wire trailer, guide line over two and three towers, drawn, sagged, clamped; over a save; cut, tied on again, wound up; not over poles, and wood pole wire not over towers
- [ ] Substation: each piece from the shop, by crane onto its plan and without one
- [ ] Substation: wires tied from the bucket between all pieces, both sides of a breaker, tower to frame, transformer to pole; over a save
- [ ] Substation: source, disconnect (its blades go up), breaker; a house far down the street gets light; each card names what is missing; the control house switches the breaker
- [ ] Substation: a piece pulled away with wires on it: they tear off, the street goes dark

- [ ] Hookups on a wall: house, shop and warehouse from their crates; onto the plan's place and onto a wall without one; brick on the wall; second story; the bright edges; screws, pipe; the cable up its pipe; main breaker; over a save
- [ ] Hookups: taken off with R, all parts back, the plan says planned again; refused while a cable is on it; a wall not built yet says so
- [ ] Factory: three pieces by truck and crane, onto the plan and without one, the frame last; wires from a pole, a grid supply and a substation; its main breaker; one piece pulled away: the factory goes dark
- [ ] Substation pieces hung by their eye: they hang askew, and still go to their place (the limit was changed for that in 0.2.0)
- [ ] A breaker box of the Builder mod gets power from each of the four

## Done
- [x] Loads (2026-12-30, template map): crane, flatbed, all four tower sections, all substation pieces and the high-voltage reel come from the shop, look right and are there again after a save and restart; Planner shows them; the log is clean
- [x] A bundle brought over the pole trailer goes onto it by itself and the chain comes off. It lay askew, because the crane truck stood where its crossarms belong: it says so now (not tried since)
- [x] Trucks bought and brought, driven, legs down on a slope, stowed
- [x] A hole dug, a pole stood with the claws and with the hook, dirt back in, tamped
- [x] Insulators, rollers, guide line, winch, sag, clamps; the wire tied on; a transformer hung and wired; the house has power
- [x] Works or does not: loose wire, supply off and on, over a save; nothing is tied on or cut while the supply is on
- [x] Crowded pole, one crane and three buckets: nothing shakes, over a save too; stowed in between; a wire cut and tied on again from a bucket
- [x] The boom comes up against a pole: it stops, and gets away again
- [x] A truck that leans: the bucket comes down, no longer boom from 9 degrees on (7 with a load)
- [x] Remote control: picks a truck, works its boom
- [x] Tools on the bucket's hooks, over a save
- [x] Planner: the Power section plans, warns, counts material and finds what is built
