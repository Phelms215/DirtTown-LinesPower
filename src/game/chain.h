// The game's own tow chains: is one on a hook, how hard does it pull there, and taking it off
#pragma once
#include <cstdint>
namespace game {
struct Chain { uint32_t id = 0; double pull = 0; };                // N, at the end that is there
bool ChainAt(uintptr_t site, const double at[3], double within, Chain* c);      // the nearest that has an end there
bool ChainOff(uintptr_t site, uint32_t id);                        // put away, as the player's own key does it
}
