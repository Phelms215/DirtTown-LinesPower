// Setting a machine of ours down exactly so: upright in the ground, or at its bracket
#pragma once
#include "game/hold.h"
#include <cstdint>

namespace setdown {
struct Place { double at[3], axis[3][3]; };                        // of its model's origin; where its left, its top and its front point
// from: how its body lies now. to: how it has to lie for that. mass: its middle, in the model. false: it is asleep, or not there yet
bool Goal(uintptr_t m, const double mass[3], float kg, float damp, const Place& at, game::Lying* from, game::Lying* to);
bool Put(uintptr_t m, const double mass[3], float kg, float damp, const Place& at);      // there at once, and held
}
