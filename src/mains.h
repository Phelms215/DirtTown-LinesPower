// The power on the map: supplies and generators, breakers and fuses, which buildings have light, and what a wire on the ground does. The sums are
// in net/grid.h; here is what the player sees and switches
#pragma once
#include "net/grid.h"
#include <cstdint>
#include <map>
#include <string>

namespace mains {
void Open(const std::map<uint32_t, grid::Switch>& was);
const std::map<uint32_t, grid::Switch>& Keep();
void Tick();
void Draw();
bool Empty(bool pressed, bool held);                               // breakers, panels, plugs, with empty hands

bool Live(uint32_t id);                                            // a pole's wires, a transformer's cable side, a building's cable
const grid::Switch& Of(uint32_t id);
void Flip(uint32_t id);
void Renew(uint32_t id);
double Use(uint32_t id);                                           // of a transformer, 0 to 1
double Volts(uint32_t id);
double Kw(uint32_t id);
struct Counts { int poles = 0, transformers = 0, powered = 0; double line_m = 0, kw = 0; };
const Counts& Now();
// Buildings and sources of other mods, through the SDK
struct Guest { uint32_t id = 0; std::string key, title; double at[3] = {}, kw = 0; bool gives = false; };
}
