// Lines in Planner, when it is installed: its section "Power", what is wrong with a plan, and which of its pieces stand on the map by now.
// The sums are in net/layout.h; here is what Planner asks and what it is told. Without Planner nothing here does anything
#pragma once
namespace plan {
void Tick();
bool Tower(double x, double z, double within, double at[3], double* yaw);      // the nearest one that is planned and not built yet
void Close();                                                      // the map is shut
}
