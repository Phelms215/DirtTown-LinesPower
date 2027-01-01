# Working with Lines & Power

With one C header, `sdk/power.h`, your mod can

* have **buildings that take power**, and the player leads a service cable to them just as to a house
* **ask which power hookups** the player has put on their own buildings, and whether those have power
* have **sources** that give it: a turbine, a plant
* **ask** what stands and hangs on the map, and what is live
* **hang something on the poles**, such as fiber
* **be told** when power comes and goes, when a pole stands or falls, and when a wire goes up or comes down

Power is a plain yes or no: a building has it or it has not. There is no limit to what one source or transformer feeds.

Lines & Power stays optional for your mod. `sdk/example` is a small mod with a pump house and a clamp on a pole.

## Start
Copy `sdk/power.h` into your project. It needs nothing else.
```cpp
#include "power.h"
static const PowerApi* power;

static void Tick(uintptr_t site) {
    static bool asked = false;
    static unsigned opened = 0;
    if (!asked) { asked = true; power = PowerBind(); if (power) power->Tell("mymod", Told); }      // null when Lines & Power is not installed
    if (!power) return;
    if (const unsigned now = power->Opened(); now != opened) { opened = now; if (now) AddOurs(site); }
}
```
Bind from your first tick, not from `DllMain`: then it does not matter which mod loads first. Call everything from the game's main thread.

`Opened()` is another number each time a map or a save is opened, and 0 while there is none. **Add everything of yours again when it changes.** In
multiplayer Lines & Power does nothing, and `Opened()` stays 0.

What can be refused returns 0. `Why()` then says why, in a sentence you may show to the player. A building or source that is refused is in
`mods/modloader.log` too.

## A building that takes power
```cpp
static uint32_t pump;
static void AddOurs(uintptr_t site) {
    PowerBuilding b = {};
    b.mod = "mymod"; b.key = "pump_1"; b.title = "Pump house";
    b.at[0] = x; b.at[1] = y; b.at[2] = z; b.yaw = yaw;      // the middle of its floor
    b.size[0] = 4; b.size[1] = 3; b.size[2] = 6;             // wide, high, long
    b.cable[0] = 2.2; b.cable[1] = 3.4;                      // the cable is tied here: 2.2 m to the left of its middle, 3.4 m up
    b.hand[0] = 2.1; b.hand[1] = 1.4;                        // and here is its meter
    pump = power->Building(site, &b);                        // 0: refused
}
```
Your mod draws the building and its meter. Lines & Power draws the cable. The player connects it from the meter or from a bucket, sees there whether it
has power, and switches its main breaker. If you want a card of your own at that place, set `no_card = 1` and use `Switch`.

* `cable` and `hand` go with the building: to its left, up, and forward.
* The same `mod` and `key` again puts the new one in the place of the old one, with the same number. That is how you move a building. A cable that no longer
  reaches comes off. Two mods may use the same key.
* `off = 1` brings a new one with its main breaker off. After that it stays as the player or your mod leaves it.

```cpp
PowerState s;
if (power->State(pump, &s)) { s.has; s.why; }
```
`has` is 1 when it can run. When it is 0, `why` says what is missing, such as "The transformer's fuse is open". A new building shows its power after half a second.

`Remove(pump)` takes it away for good. Its cable then lies there, wound up.

## A source
```cpp
PowerSource w = {};
w.mod = "mymod"; w.key = "turbine"; w.title = "Wind turbine";
w.at[0] = x; w.at[1] = y; w.at[2] = z;
w.end_count = 1; w.ends[0][1] = 1.2; w.ends[0][2] = 0.8;     // one plug, 1.2 m up at its front
w.hand[1] = 1.4; w.hand[2] = 0.8;                            // its breaker
turbine = power->Source(site, &w);
```
This one gives power to service cables, as a generator does, and has one to three plugs. With `line = 1` it feeds a line, as the grid supply does. Then
`ends` are the three places where the wires are tied, and the player ties them from a bucket at a pole within 25 m.

