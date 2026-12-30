// What the hands do: each thing one carries has its own work, and so have empty hands
#pragma once
#include "goods.h"

namespace work {
void Open();
void Tick();                                                       // empty hands
void Held(const goods::Thing& t, HandHeld* h);
void LetGo();
bool Ready();                                                      // the hands have been as they are for a moment. The press that filled or emptied them does nothing more
void Changed();                                                    // they are otherwise now
double Far(const double p[3]);                                     // m from the player's shoulders
double Off(const double p[3]);                                     // radians from where they look
// Holding the work key at something for so long. what: any number that tells one spot from another. True once, when it is done
bool Takes(uint32_t what, double seconds, bool held);
double Share();                                                    // how much of that is done
}
