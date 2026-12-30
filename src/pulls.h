// Getting a line up, in the game: who holds what, which truck draws, and how it looks. line/pull.h knows how it goes
#pragma once
#include "goods.h"
#include "line/pull.h"
#include <string>
#include <vector>

namespace pulls {
void Open(const std::vector<std::string>& was);
std::vector<std::string> Keep();
void Tick();
void Draw();
bool Held(const goods::Thing& t, HandHeld* h);                     // the guide line's reel, the line or the wire. true: it has shown its card
bool Holds();
bool Uses(uint32_t pole);                                          // a line that is being strung is tied to it or runs over it
bool Empty(bool pressed, bool other, bool held);                   // empty hands
}