It gives power as long as its breaker is on. The player switches it, and your mod can with `Switch(turbine, 0)`: no wind, no power. With `no_card = 1` there is no
card at it, and only your mod switches it. Several sources may feed one line: it is live as long as one of them is on.

A new source comes with its breaker off, because nothing can be tied to one that is on. `on = 1` changes that.

## Saving
You do not need to save anything about cables. After loading, a building or source of yours is **known but waits**: its cables and wires are still on it, but it has
no power. As soon as you add it with the same `mod` and `key`, it has its number and its breaker back, and power flows.

If you have no notes of your own on where your building stood, ask:
```cpp
PowerState s;
if (uint32_t id = power->Id("mymod", "pump_1")) if (power->State(id, &s)) { s.at; s.yaw; s.waits; }
```
Numbers stay the same over a save of the same map.

When a player takes your mod out, the cable stays where it was. The player can take it off by hand, and the card there says that a mod is missing. When your mod comes back
first, everything is as before. A building that nothing is tied to is forgotten at the next save without your mod.

## The network
```cpp
static PowerPole poles[256];
int n = power->Poles(poles, 256);            // how many there are, which may be more than fit
```
`Wires`, `Transformers` and `Cables` work the same way. `Pole(id, &p)`, `Wire`, `Transformer` and `Cable` read one by its number and return 0 when it is gone.
`Nearest(x, z, within, &p)` finds the pole nearest to a spot.

| | |
|---|---|
| a pole | where its foot is, whether it stands firm, whether it is live, its transformer, how many lines are tied to it |
| a wire | its two ends, whether it is up, and whether it is live: never while it is down. All three strands are one wire here |
| a transformer | its pole, whether its lead is on the line, whether its fuse is shut, and whether it gives power |
| a cable | what it comes from and goes to, its length, and whether it is live |

The ends of wires and cables are numbers of poles, transformers, buildings and sources. `State` also answers for our own houses, workshops, power hookups, generators and supplies.

`Changes()` goes up when something comes, goes, is switched, goes live or goes dark. Read the lists again only then. A pole that is being
moved does not count.

After a map opens, poles take a few seconds to stand as they did. Wait for `Settled()` before you decide that one has fallen.

## Hookups
Since version 2. A building the player builds has a power hookup outside: a meter on its wall, or for a factory a plant of its own beside it. If your mod draws what is inside, such as
lights or a breaker box, look for a hookup of the right sort near it.
```cpp
if (power->version >= 2) {                   // Lines & Power 0.2.0 or newer
    static PowerHookup all[64];
    int n = std::min(64, power->Hookups(all, 64));
    for (int i = 0; i < n; i++) if (all[i].sort == POWER_HOUSE && Close(all[i].at)) { all[i].has; all[i].why; }
}
```
| | |
|---|---|
| `id` | its number, the same over a save. `State`, `Switch` and the ends of cables use it too |
| `plan` | Planner's piece it is, or 0 when it was put up without a plan |
| `sort` | `POWER_HOUSE` 200 A, `POWER_SHOP` 400 A, `POWER_WAREHOUSE` 1200 A, `POWER_FACTORY` 3000 A |
| `at`, `yaw` | its foot on the wall, looking out of it. A factory's: the middle of its three pieces, on the ground |
| `set` | 1 when it is up and fastened. One that is not whole yet is in the list too, with 0 |
| `has` | 1 when it gives power to the building now, its main breaker included |
| `why` | when it gives none: what is missing, in a sentence for the player |

`Changes()` goes up when any of it changes. A factory's hookup is in the list as soon as its switchgear stands.

## On the poles
```cpp
PowerClamp c = {};
c.mod = "mymod"; c.key = "fiber_17"; c.pole = pole.id;
c.up = 7; c.tall = 0.2;                      // its middle, in metres from the pole's foot, and how much of the pole it takes
c.turn = 0;                                  // the side the crossarm is on
uint32_t clamp = power->Clamp(site, &c);
if (!clamp) ml->Toast(power->Why());         // "Something of the mod tv hangs there already"
```
* A pole is 12 m long and stands about 1.8 m in the ground. `low` and `high` in `PowerPole` say between which heights there may be room: from just over the ground to 7.9 m
  from its foot. Above that is the place of the transformer, its cables and the line, whether there are any yet or not, so nothing of yours is ever in the way there.
