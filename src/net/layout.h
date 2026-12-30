// A line as it is planned: where poles, wires and transformers go, what is wrong with a plan, and which of its pieces stand on the map
// by now. src/plan.cpp hands it to Planner. No calls into the game: test/plan.cpp tries it.
#pragma once
#include "../base/figures.h"
#include "grid.h"
#include "rope.h"
#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace layout {
using rope::V;
constexpr double SPAN = 80, SHORT = 5, SLACK = 1.006;              // m from pole to pole at most and at least; how much more wire than that hangs there
constexpr double LEADS = 25;                                       // m of wire a grid supply comes with, to the pole beside it
constexpr double STEP = 50;                                        // m between the poles of a row that is drawn in one go
constexpr double REEL = 60, TIGHT = 1.003;                         // m of service cable on a reel; how much longer than straight it hangs
constexpr double WIRE_LOW = 5.5, LEADS_LOW = 2.3, CABLE_LOW = 3.5; // m over the ground: a truck with its boom down passes; nobody walks into it; a car passes
constexpr double VOLTS_LOW = 228;                                  // of 240
constexpr double APART = 3;                                        // m: closer to another pole there is no room for one
constexpr int PLUGS = 3;                                           // of a generator
constexpr unsigned COLOR = 0xC77700;

enum Kind { POLE, SUPPLY, TRANSFORMER, GENERATOR, HOUSE, WORKSHOP, LINE, CABLE, KINDS };
enum State { PLANNED, BUILT, DAMAGED };                            // numbered as Planner has them
inline bool Carries(Kind k) { return k == POLE || k == SUPPLY; }   // the three wires
inline bool Gives(Kind k) { return k == TRANSFORMER || k == GENERATOR; }      // 240 V
inline bool Uses(Kind k) { return k == HOUSE || k == WORKSHOP; }

// ---- where things are tied, in a frame that stands on the ground: +x left, +y up, +z ahead
using At = const base::Point& (*)(const char* what, const char* name);
struct Sizes { V pin[3], post[3], hung, low, plug[PLUGS], mast[2]; bool whole = false; };      // hung: a transformer, from its pole. low: its cable, from there. whole: figures.toml had all of it
Sizes Measure(At at);

struct Thing {
    uint32_t id = 0;
    Kind kind = POLE;
    State state = PLANNED;
    V at{};                                                        // the middle of its foot. A pole's is on the ground, a transformer's up on its pole
    double yaw = 0;                                                // a pole's is where its crossarm looks: along the line
    V tie[3] = {};                                                 // the three wires, the plugs, or only the first: the cable
    V drawn{};                                                     // where the plan has it. What was built may stand a little beside that
    int wire = -1;                                                 // of a transformer that hangs: which one it takes from
};
struct Run {                                                       // a line or a cable
    uint32_t id = 0;
    Kind kind = LINE;
    State state = PLANNED;
    uint32_t a = 0, b = 0;
    double metres = 0;                                             // of one that hangs already. 0: what it will take
};
struct Guest {                                                     // of another mod, and joined to a piece that is built. Planner has no piece for it
    uint32_t on = 0;                                               // a pole: this feeds its line. A transformer or a generator: this takes from it
    double kw = 0, amps = 0, metres = 0;                           // what it gives or takes; its breaker; the wire or cable to it
};
struct Plan {
    std::vector<Thing> things;
    std::vector<Run> runs;
    std::vector<Guest> guests;
    const Thing* Of(uint32_t id) const;
};
V Out(const Thing& t, const V& local);                             // that point of it, in the world
void Stand(const Sizes& s, Thing* t);                              // fills tie from where it stands
V Middle(const Thing& t);                                          // of its three wires
const Thing* Holds(const Plan& p, const Thing& transformer);       // the pole it hangs on, or null
const Thing* On(const Plan& p, const Thing& pole);                 // the transformer that hangs there, or null
const Thing* Pole(const Plan& p, double x, double z, double within);      // the nearest

// ---- wires
struct Hung { double metres = 0, sag = 0, low = 1e9; };            // low: m over the ground where it is lowest. 1e9: it lies, or there is no ground
int Strands(const Thing& a, const Thing& b);                       // 3 of a line, 1 of a cable
std::vector<V> Strand(const Thing& a, const Thing& b, double metres, int n, int parts, const rope::Ground& g);      // how it runs from a to b. metres 0: what it will take
Hung Look(const Thing& a, const Thing& b, double metres, const rope::Ground& g);
double Metres(const Thing& a, const Thing& b);                     // what it will take
double Apart(const Thing& a, const Thing& b);                      // m, as the span is counted
std::string May(const Plan& p, Kind kind, const Thing* from, const Thing& to);      // "": it may go there. Else why not

// Which way a pole has to be turned, + to the left, for its crossarm to be square to its line. At a corner it halves the angle. false: no line goes to it
bool Askew(const Plan& p, const Thing& pole, double* off);
struct Need { const char* item; double amount; };                  // by the ids of our shop
std::vector<Need> Needs(const Plan& p, Kind kind, const Run* run);

// ---- what is wrong. The power is worked out by the same grid the map runs on, with everything built and switched on. A line that has no
// supply yet counts as if it had one, so its transformers are looked at too
struct Load { double kw = 0, use = 0, volts = 0; bool fed = false; };      // at the busiest hour. use: 1 is all it is made for. fed: a supply or a generator is joined to it
using Loads = std::map<uint32_t, Load>;                            // of transformers, sources and buildings
Loads Work(const Plan& p);
struct Warning { uint32_t id; std::string text; };
std::vector<Warning> Check(const Plan& p, const Loads& loads, const rope::Ground& g);

// ---- what stands on the map by now. Each piece of the plan that is there bears its mark: the number of the thing, and where that stood
struct Real { uint32_t tag = 0; Kind kind = POLE; V at{}; double yaw = 0; bool trailer = false; };      // only what stands as it should. trailer: it may drive off again
struct Strung { Kind kind = LINE; uint32_t a = 0, b = 0; };        // by their tags. Only what is tied at both ends
struct Mark { uint32_t tag = 0; double x = 0, z = 0; bool found = false, trailer = false; };      // found: nobody planned it, it is on the plan because it is on the map
std::string Write(const Mark& m);
Mark Read(const std::string& note);                                // tag 0: there is none
struct Piece { uint32_t id = 0; Kind kind = POLE; State state = PLANNED; V at{}; double yaw = 0; uint32_t ends[2] = {}; std::string note; };
struct Step { enum Do { TURN, NOTE, ADD, REMOVE, MOVE } what; Piece piece; };      // TURN: to its state. NOTE: its note is this. ADD, MOVE: here and like this
// What has to be done to the plan. Do it and ask again: a line can only be added once its two ends are there. add: things nobody planned come on it too
std::vector<Step> Match(const std::vector<Real>& things, const std::vector<Strung>& runs, const std::vector<Piece>& pieces, bool add);
}
