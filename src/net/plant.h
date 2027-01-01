// The power hookup of a factory: three heavy parts that a crane sets on their places, and which of those on a map belong together. Only
// together they do anything. No calls into the game: test/mounts.cpp tries it
#pragma once
#include "rope.h"
#include <cstdint>
#include <string>
#include <vector>

namespace plant {
using rope::V;
enum Part { SWITCHGEAR, TRANSFORMER, FRAME, PARTS };
struct Piece { const char *item, *title, *said; double z, kg; };   // z: m before the middle of the whole
inline constexpr Piece PIECES[PARTS] = {                           // tools/plant.py makes them
    { "lp_plant_switchgear", "Factory switchgear", "The factory's switchgear", -1.15, 2400 },
    { "lp_plant_transformer", "Factory transformer", "The factory's transformer", 1.05, 2800 },
    { "lp_plant_frame", "Factory line frame", "The factory's line frame", 1.5, 1200 },
};
inline int Of(const std::string& item) { for (int i = 0; i < PARTS; i++) if (item == PIECES[i].item) return i; return -1; }      // -1: none of them
constexpr double WITHIN = .4, TURNED = .15;                        // m and radians one may be off its place
struct Stood { uint32_t id = 0; Part part = SWITCHGEAR; V at{}; double yaw = 0; };      // one that stands upright on the ground
struct Set { uint32_t id[PARTS] = {}; V at{}; double yaw = 0; bool Whole() const { return id[0] && id[1] && id[2]; } };      // 0: that one is not there
std::vector<Set> Together(const std::vector<Stood>& all);          // each part is in one of them, also one that stands alone
V Place(const Set& s, Part p);                                     // where that part goes
std::string Missing(const Set& s);                                 // "": nothing
}