* A clamp keeps 1 m away from wires and cables that pass by, live or not, and 5 cm from other clamps. `Room` asks the same without taking the place.
  This is looked at when you take it: a wire that is strung there later is not stopped by your clamp.
* The same `mod` and `key` again moves the clamp. `Remove` takes it off.

```cpp
PowerSpot s;
if (power->Spot(clamp, &s)) { s.at; s.out; s.up; s.firm; }
```
`at` is on the pole's surface, `out` points away from the pole, `up` along it. Ask each time you draw it: that is where it is right now, also on a pole that is falling or
hangs on a crane. What hangs **between** poles is up to you. When `firm` is 0, let it come down.

After loading, add your clamps again like your buildings. You get the same place back. For 20 seconds nobody else can take it; after that, a mod that has not come back may
lose it.

## Being told
```cpp
static void Told(uintptr_t site, const PowerNews* n) {
    if (n->what == POWER_ON)  { /* n->id, n->key: this building of yours has power now */ }
    if (n->what == POWER_OFF) { /* and now it has none */ }
    if (n->what == POWER_POLE_LOOSE) { /* the pole n->id */ }
}
```
| | |
|---|---|
| `POWER_ON`, `POWER_OFF` | one of your buildings. A new one counts as dark, so the first news is that it has power. After a map opens it is told again |
| `POWER_CLAMP_GONE` | the pole is not on this map any more, and the clamp went with it |
| `POWER_POLE_FIRM`, `_LOOSE`, `_GONE` | any pole. A loose one may still be falling |
| `POWER_WIRE_UP`, `_DOWN` | any wire, with its two `ends` |

Each mod has one callback. It is called at the end of our tick, when nothing is half done, so you may call anything from it, `Remove` and `Tell` too. News about poles and wires
starts when `Settled()` is 1. If your callback crashes, the log names your mod and Lines & Power carries on.

## Lamps
Since version 3. Every lamp that is on, with all it takes to make it light something up. The game has no night yet, so nothing does so far.
```cpp
if (power->version >= 3) {                   // Lines & Power 0.3.0 or newer
    static PowerLamp all[256];
    int n = std::min(256, power->Lamps(all, 256));
    for (int i = 0; i < n; i++) { all[i].at; all[i].to; all[i].reach; all[i].wide; }
}
```
| | |
|---|---|
| `id` | the light it is on. The four lamps of a light trailer have the same one |
| `kind` | `light_trailer`, `road_light`, `flood_light`, `wall_lantern`, `post_lamp`, `path_light`, or a word of another mod |
| `at`, `to` | where it shines from, and which way, with a length of 1 |
| `reach`, `wide` | how many meters, and the opening angle in degrees from one side to the other |

Lamps of your own go into the same list. Hand in all that are on each time one goes on, goes off or moves. What you hand in takes the place of what you handed in before.
```cpp
PowerLamp mine[1] = {};
mine[0].id = 7; strcpy(mine[0].kind, "yard_lamp");
mine[0].at[0] = x; mine[0].at[1] = y + 6; mine[0].at[2] = z; mine[0].to[1] = -1; mine[0].reach = 20; mine[0].wide = 120;
power->Shine(site, "mymod", mine, 1);        // (site, "mymod", 0, 0): none is on
```
A map begins without any: when `Opened()` has changed, hand them in again. Nothing of it is saved. `Changes()` does not count lamps.

## What stays the same
`PowerGet(1)` keeps giving you this table. Newer versions only add to its end: look at `version` before you use something that came later. `PowerBind()` does not ask for more than 1, so it also
finds an older Lines & Power. There may be new kinds of news: leave alone what you do not know.
