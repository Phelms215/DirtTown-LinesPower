// The trucks with a boom: who moves it, the hole its auger digs, its winch and its hook
#pragma once
#include <map>
#include "line/auger.h"
#include "line/boom.h"
#include <cstdint>
#include <vector>

namespace trucks {
struct Truck {
    uintptr_t m = 0;
    uint32_t id = 0;
    const boom::Rig* rig = nullptr;
    const char* figures = "";                                      // its name in figures.toml
    double at[3] = {};
    boom::Boom boom;
    boom::Read read;
    boom::Ask ask;
    auger::Hole hole;
    bool sat = false, fresh = true;                                // the player sits in it; it was only just found
    double top = 0;                                                // of the ground where it went in
    bool lifts = false;                                            // its boom or its hook is just being raised
    bool line = false;                                             // a line of ours is on its winch
    double draw = 0;                                               // the winch lever then: 1 draws in, -1 lets out
    bool dug = false;                                              // there is a hole of its own
    double told = 0, stopped = 0;                                  // m that were told already; seconds the auger has met something hard
    double was_speed = 0;
    boom::Wish asked; bool asked_fills = false; unsigned asked_at = 0;      // what a hired worker at its levers wants, see crew.cpp
};
struct Dug { auger::Hole hole; double top = 0; };                 // the hole a truck drilled last
void Open(const std::map<uint32_t, Dug>& was);                     // by the truck's number
std::map<uint32_t, Dug> Holes();
bool Traces();                                                     // the setting that writes into the log is on
void Tick();
void Draw();
std::vector<Truck>& All();
void Ask(uint32_t id, const boom::Wish& w, bool fills);            // for a worker, each tick. The player goes first
bool Theirs(const Truck& t);                                       // the player sits in it, or has a hand on its levers
}
