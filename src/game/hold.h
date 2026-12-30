// Holding a body of a machine where it is, and letting it go again with all it had. A pole that stands firm is held.
#pragma once
#include <cstdint>
namespace game {
// at: about where the body's middle is; kg and damp: what its item's file says, so that no other is taken for it. false: not found
bool Hold(uintptr_t site, uintptr_t machine, const double at[3], float kg, float damp);
bool Held(uintptr_t machine);
void LetGo(uintptr_t machine);
void KeepHeld(uintptr_t site);                                     // each tick: a new machine gets its weight in its first step
// The player on foot, whose chest is at me, is shifted by that much. speed: what they move at then, null: as before. false: not found
bool MovePlayer(uintptr_t site, const double me[3], const double by[3], const double* speed);
int NearBodies(uintptr_t site, const double at[3], double within, char* out, int n);
void ForgetHeld();                                                 // the map was closed
}
