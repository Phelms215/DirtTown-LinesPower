# Lines & Power for Dirt Town

Drill holes, stand poles in them, pull wire over the poles, hang transformers and bring power to buildings. With bucket trucks, crane trucks with an
auger, and trailers for poles and wire. All of it is the game's own physics: a pole that lies in the grass is the pole that stands in the line later.

## Install
1. Install the Dirt Town Mod Loader 4.0 or newer, by veilednet.
2. Put **Hand Tools** 0.2.1 or newer in the game's `mods` folder. Lines & Power needs it.
3. Put `LinesPower-0.3.0.zip` in the `mods` folder as it is, or unpack it there. It holds `lines_power` and `lines_power_items`, two parts of one mod, and it needs both.
4. Start the game. The trucks and materials are at the station.

It works alone. With **Economy** you buy or hire the trucks, buy the material, and take line work as jobs. With **Planner** you lay the line out
as a hologram first, and see what is wrong with it and what it takes.

For single player: in multiplayer it does nothing.

Made for Dirt Town 0.2.0 (`8bc760ee0dcf`) and its staging5 version (`d92831bb5c11`). On another version it stays off and says so in `mods/modloader.log`, until it is updated.

## The trucks
| | |
|---|---|
| **Bucket truck, 14 m** | light, two booms and a bucket: insulators, wire, bolts |
| **Bucket and crane truck with auger** | does all of it: digs, lifts, and has a bucket at the end of the boom |
| **Crane truck with auger** | the same boom without a bucket: holes, poles, transformers, and its winch pulls wire |
| **Cherry picker, 38 m** | a bucket for tall structures |
| **Pole trailer** | carries six poles |
| **Wire trailer** | carries the big reel, with a brake on its shaft |
| **Tower flatbed** | carries two sections of a steel tower |
| **Light trailer** | four lamps on a mast of 6.5 m, with a generator of its own |

No step asks for one certain truck. One person can do all of it alone, and several can work on one line without waiting for the same truck.

**Legs first.** The boom only moves when the truck stands on its legs. They level it as far as they reach, which is about 7 degrees of slope. On
steeper ground the truck leans, and tells you.

**In the bucket.** Let it down, stand beside it and press `R` to climb in; the same key lets you out when it is low enough. The boom's keys work
from in there. Drill, cutters and the bag of insulators hang on its rim.

**From the ground.** The remote control from the line tools works any truck within 45 m, legs too.

## Setting a pole
1. **The hole.** Swing the auger out, set it where the pole goes, switch it on and feed it down, about 1.8 m. Bring it up to clear the dirt.
2. **The pole.** Bring the hook over the eye of the pole, look at the eye and press `E` to chain it on. Lift it, swing it over the hole and let it down.
3. **Turn it.** Its crossarm has to lie square to the line. Stand by the pole and hold `E`: it turns as you turn. In the hole it stays as you leave it.
4. **Plumb.** Steer with the boom until it leans less than 3 degrees.
5. **Fill in** round it: with a shovel, with a machine, or with the auger's own scraper. Concrete works too.
6. "The pole stands firm." Let the hook down until the chain is slack, then open the hook.

It needs at least 1.5 m of ground round its foot. Dig it free and it is loose again. A crane that pulls hard enough draws a bare one out.

**A bundle of six** comes strapped together. Wrap a tow chain round it (`2`), from whichever side you stand, and put the chain's other end on the crane's hook. Or bring the hook over it and press `E`.
Chain it at its middle, or it hangs askew. Bring it close over the pole trailer, lying along it, and it goes onto it by itself, crossarms to the back, and the chains come off. On the ground, cut its straps and the poles lie side by side.

## A steel tower
Four sections: base, middle, top, crossarm. It is 19 m high, so it takes a real crane from another mod: any crane whose hook takes a tow chain will do.

1. **Plan it** with Planner, if you have it: the crossarm lies across the line.
2. **Haul it** on the tower flatbed, in two trips: base and crossarm, then middle and top. Bring a section close over the deck and it lies down there and is chained down.
   When a crane lifts it again, the tie-downs come off by themselves.
