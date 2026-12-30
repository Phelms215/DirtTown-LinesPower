// Lines in Planner, when it is installed: its section "Power", what is wrong with a plan, and which of its pieces stand on the map by now.
// The sums are in net/layout.h; here is what Planner asks and what it is told. Without Planner nothing here does anything
#pragma once
namespace plan {
void Tick();
const char* TypeOf(const char* item);                              // "power.tower" of "lp_tower_base". "": it cannot be planned
bool Planned(const char* type, double x, double z, double within, double at[3], double* yaw);      // the nearest one of those that is not built yet
void Close();                                                      // the map is shut
}
