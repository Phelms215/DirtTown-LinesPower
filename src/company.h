// The player's company, when Economy is installed. Without it everything works and costs nothing
#pragma once
#include <cstdint>
namespace company {
void Join();
bool WindowOpen();
bool Playing();
void Paid(uintptr_t machine);                                      // we made it out of something that was paid for
void Measure(const char* metric, double have);
}
