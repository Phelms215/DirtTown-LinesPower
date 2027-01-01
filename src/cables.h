// Service cable: 60 m on a reel one carries, from a transformer on its pole, or from a generator's plug, to the mast of a building. It may be
// begun at either end. In the air from a pole it hangs; from a generator it lies the way one walked
#pragma once
#include "goods.h"
#include "wires.h"
#include <cstdint>
#include <vector>

namespace cables {
constexpr int METRES = 60;                                         // on one reel
struct End { uint32_t id = 0; int plug = 0; };                     // of a transformer, a generator (its plug, 1 to 3), a building or a road light (0 to 2)
struct Cable {
    uint32_t id = 0;
    End end[2];                                                    // the first is where it was begun. The second has no number while the reel is still being walked
    rope::Line line;
    double metres = 0;
    std::vector<rope::V> shape;
    bool Up() const { return end[1].id != 0; }
};
void Open(std::vector<Cable> was, uint32_t next);                  // next: see tags.h
uint32_t Next();
const std::vector<Cable>& All();
bool Building(const Cable& c, uint32_t* from, uint32_t* to);       // from what gives power to what uses it. false: it is not connected
bool Add(uint32_t gives, uint32_t building);                       // connects the two, as if somebody had. false: not yet
void Tick();
void Draw();
bool Held(const goods::Thing& t, HandHeld* h);
bool Empty(bool held);                                             // taking one off again
}
