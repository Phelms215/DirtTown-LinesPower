// Power hookups on the outside wall of a building. One carries each part to its place, screws it on, puts the pipe up, and then the service
// cable is tied to that. What belongs where is in net/mounts.h
#pragma once
#include "base/data.h"
#include "goods.h"
#include "net/mounts.h"
#include <cstdint>
#include <vector>

namespace meters {
void Open(const base::Data& d);
void Save(base::Data* d);
const std::vector<mounts::Mount>& All();
const mounts::Mount* Of(uint32_t id);
const char* Name(mounts::Sort s);                                  // "house"
bool Held(const goods::Thing& t, HandHeld* h);                     // one of their parts in the hands
bool Empty(bool pressed, bool held, bool smooth);                  // screws, the pipe, the main breaker, and taking it off again. True: it has shown its card
void Draw();
}
