// What other mods bring through sdk/power.h: buildings that take power, sources that give it, and clamps on our poles. Each belongs to a mod
// and has a key there; for us it has a number, as our own things have. A save keeps all of them. After loading they wait, with their cables
// on them, until their mod adds them again. No calls into the game: test/guests.cpp tries it.
#pragma once
#include "../base/data.h"
#include "rope.h"
#include <cstdint>
#include <functional>
#include <string>
#include <utility>
#include <vector>

namespace guests {
using rope::V;
constexpr uint32_t FIRST = 0x10000000;                             // tags count from 1, and never get here
constexpr double GAP = 1, BESIDE = .05;                            // m from anything live; from anything else on the pole

enum Kind { BUILDING, LOW, LINE, CLAMP };                          // LOW: a source with plugs. LINE: one that feeds the three wires
struct Thing {
    Kind kind = BUILDING;
    uint32_t id = 0;
    std::string mod, key, title;
    double at[3] = {}, yaw = 0, size[3] = {};                      // the middle of its floor; how wide, high and long
    double ends[3][3] = {}, hand[3] = {};                          // from there, to its left, up and forward: where cables or wires are tied; where its breaker is
    int end_count = 1;
    double kw = 0, amps = 0;
    bool no_card = false;
    uint32_t pole = 0;                                             // of a clamp, and how far up its middle is, how much it takes, on which side
    double up = 0, tall = 0, turn = 0;
    // not saved
    bool here = false;                                             // its mod has added it since the map was opened
    bool told = false, tripped = false;                            // that it has power; its breaker went by itself
    bool Source() const { return kind == LOW || kind == LINE; }
    V Point(const double p[3]) const;                              // on the map
    V End(int i) const { return Point(ends[i < 0 ? 0 : i >= end_count ? end_count - 1 : i]); }
    V Hand() const { return Point(hand); }
};
struct Part { double from = 0, to = 0; std::string what; bool live = false; };      // of a pole, in m from its foot
struct Body { double low = 0, high = 0; std::vector<Part> parts; };      // of a pole: between these others may hang something, and what is there already
struct Spot { V at, out; };
Spot Face(const V& foot, const V& up, const V& front, double high, double turn, double radius);      // on the pole's surface
double Apart(const V& p, const std::vector<V>& line);              // from a point to a line that hangs somewhere

class Book {
public:
    void Open(const base::Data& d);                                // a map was opened: all that was there waits now
    void Save(base::Data* d, const std::function<bool(uint32_t)>& tied) const;      // tied: a cable or a wire is on it
    bool Kept(const Thing& t, const std::function<bool(uint32_t)>& tied) const { return t.here || t.kind == CLAMP || tied(t.id); }      // else nobody misses it

    // Adds one, or puts it in the place of the one with the same mod and key. Its number, or 0 and why not. fresh: it was not known
    uint32_t Put(Thing t, std::string* why, bool* fresh = nullptr);
    bool Remove(uint32_t id);
    bool SetKw(uint32_t id, double kw, std::string* why);
    const std::vector<Thing>& All() const { return all; }
    const Thing* Of(uint32_t id) const;
    Thing* Of(uint32_t id) { return const_cast<Thing*>(std::as_const(*this).Of(id)); }
    const Thing* Named(const std::string& mod, const std::string& key) const;

    // Whether something so tall can hang so far up. "": it can. waiting: clamps whose mod has not come back yet keep their place
    std::string Room(uint32_t pole, double up, double tall, uint32_t besides, const Body& body, bool waiting) const;
    void Clear(const Thing& clamp);                                // it has the place now: those that waited there lose theirs
    const Thing* Through(const std::vector<V>& line) const;        // the building or source it would run through
private:
    std::vector<Thing> all;
    uint32_t next = FIRST;
};
}
