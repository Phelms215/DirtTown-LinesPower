// The player's company, when Economy is installed. Without it everything works and costs nothing
#pragma once
#include <cstdint>
namespace company {
void Join();
bool WindowOpen();
bool Playing();
bool AtHome();                                                     // on the company's own map, or there is no company
uint32_t Tag(uintptr_t machine);
void Refund(uint32_t tag, const char* item, const char* why);      // what it costs comes back, once for each machine
void Paid(uintptr_t machine);                                      // we made it out of something that was paid for
void Measure(const char* metric, double have);
}
