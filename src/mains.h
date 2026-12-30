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
double LineVolts(uint32_t id);                                     // at a pole, or a source that feeds the line
double WireAmps(uint32_t wire);
double CableAmps(uint32_t cable);
bool Runs(uint32_t building);                                      // it has power behind its main breaker
std::string Why(uint32_t building);                                // it has none: what is missing
struct Counts { int poles = 0, transformers = 0, powered = 0; double line_m = 0, kw = 0; };
const Counts& Now();
struct Own { const char* title = ""; double kw = 0; bool source = false, line = false; };
bool Ours(const std::string& item, Own* out);                      // what this item of ours takes or gives. false: neither
// Buildings and sources of other mods. What they are is in api::Guests()
void Comes(uint32_t id, bool on);                                  // a new one, its breaker like that
void Goes(uint32_t id);
const char* Switch(uint32_t id, bool on);                          // null, or why not
}
