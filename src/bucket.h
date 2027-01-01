// Up in a bucket: climbing in and out, the tools that hang on its hooks, and its levers. And the remote control, which works any boom from
// the ground
#pragma once
#include "goods.h"
#include "trucks.h"
#include <cstdint>
#include <map>
#include <vector>

namespace bucket {
constexpr int HOOKS = 4;
struct Hook { bool has = false; goods::Thing t; };
struct Rim { Hook hook[HOOKS]; };
using All = std::map<uint32_t, Rim>;                               // by the truck's number
void Open(const All& was);
void Tick();
void Draw();
const All& Rims();
Rim Strip(uint32_t truck);                                         // takes all off it
void Hang(uint32_t truck, int hook, const goods::Thing& t);
void Free(uint32_t truck, int hook);                               // what hung there is used up
constexpr double RIM = 1.10;                                       // m over the floor a line runs over the rim
struct Floor { double at[3], half[2]; machine::Part body; };       // half: of its inside, to the left and ahead
bool FloorOf(const trucks::Truck& t, Floor* f);
trucks::Truck* Aboard();                                           // the truck in whose bucket the player stands, or null
trucks::Truck* Over();                                             // its bucket hangs over the player, too high to climb in
trucks::Truck* Near();                                             // one whose bucket they could climb into
void Climb();                                                      // in, or out again
bool Hangs(goods::Thing t, bool pressed);                          // what is in the hands, on a hook one looks at. True: it has shown its card
bool Takes(bool pressed, bool other);                              // empty hands: what hangs there. The same
void Remote(HandHeld* h);
bool Works(const trucks::Truck& t);                                // the player moves its boom, from the bucket or from the ground
boom::Wish Levers(const trucks::Truck& t);                         // what they ask
bool Lever(const char* name);                                      // one of the keys, held
std::string Keys(const trucks::Truck& t);                          // which key does what, in one line
}
