// What other mods get (sdk/power.h), and the calls out to them. What they brought is in net/guests.h, what they are told in net/news.h
#pragma once
#include "base/data.h"
#include "net/guests.h"
#include <cstdint>

namespace api {
void Offer(bool on);                                               // whether they get anything at all
void Open(const base::Data& d);                                    // a map, with what was on it
void Save(base::Data* d);
bool Kept(uint32_t id);                                            // a building or source that goes into the save, so its breaker does too
void Tick();
const guests::Book& Guests();                                      // buildings and sources by their numbers, as tags has our own. here: their mod is there
void Tripped(uint32_t id, double amps);
}
