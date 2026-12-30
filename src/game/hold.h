// Holding a body of a machine where it is, and letting it go again with all it had. A pole that stands firm is held.
#pragma once
#include <cstdint>
namespace game {
// at: about where the body's middle is; kg and damp: what its item's file says, so that no other is taken for it. false: not found
bool Hold(uintptr_t site, uintptr_t machine, const double at[3], float kg, float damp);
bool Held(uintptr_t machine);
void LetGo(uintptr_t machine);
void KeepHeld(uintptr_t site);                                     // each tick: a new machine gets its weight in its first step
// The player on foot stands there then, turned that way. What they carry falls down where they were. false: not on foot
bool SetPlayer(uintptr_t site, const double feet[3], float yaw);
int NearBodies(uintptr_t site, const double at[3], double within, char* out, int n);
void ForgetHeld();                                                 // the map was closed
}