3. **Stand it.** Chain a section by the eye on its top, so it hangs upright. Bring the base close to its place and it goes into the ground. Without a plan it goes in where you set it down.
4. **Bring the next one** close over it: it goes on, and the chain comes off. They only go on in their order, and the tower tells you which one is next.

The one on top comes off again when a crane pulls it up.

## Pulling wire
1. Bolt **three insulators** on each crossarm, from a bucket: take one out of the bag, put it on an empty hole, tighten it with the drill.
2. Take the end of the **guide line** up to the first pole. Lay it in a roller there and on every other pole, and put its reel down at the last one.
3. Hang the **big reel** on the wire trailer with a crane, and stand the trailer before the first pole.
4. Lead the guide line's far end to the **winch** of a crane truck beyond the last pole, its boom up and in line with the poles.
5. **Couple** the wire to the guide line at the first roller, and pull. Go slowly when the coupling passes a roller, or it jumps out.
6. The winch sets the **sag**. The card says what is right for your longest span.
7. **Clamp** the wire on every pole. The line is up.

Poles stand 80 m apart at most.

## High voltage
The wire for the steel towers goes up in the same way as that of the poles, with the same tools:

- It comes on its own reel, **high-voltage wire**, for the same wire trailer. The guide line, the winch, the sag and the clamping are the same. Spans are 15 to 120 m.
- One line goes over poles or over towers, not over both.

## A substation
It turns the high voltage of the towers into what the wood poles carry. The smallest one that works: **off-map power source**, **circuit breaker**, **substation transformer**, and a pole beside that.

1. **Set the pieces down** with a crane. All of them weigh less than 3 t. Over its place on the plan a piece goes there by itself.
2. **Tie them together.** Go up in a bucket beside one of them, look at the next one, and hold to pull its three wires over. They reach 40 m, and 25 m from the transformer to the first pole.
   A breaker, a disconnect switch, a bus and the transformer have two sides: what comes in on one goes out on the other.
3. **Switch it on:** the source, the disconnect switch, the breaker. Each has its lever on its side.

| | |
|---|---|
| **Off-map power source** | where the power comes from. It can also stand far off, with a line of towers to the substation |
| **Disconnect switch** | three blades: up is open |
| **Circuit breaker** | switches the line |
| **Substation transformer** | high side in, street side out |
| **Dead-end frame** | the line from the towers comes down here |
| **Bus stand** | carries the power on between two pieces |
| **Control house** | the board on its wall says what is still missing, and switches the breaker |

It works or it does not, and each card says which piece is missing.

## Power
- **Grid supply:** stands within 25 m of the first pole. Its wires are tied from a bucket. Its breaker has to be off for that.
- **Transformer:** a crane holds it before its bracket, and you drill in two bolts from a bucket. Clamp its lead to one of the wires, take the hook off, then shut its fuse.
- **Service cable:** 60 m on a reel, from a transformer or a generator to the power hookup on a building.
- **Switches:** the supply and each building have a breaker, each transformer a fuse, and a generator is started and stopped. They stay as you leave them.
- **Never work on a live line.** The card tells you when it is live. Switch the supply off first.

A building has power or it has not. The card at its meter says what is missing, such as "The transformer's fuse is open". One transformer does for as many
buildings as its cables reach, and a generator has plugs for three.

The finished house and workshop are no longer sold: you draw and build your own. One that stands on your map goes on working. To get rid of it, take its cable off,
stand at its meter and hold the key the card names. It goes back, and on your home map you get its price back.

## Power for a building you build
Each building gets a power hookup outside, and that goes with a breaker box inside, from the Builder mod:

| hookup | for | how it comes |
|---|---|---|
| **House, 200 A** | a house | one box, carried by hand |
| **Shop, 400 A** | a big house, a garage, a shop | one cabinet, carried by hand |
| **Warehouse, 1200 A** | a warehouse | meter cabinet, main switch and wire gutter, each carried by hand |
| **Factory, 3000 A** | a factory | three pieces for a truck and a crane, beside the building |

