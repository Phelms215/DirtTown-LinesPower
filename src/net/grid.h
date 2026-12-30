// What stands on the map and hangs on its poles, as one net of power: who has it, what trips, what burns out. The caller says what there
// is each time that changes; what is switched on, blown or burnt stays with each thing by its number. No calls into the game:
// test/grid.cpp tries it.
#pragma once
#include "power.h"
#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace grid {
constexpr double KV = 12.47, HOUSE_KV = .24;                       // between two wires of a line; across a house's two hot legs
constexpr double SUPPLY_KVA = 500, SUPPLY_AMPS = 25, POT_KVA = 25, FUSE_AMPS = 6, GENERATOR_KVA = 60, LINE_AMPS = 400, CABLE_AMPS = 250;

struct Takes { double kw, amps; const char* curve; };              // at most; of its main breaker; how that goes over the day
constexpr Takes HOUSE_TAKES{ 8, 100, "house" }, WORKSHOP_TAKES{ 18, 200, "shop" };

struct Wire { uint32_t id = 0, a = 0, b = 0; double metres = 0; bool up = true; std::string soil; double wet = 0; };      // not up: it is tied at a only, and lies on that soil
struct Pot { uint32_t id = 0, pole = 0; int wire = 0; };           // a transformer whose lead is clamped to that one of the pole's three wires. pole 0: to none yet
struct Cable { uint32_t id = 0, from = 0, to = 0; double metres = 0; };      // from a transformer or a generator to a building
struct User { uint32_t id = 0; double kw = 0; std::string curve; double amps = 0; };      // amps: of its main breaker. 0: it bears whatever the building wants
struct Source {
    uint32_t id = 0;
    double kva = 0;                                                // what it can give now. 0: it stands still
    bool line = false;                                             // it feeds the three wires. Else it is a generator with plugs
    std::string title = "The generator";                           // for Why
};
struct Map {
    std::vector<uint32_t> poles;
    std::vector<Wire> wires;
    std::vector<Pot> pots;
    std::vector<Cable> cables;
    std::vector<User> users;
    std::vector<Source> sources;
};
struct Switch { bool on = false, blown = false, burnt = false; double heat = 0; };      // of a source, a transformer's fuse, a building's main breaker

struct News { std::string kind; uint32_t id = 0; double amps = 0; };      // trip, fuse, hot, burnt, on, dark, dim

class Grid {
public:
    void Set(const Map& m);                                        // builds the net anew
    std::vector<News> Step(double dt, double hour);
    void Wants(uint32_t user, double kw);                          // a building uses more or less from now on, or a source can give more or less. The net stays
    void Gives(uint32_t source, double kva);
    const char* Flip(uint32_t id);                                 // its switch. Null, or why not
    void Renew(uint32_t id);                                       // a new fuse: it is in, and open
    void New(uint32_t id) { switches.erase(id); }                  // another thing has that number's place
    const Switch& Of(uint32_t id) const;                           // all off for one that is not known yet
    bool On(uint32_t id) const { return Of(id).on; }

    bool Live(uint32_t id) const;                                  // a pole, a source's own end, a transformer's cable side, a building's cable
    double Volts(uint32_t id) const;                               // for lights and plugs: about 240
    double LineVolts(uint32_t id) const;                           // between two wires, at a pole or at a source that feeds the line
    bool Runs(uint32_t user) const;                                // it has power behind its main breaker, whether it uses any or not
    double WireAmps(uint32_t wire) const;                          // of its three, the one that bears the most
    double CableAmps(uint32_t cable) const;
    double Kw(uint32_t id) const;                                  // what a building draws now, or a source gives
    double Use(uint32_t id) const;                                 // of a transformer: the share of what it is made for
    double Underfoot(uint32_t wire, double metres) const;          // V between the feet, so far from where it lies. Over 50 is dangerous
    std::string Why(uint32_t user);                                // it is dark: what is missing, for the card at its meter
    std::map<uint32_t, Switch> switches;                           // what a save keeps
private:
    const net::Part* Part(char kind, uint32_t id) const;
    double Amps(char kind, uint32_t id) const;
    bool LiveBus(const std::string& name) const;
    Map map;
    std::unique_ptr<net::Power> net;
};
}
