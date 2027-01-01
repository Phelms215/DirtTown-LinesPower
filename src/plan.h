// Lines in Planner, when it is installed: its section "Power", what is wrong with a plan, and which of its pieces stand on the map by now.
// The sums are in net/layout.h; here is what Planner asks and what it is told. Without Planner nothing here does anything
#pragma once
#include "net/layout.h"
#include "net/mounts.h"
#include <cstdint>
#include <vector>

namespace plan {
void Tick();
const char* TypeOf(const char* item);                              // "power.tower" of "lp_tower_base". "": it cannot be planned
bool Planned(const char* type, double x, double z, double within, double at[3], double* yaw);      // the nearest one of those that is not built yet
bool Street(double x, double z, double within, double at[3], double* yaw);      // the same of Planner's own street lights, turned as our road light stands there
struct Wanted { uint32_t id = 0; double at[3] = {}, yaw = 0, mast = 0; };
std::vector<Wanted> Hookups(layout::Kind k);                       // the planned ones of that sort that are not up yet
std::vector<Wanted> Wants(layout::Kind k);                         // the same of a pole or a transformer, for any Planner
struct Side { mounts::Wall wall; bool there = false; };            // there: somebody has built it
const std::vector<Side>& Walls();                                  // of the plan, but for those inside a building
uint32_t Of(uint32_t tag);                                         // the piece of the plan that this thing is. 0: none
void Close();                                                      // the map is shut
}
