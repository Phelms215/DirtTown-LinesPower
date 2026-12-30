// What a crane lifts, in the hands of somebody beside it. They chain it to the hook, steady it while it hangs, and take the chain off again: poles, big reels, transformers, supplies, generators, bundles
#pragma once
#include "game/hold.h"
#include <cstdint>
#include <vector>
namespace loads {
// The game forgets its chains over a save, and what hangs on them falls down. What hangs on our cranes is hung up again
struct Slung { uint32_t truck = 0, load = 0; int eye = 0; double length = 0; game::Lying lies; };
void Hang(const std::vector<Slung>& was);                          // the map opened
std::vector<Slung> Keep();
void Tick();
void Draw();
void Guide(uintptr_t m, const double to[3], double along);           // one that hangs just over its place, each tick: see steady::Guide
double Pull(uint32_t chain);                                       // N, of a chain on one of our hooks
void Open();
bool Empty(bool pressed, bool other, bool held);                   // with empty hands. True: there is one, and it has shown its card
}
