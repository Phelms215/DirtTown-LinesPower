// Moves any of the booms: the bucket truck's, the crane's, the cherry picker's. One routine, with the same guards for all of them,
// whoever asks: the driver, somebody in the bucket, or somebody with the remote control. No calls into the game: test/boom.cpp tries it.
//
// Degrees, metres and seconds. A lift of more than 0 is up. What it answers are shares of each ram's own rate, -1 to 1.
#pragma once
#include <string>
#include <vector>

namespace boom {
constexpr int LEGS = 4, REACHES = 4;

// Where the boom would hit its own truck. Turned up to this far from home, either way, and slid out at least that much, it has to be
// lifted so far. The first row that fits counts. As [<truck>.guard] in figures.toml, which test/boom.cpp compares
struct Row { double turned, out, lift; };
using Rows = std::vector<Row>;
double Least(const Rows& rows, double slew, double out);
struct Rig {
    const char* item;
    bool upper, turn, crane;                                       // a second boom; a bucket that turns; hook, claws, winch and auger
    int reaches; double reach;                                     // sliders one after the other, and how long each is
    double slew_rate, lower_rate, upper_rate, reach_rate;          // of the rams, a second
    Rows bare, swings, hangs;                                      // as it is; while the auger swings out or back; while that hangs
    double limit = 0;                                               // m from the middle of its turntable that the bucket may be out. 0: as far as it gets
};
const std::vector<Rig>& Rigs();
const Rig* RigOf(const char* item);                                // null: none of ours

struct Read {                                                      // what the joints say
    double slew = 0, lower = 0, upper = 0, reach[REACHES] = {}, turn = 0, hoist = 0, swing = 0, feed = 0, claws = 0;
    double leg[LEGS] = {}, high[LEGS] = {};                        // m it is out; how much higher this corner of the truck is than its middle, as a slope
    double corner[LEGS] = {};                                      // m, how high the truck is there
    double gap[LEGS] = {};                                         // m of air under this foot
    double nod = 0;                                                // degrees the bucket or the head is tipped, more than 0: back
    double hangs = 0;                                              // degrees the auger is short of hanging straight down
    double off = 0;                                                // degrees the truck is off level
    double speed = 0;                                              // m/s it rolls
    double room = 9;                                               // m of air between whoever stands in the bucket and the nearest thing that is not this truck
    double away = 0;                                               // m the bucket is from the middle of the turntable
    bool digging = false;                                          // the auger's tip is under the ground
    bool rests = false;                                            // the hook block lies on the ground
    bool under = false;                                            // it hangs lower already than what it is chained to
    bool chained = false;                                          // there is a chain on it: what hangs there would be heaved onto the truck
    bool over = false;                                             // it is over the truck itself
};
struct Wish {                                                      // -1 to 1
    double legs = 0, slew = 0, lower = 0, upper = 0, reach = 0, turn = 0, hoist = 0, feed = 0, winch = 0;
    bool fine = false, stow = false, auger = false, spin = false, claws = false;      // pressed just now
};
struct Ask {
    double legs[LEGS] = {}, slew = 0, lower = 0, upper = 0, reach[REACHES] = {}, turn = 0, level = 0, hoist = 0, swing = 0, feed = 0, claws = 0, spin = 0, winch = 0;
    std::string says;                                              // for whoever works it. "": nothing
};

class Boom {
public:
    Ask Step(const Rig& r, const Read& now, const Wish& w, double dt);
    bool Bears() const { return bears == LEGS; }                   // the truck stands on all its legs
    bool Stowed(const Rig& r, const Read& now) const;
    double Turned() const { return turns.at; }                     // degrees from straight back
    bool Hangs() const { return out; }                             // the auger is swung out
    bool Spins() const { return spins; }
    bool Still() const { return still; }
    bool Slow() const { return slow; }
private:
    double Ease(double& has, double wants, double up, double dt);
    void Say(Ask& a, const char* what);
    double slew = 0, lower = 0, upper = 0, reach = 0, hoist = 0, feed = 0, turn = 0, winch = 0;      // what is asked just now, eased
    struct Drive { double at = 0, short_of = 0, asked = 0, backs = 0; int shut = 0, hit = 0; bool known = false; };      // short_of: how far it has stayed behind what was asked; shut: the way it does not go; hit: the way it went when it came up against something
    double Blocked(Drive& d, double at, double eased, double wants, double rate, double most, double dt, bool* hits);
    Drive turns, lifts, longer;
    double stood[8] = {}, waits = 0;                               // while it stows: how everything stood, and for how long it has not moved
    double had_room = 9; int no[5] = {};                           // the ways it does not go for now, so nobody in the bucket is squeezed: turn, lift, upper, length, bucket
    double was[LEGS] = { -1, -1, -1, -1 }, quiet = 0, stand[LEGS] = {};      // how high its corners were when it was set up
    int still_leg[LEGS] = {}, bears = 0;
    bool set = false, stands[LEGS] = {}, out = false, homing = false, spins = false, open = false, slow = false, stowing = false, still = true, fresh = true;
};
}