**On the wall: house, shop, warehouse**
1. Take the box to the outside wall. Drawn with Planner, it goes to its place on the plan. Without that, look at any outside wall of the plan that is built, and it goes where you look. Bright edges show the place.
2. `E` hangs it there. Then, with empty hands, `E` turns in its two screws, and once more puts its pipe up. A warehouse has three parts to hang and screw on first, in any order.
3. Take a **service cable** from a transformer or a generator to it, and pull it up the pipe.
4. Its main breaker is on the box. The card says what is still missing.

It needs Planner: walls are known from the plan only. To take it off again, take its cable off, then hold `R` at it. You get all its parts back.

**The factory's**
1. Set **switchgear**, **transformer** and **line frame** down with a crane, each by the eye on its top. The frame goes last: it stands over the transformer. Over its place on the plan a piece goes there by itself, and without a plan the second and third go beside the first.
2. A pole, a grid supply or a substation transformer has to stand within 25 m of the frame. Go up in a bucket beside either end, look at the other, and hold to pull the three wires over.
3. Its main breaker is on the side of the switchgear.

Its transformer is its own, so it needs no other one, and no service cable. A generator cannot feed it.

## Lights
The game has no night yet, so the lamps glow and light nothing up so far. All lights are switched by hand, with `E`, and stay as you leave them.

| | | power |
|---|---|---|
| **Light trailer** | tow it where you work, like the generator trailer | its own generator |
| **Flood light** | on a stand, carried by hand | plugs in by itself, within 15 m |
| **Road light** | on its own pole and concrete foot, 7 m high | service cable |
| **Wall lantern** | on the outside wall, beside the door | plugs in by itself, within 20 m |
| **Post lamp** | for a driveway or a yard, 2.2 m high | plugs in by itself, within 30 m, or to another post lamp within 15 m |
| **Path light** | low, along a path | plugs in by itself, within 30 m, or to another path light within 8 m |

**What plugs in by itself** takes the nearest running generator, power hookup that gives power, or live outlet of the Builder mod. Its card says what is missing. Only the flood light shows its cord.
Take one in your hands and press `E` where it should stand or hang. A wall lantern goes on a wall that is drawn with Planner and built. To take one with you again, hold `R` at it with empty hands.
Path lights that hang together have one switch.

**Light trailer.** The panel on the generator switches the lamps on and off. The crank on the mast puts it up and down. Let it down before you tow.

**Road lights** are for a road without a power line. On a wood pole that has power, the street light of the Utilities mod does it.
1. In Planner, under Power, Equipment, drag a row of **Road lights** along the road. They stand 30 m apart, with a cable from each to the next. The arm goes out to one side of the row.
2. Lift each one by the eye on its pole, with a crane that lifts 1 t. Over its place on the plan it goes there by itself. Without a plan, set it down where you like.
3. Lead a **service cable** from a transformer or a generator to one of them, and one from each light to the next. Three cables go to one light. A cable that hangs from light to light takes a reel, as any other.
4. The switch is at the foot of the pole. `E` switches that one, `R` all of the row.

## When something comes down
A pole that is knocked over or dug free takes its wires down with it. They come off on that side and stay tied at the other. What is behind them is dark until the line is up again.

Set a new pole, go to the wire's **loose end** and pick it up. The card says how far away it is. Take it up in the bucket and hold `E` to tie the three wires on. The loose end
has a little length to spare. If it is still too short for where the new pole stands, splice a piece on.

Nothing can be tied on, cut or spliced while the line is live. Switch the supply off first.

**Splicing.** Splice kits come four on a pallet. One kit joins all three strands of a wire, by hand, and is used up. Hold `E` for about five seconds:

| | |
|---|---|
| **Two loose ends** | bring one beside the other, within 4 m, put it down and take a kit to them. Or keep the end in your hands, with the kit beside you |
| **A piece more** | with no second end there, the kit puts 30 m from the reel of a wire trailer on the end. The trailer stands within 14 m. Less when there is less on the reel, but at least 5 m |
| **Up in the bucket** | hang a kit on the bucket and take a loose end up. Another end that lies within 7 m below is pulled up to you, when it is long enough. At a pole the wire is too short for, a piece comes off the trailer below |

