// The power on the map: supplies, generators, fuses and main breakers, and which buildings have light. Who has it is worked out in
// net/grid.h; here is what the player sees and switches
#pragma once
#include "base/data.h"
#include <cstdint>
#include <string>

namespace mains {
void Open(const base::Data& d);                                    // what a save says of the switches
void Save(base::Data* d);
void Tick();
void Draw();
bool Empty(bool pressed, bool held);                               // breakers, panels, and a supply's wires, with empty hands. True: it has shown its card

bool Live(uint32_t id);                                            // a pole's wires, a transformer's cable side, a building's cable
bool Has(uint32_t building);                                       // it has power, behind its main breaker
std::string Why(uint32_t id);                                      // a building or a transformer has none: what is missing
bool On(uint32_t id);                                              // its switch: a breaker, a fuse, the generator itself
void Switch(uint32_t id, bool on);
void Ruin(uint32_t id);                                            // a transformer that is burned out, for good: its fuse does not stay shut any more
bool Ruined(uint32_t id);
struct Counts { int poles = 0, transformers = 0, powered = 0; double line_m = 0; };
const Counts& Now();
struct Own { const char* title = ""; bool source = false, line = false; };
bool Ours(const std::string& item, Own* out);                      // what this item of ours is. false: neither a building nor a source
void Goes(uint32_t id);                                            // a building or source of another mod, for good
}
