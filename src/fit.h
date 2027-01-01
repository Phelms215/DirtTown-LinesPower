// What is bolted on a pole: its three insulators and the transformer. It is done with the drill, on a pole that stands or on one that lies
#pragma once
#include "goods.h"
#include <cstdint>
#include <map>

namespace fit {
enum { EMPTY, LOOSE, TIGHT };
struct On { int pin[3] = { EMPTY, EMPTY, EMPTY }; };
using All = std::map<uint32_t, On>;                                // by the pole's number
void Open(const All& was);
const All& Ons();
bool Ready(uint32_t pole);                                         // all three are tight
void Set(uint32_t pole, int state);                                // all three
void Set(uint32_t pole, int pin, int state);                       // one of them
bool Held(const goods::Thing& t, HandHeld* h);                     // true: it had something to do and has shown its card
void Idle(const goods::Thing& t);                                  // it has not: what it is for
bool Empty(bool pressed);
void Bore(HandHeld* h, const double nut[3]);                       // the drill in the hands goes there and turns
void Draw();
}
