// The lights on the map: the trailer's mast and lamps, the road lights, and the flood lights, wall lanterns, post lamps and path lights that
// one carries to their place. What each shines like and what it is plugged in to is in net/lamps.h; here the player sees and switches them
#pragma once
#include "base/data.h"
#include "goods.h"
#include "net/lamps.h"
#include <vector>

namespace lamps {
void Open(const base::Data& d);
void Save(base::Data* d);
void Tick();
void Draw();
bool Held(const goods::Thing& t, HandHeld* h);                     // one of those one carries, in the hands
bool Empty(bool pressed, bool other, bool smooth);                 // switches, the mast, and taking one away again. other: the smooth key was pressed, smooth: it is held. True: it has shown its card

std::vector<uint32_t> Roads();                                     // the road lights on the map
std::vector<Pair> Cables();                                        // the service cables that end at one
struct Lit { uint32_t id = 0; Kind kind = FLOOD; Beam beam; };
std::vector<Lit> Shining();                                        // one for each head that is on
}
