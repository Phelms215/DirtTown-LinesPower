// The lights: what each shines from, which way, how far and how wide, where one hangs on a wall, what it is plugged in to, a row of street
// lights on one feed, and a save of those that are no machines. src/lamps.cpp lets the player do it. No calls into the game: test/lamps.cpp tries it
#pragma once
#include "../base/rest.h"
#include "grid.h"
#include "mounts.h"
#include "rope.h"
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace lamps {
using rope::V;
constexpr uint32_t FIRST = 0x04000000, LAST = 0x07FFFFFF;          // tags count from 1, the power hookups from 0x08000000
constexpr double ROAD_KG = 980;                                    // as tools/lights.py has it
constexpr int HEADS = 4, CABLES = 3;                               // heads on one light at most; service cables on one road light

enum Kind { TRAILER, ROAD, FLOOD, LANTERN, POST, PATH, KINDS };  // the first two are machines of the game. The others are carried, in the order of goods::Kind
// One head, in the light's own frame: x to its left, y up, z ahead. The two machines: as their model stands, the trailer's with its mast down.
// to has a length of 1. The game has no night yet: once it has, these are all it takes to make them light things up
struct Shine { double at[3], to[3]; };
struct Sort {
    Kind kind;
    const char *name, *title, *said;                               // name: in a save and for other mods, so it never changes. said: within a sentence, at its start
    int heads;
    Shine head[HEADS];
    double reach, wide;                                            // m it lights; degrees from one side of its light to the other
    double cord, chain;                                            // m it may stand from what it is plugged in to, and from another of its kind that has power. 0: not at all
};
const Sort& What(Kind k);
bool Named(const std::string& name, Kind* k);
inline bool Carried(Kind k) { return k >= FLOOD; }
struct Beam { V at{}, to{}; };
bool Good(Beam* b, double reach, double wide);                     // what another mod says of a lamp of its own makes sense. Its way has a length of 1 after that
Beam From(const Sort& s, int head, const V& foot, double yaw);     // of one that stands upright there

// ---- those that are carried to their place
struct Lamp { uint32_t id = 0; Kind kind = FLOOD; V at{}; double yaw = 0; bool on = true; };      // at: its foot, or its middle on the face of a wall
V Out(const Lamp& l, double x, double y, double z);                // a point of it, on the map
class Book {
public:
    void Open(const base::Data& d);
    void Save(base::Data* d) const;
    Lamp* Of(uint32_t id);
    const std::vector<Lamp>& All() const { return all; }
    Lamp& Add(Kind k, const V& at, double yaw);
    void Remove(uint32_t id);
private:
    std::vector<Lamp> all;
    uint32_t next = FIRST;
};
constexpr double WALL_HALF[2] = { .11, .19 };                      // of a wall lantern: across and up
// Where on a wall one looks from there. false: not at this wall, and then why is "", or it does not go there
bool OnWall(const mounts::Wall& w, const V& eye, const V& way, double reach, V* at, double* yaw, std::string* why);

// ---- power: yes or no
struct Feeder { uint32_t id = 0; V at{}; bool live = false; std::string title, why; };      // what gives it to a plug. why: when it is not live
struct Fed { int by = -1; uint32_t over = 0; bool live = false; std::string why; };      // by: which feeder. over: the light of its kind it hangs on. why: when it is not live
std::vector<uint32_t> Bunch(const std::vector<Lamp>& all, uint32_t id);      // path lights of one path have one switch: all it hangs together with. Of the others: itself
std::vector<Fed> Plug(const std::vector<Lamp>& all, const std::vector<Feeder>& feeders);      // each goes to the nearest that gives power, else to the nearest

// ---- road lights, which hand the power on from one to the next
using Pair = std::pair<uint32_t, uint32_t>;                        // the two ends of a service cable
std::vector<uint32_t> Row(uint32_t light, const std::vector<uint32_t>& lights, const std::vector<Pair>& cables);      // all that hang together with this one, itself included
std::vector<grid::Cable> Through(const std::vector<uint32_t>& lights, const std::vector<Pair>& cables);      // as if whatever feeds one of a row had a cable to each of them

// ---- the trailer's mast: two sections, the lower one first
constexpr double STROKE = 1.75;                                    // m each
struct Masts {                                                     // which of them are to be up
    void Open(const base::Data& d);
    void Save(base::Data* d, const std::vector<uint32_t>& there) const;      // there: the light trailers that are still on the map
    bool Up(uint32_t id) const;
    void Set(uint32_t id, bool up);
private:
    std::vector<uint32_t> up;
};
void Cranks(bool up, double low, double high, float ask[2]);       // how far they are out, and what to ask of their two rams, -1 to 1. 0: it is there
}
