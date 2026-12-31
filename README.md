# Lines & Power for Dirt Town

Drill holes, stand poles in them, pull wire over the poles, hang transformers and bring power to houses. With bucket trucks, crane trucks with an
auger, and trailers for poles and wire. All of it is the game's own physics: a pole that lies in the grass is the pole that stands in the line later.

## Install
1. Install the Dirt Town Mod Loader 4.0 or newer, by veilednet.
2. Put **Hand Tools** 0.2.0 or newer in the game's `mods` folder. Lines & Power needs it.
3. Put `LinesPower-0.1.3.zip` in the `mods` folder as it is, or unpack it there. It holds `lines_power` and `lines_power_items`, two parts of one mod, and it needs both.
4. Start the game. The trucks and materials are at the station.

It works alone. With **Economy** you buy or hire the trucks, buy the material, and take line work as jobs. With **Planner** you lay the line out
as a hologram first, and see what is wrong with it and what it takes.

For single player: in multiplayer it does nothing.

Made for Dirt Town 0.2.0 (`8bc760ee0dcf`). On another version it stays off and says so in `mods/modloader.log`, until it is updated.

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
- **Service cable:** 60 m on a reel, from a transformer or a generator to the meter of a house or workshop.
- **Switches:** the supply and each building have a breaker, each transformer a fuse, and a generator is started and stopped. They stay as you leave them.
- **Never work on a live line.** The card tells you when it is live. Switch the supply off first.

A house or workshop has power or it has not. The card at its meter says what is missing, such as "The transformer's fuse is open". One transformer does for as many
buildings as its cables reach, and a generator has plugs for three.

The finished house and workshop are no longer sold: you draw and build your own. One that stands on your map goes on working. To get rid of it, take its cable off,
stand at its meter and hold the key the card names. It goes back, and on your home map you get its price back.

## Buildings you draw yourself
With Planner 0.3 there is a power hookup for the outside wall of a building: house 200 A, shop 400 A, warehouse 1200 A and factory 3000 A. Each goes with a breaker box of the Builder mod. On the plan a
service cable joins the first three, and a power line goes straight to the factory's, which has its own transformer. Planner then tells you whether the building would have power. They are only on the plan so far: you cannot install them yet.

## When something comes down
A pole that is knocked over or dug free takes its wires down with it. They come off on that side and stay tied at the other. What is behind them is dark until the line is up again.

Set a new pole, go to the wire's **loose end** and pick it up. The card says how far away it is. Take it up in the bucket and hold `E` to tie the three wires on. The loose end
has a little length to spare. If it is still too short for where the new pole stands, cut it at its other end, wind it up, and draw a new one.

Nothing can be tied on while the line is live. Switch the supply off first.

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
with three older ones beside it.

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
