// Who has power. A thing has it or it has not: a line is live when it is joined to a grid supply that is switched on, a transformer gives
// power from a live line when its fuse is shut, a generator when it runs, and a building has it when a cable comes from one of those and its
// main breaker is on. A substation's transformer makes the street's line live from the high one. The caller says what there is and what is switched on. No calls into the game: test/grid.cpp tries it.
#pragma once
#include "../base/data.h"
#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace grid {
inline constexpr const char* NO_CABLE = "It has no cable yet";
class Lines {                                                      // which places hang together by the wires between them
public:
    void Add(uint32_t place) { up.try_emplace(place, place); }
    void Join(uint32_t a, uint32_t b);                             // nothing, when one of them is not there
    uint32_t Of(uint32_t place);                                   // the same number for all of one line. 0: there is no such place
private:
    std::map<uint32_t, uint32_t> up;
};

struct Wire { uint32_t a = 0, b = 0; bool operator==(const Wire&) const = default; };      // tied at both ends. One that came down is no line any more
struct Pot { uint32_t id = 0, pole = 0; bool on = false, dead = false; bool operator==(const Pot&) const = default; };      // a transformer. pole 0: its lead is on no wire. on: its fuse is shut. dead: burned out, and then it is never on
struct Cable { uint32_t from = 0, to = 0; bool operator==(const Cable&) const = default; };      // from a transformer or a generator to a building
struct User { uint32_t id = 0; bool on = true; bool operator==(const User&) const = default; };      // a building, and its main breaker
struct Source {
    uint32_t id = 0;
    bool line = false, on = false;                                 // line: it feeds the three wires. Else it is a generator with plugs
    std::string title = "The generator";                           // for Why
    bool operator==(const Source&) const = default;
};
struct Link {                                                      // a breaker, a disconnect switch, a bus: its two sides are one line while it is shut
    uint32_t a = 0, b = 0;
    bool on = true;
    std::string title;                                             // for Why
    bool operator==(const Link&) const = default;
};
struct Step { uint32_t id = 0, high = 0, low = 0; bool operator==(const Step&) const = default; };      // a substation transformer: the line on low is live when that on high is
struct Map {
    std::vector<uint32_t> poles;
    std::vector<Wire> wires;
    std::vector<Pot> pots;
    std::vector<Cable> cables;
    std::vector<User> users;
    std::vector<Source> sources;
    std::vector<Link> links;
    std::vector<Step> steps;
    bool operator==(const Map&) const = default;
};

class Grid {
public:
    void Set(Map m);                                               // worked out again only when something is different
    bool Live(uint32_t id) const { return live.count(id) != 0; }   // a pole's or a supply's wires, a transformer's cable side, a generator's plugs, a building's cable
    bool Has(uint32_t building) const;                             // it has power, behind its main breaker
    std::string Why(uint32_t id);                                  // of a building, a transformer or a substation transformer that has none: what is missing, for its card. "": nothing is
private:
    std::string Dead(uint32_t line, std::set<uint32_t>* seen);     // why that line is not live. "": nothing it hangs together with could feed it
    std::string Dead(const Step& s, std::set<uint32_t>* seen);
    Map map;
    Lines lines;
    std::set<uint32_t> live, fed;                                  // fed: lines
};

// What was switched by hand, or by another mod. Whatever is not in here is as it usually is: a building's main breaker on, all else off
class Switches {
public:
    using Usual = std::function<std::optional<bool>(uint32_t)>;    // how that one comes. None: it has no switch, or is not there any more
    bool On(uint32_t id, bool usual) const { const auto i = set.find(id); return i == set.end() ? usual : i->second; }
    void Put(uint32_t id, bool on) { set[id] = on; }
    void Drop(uint32_t id) { set.erase(id); }
    void Open(const base::Data& d);                                // older saves say more in there, of blown fuses and heat. That is left alone
    void Save(base::Data* d, const Usual& usual) const;            // only those that are not as usual
private:
    std::map<uint32_t, bool> set;
};
}