When both wires are tied at their other ends, the splice is drawn tight at once and the wire is up. So a pole can go out of a line: cut its wires, take it out, and join the two ends.
A small sleeve on each strand shows where it was done. Power runs through it.

**A bad piece in a wire that is down.** With the cutters, hold `E` at the wire where it lies. Two cuts take a piece out. Wind that up, and splice the ends, with new wire between them if they no longer reach.
High-voltage wire is spliced the same way, but not to the wire of the street.

## Hired workers
With the **Staff** mod 0.3.0 or newer, and Economy, people you hire work with these trucks. Give a worker the truck on LinkedDig, or stand near it and press `Shift+F4`.

**Work with me**, for all four trucks. They drive to the pole you look at, or else to you, and put the legs down. Then you tell them what to do in the same list on `Shift+F4`:

- bring the hook or the bucket to where you look, or the bucket down to you
- pick up the pole or transformer you look at, set it down where you look, take the chain off
- **hold the transformer at its place on the pole**, until your two bolts are in
- bring the hook to the transformer that hangs there, so that you can chain it on and loosen its bolts
- a little higher, a little lower, pack up

So two people change a transformer: they work the crane, and you have the drill in the bucket of another truck.

**Set the planned poles**, for the two trucks with an auger. They drill where Planner has a pole, chain on a pole that lies ready, stand it square and plumb in the hole, fill in, and go to the next. Poles have to lie within
120 m. A bundle on the pole trailer or on the ground is opened for it, which takes wire cutters near the truck.

**Put on the insulators of the planned poles**, for trucks with a bucket. It takes a drill, a bag and boxes of insulators within 14 m of the truck, or on its bucket. They use yours up, one for each. The bucket and crane truck also hangs the planned
transformers that lie ready, bolts them on and clamps the lead. It leaves the fuse open, for you to shut. The crossarm is part of the pole, so there is none to hang.

They work by the same rules as you: nothing on a live line, nothing without material, legs first. When something is missing they stop and say what. Take the levers or sit in the truck and it is yours; they go on when you let go. Stop ends it. A save in the middle is taken up again.
Keep out from under what hangs on the hook.

## Keys
In the cab, the game's own panel at the right shows them:

| | |
|---|---|
| Legs down, up | `Delete`, `Insert` |
| Turn the boom | `J`, `L` |
| Boom up, down | `I`, `K` |
| Boom longer, shorter; upper boom of the bucket truck | arrows |
| Hook down, up | `PageDown`, `PageUp` |
| Auger out or away; down, up; on or off | `'`; `Z`, `Q`; `;` |
| Push the dirt back in | `Y` |
| Claws | `X` |
| Open the hook | `N` |
| Slow and careful | `O` |
| Stow everything | `P` |

In a bucket and on the remote control, slow and careful is `B`, and `,` `.` `O` `U` move the boom's length and the upper boom or bucket. Change these in `mod_configs\lines_power.ini` in
the game's folder.

## Your files
Poles, wires and cables are kept in the `lines_power\sites` folder of your Dirt Town profile (`%APPDATA%\Dirt Town\<number>`), one file for each save,
with three older ones beside it. Go back to an older save and the line is as it was then: what belongs to your last ten saves, and to one a day for a month, is in `kept` there, 200 MB at most. If the mod's items are missing for a while, what hangs on them waits until they are back.

## For modders
One C header lets your mod add buildings that take power, sources that give it, and things that hang on the poles: [docs/sdk.md](docs/sdk.md). The points and
joints of all items are in [docs/items.md](docs/items.md).

## Building
Windows with WSL, the Visual Studio 2022 Build Tools, Python 3 with numpy, and g++ for the tests.
```
test/run.sh            # tries all that does not need the game
./build.sh             # models, items and the mod, in build/
./dll.sh               # only the mod's code
./build.sh check       # all of it, and looks the items over
```
How it is put together is in [DESIGN.md](DESIGN.md).
