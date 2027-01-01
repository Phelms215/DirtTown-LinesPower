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
constexpr double HIGH_SPAN = 120, HIGH_SHORT = 15, HIGH_LOW = 7;     // the same from tower to tower, and m over the ground
constexpr double HIGH_LEADS = 40;                                  // m from a tower to a piece of a substation, or from one of those to the next. They bring that wire
constexpr double LAMP_STEP = 30, LAMP_APART = 1.5;                 // m between the road lights of such a row; closer to another there is no room for one
constexpr double STEP = 50;                                        // m between the poles of a row that is drawn in one go
constexpr double REEL = 60, TIGHT = 1.003;                         // m of service cable on a reel; how much longer than straight it hangs
constexpr double WIRE_LOW = 5.5, LEADS_LOW = 2.3, CABLE_LOW = 3.5; // m over the ground: a truck with its boom down passes; nobody walks into it; a car passes
constexpr double APART = 3;                                        // m: closer to another pole there is no room for one
constexpr int PLUGS = 3;                                           // of a generator
constexpr int LAMP_CABLES = 3;                                     // to one road light
constexpr unsigned COLOR = 0xC77700;

enum Kind { POLE, SUPPLY, TRANSFORMER, GENERATOR, HOUSE, WORKSHOP, LINE, CABLE, TOWER, SOURCE, OPENER, BREAKER, STEPDOWN, FRAME, BUS, CONTROL, HIGHLINE,
    HOOKUP_HOUSE, HOOKUP_SHOP, HOOKUP_WAREHOUSE, PLANT, LAMP, KINDS };      // on a building that is planned: hookups.h. PLANT: the factory's, which has its own transformer. LAMP: a road light
enum State { PLANNED, BUILT, DAMAGED };                            // numbered as Planner has them
inline bool Carries(Kind k) { return k == POLE || k == SUPPLY || k == PLANT; }   // the three wires of the street
inline bool High(Kind k) { return k >= TOWER && k <= BUS; }        // the three wires of the towers. A substation transformer carries both
inline bool Two(Kind k) { return k == OPENER || k == BREAKER || k == STEPDOWN || k == BUS; }      // it has a side for what comes in and one for what goes out
inline bool Joins(Kind k) { return k == LINE || k == CABLE || k == HIGHLINE; }
inline bool Hooks(Kind k) { return k >= HOOKUP_HOUSE && k <= HOOKUP_WAREHOUSE; }
inline bool Gives(Kind k) { return k == TRANSFORMER || k == GENERATOR; }      // power, to a cable
inline bool Uses(Kind k) { return k == HOUSE || k == WORKSHOP || k == LAMP || Hooks(k); }      // power, from a cable

// ---- where things are tied, in a frame that stands on the ground: +x left, +y up, +z ahead
using At = const base::Point& (*)(const char* what, const char* name);
struct Sizes { V pin[3], post[3], hung, low, plug[PLUGS], mast[2], arm[3], side[CONTROL - SOURCE][2][3], lamp; double tall = 0; bool whole = false; };      // hung: a transformer, from its pole. low: its cable, from there. arm: a tower's wires, tall: its head. side: of a substation's pieces. lamp: a road light's cables. whole: figures.toml had all of it
Sizes Measure(At at);

struct Thing {
    uint32_t id = 0;
    Kind kind = POLE;
    State state = PLANNED;
    V at{};                                                        // the middle of its foot. A pole's is on the ground, a transformer's up on its pole
    double yaw = 0;                                                // a pole's is where its crossarm looks: along the line
    V back[3] = {};                                                // the three on its other side, when it has two
    V tie[3] = {};                                                 // the three wires, the plugs, or only the first: the cable
    double mast = 0;                                               // of a hookup on a wall: how high its pipe goes, m over its foot. 0: as usual
    V drawn{};                                                     // where the plan has it. What was built may stand a little beside that
};
struct Run {                                                       // a line or a cable
    uint32_t id = 0;
    Kind kind = LINE;
    State state = PLANNED;
    uint32_t a = 0, b = 0;
    double metres = 0;                                             // of one that hangs already. 0: what it will take
};
struct Plan {
    std::vector<Thing> things;
    std::vector<Run> runs;
    std::vector<uint32_t> guests;                                  // built pieces that something of another mod is joined to, once for each. A pole: it feeds the line. A transformer or a generator: it takes from there
    const Thing* Of(uint32_t id) const;
};
V Out(const Thing& t, const V& local);                             // that point of it, in the world
void Stand(const Sizes& s, Thing* t);                              // fills tie from where it stands
const V* Tie(const Thing& t, const Thing& to);                      // those of its ties that a line to that one goes to
V Middle(const Thing& t, const Thing& to);                         // of those three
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

// ---- what is wrong
uint32_t Meter(const Thing& t);                                    // its number in there
grid::Grid Net(const Plan& p);                                     // who has power once all of it is built and switched on, by the same rules as on the map
struct Warning { uint32_t id; std::string text; };
std::vector<Warning> Check(const Plan& p, const rope::Ground& g);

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
