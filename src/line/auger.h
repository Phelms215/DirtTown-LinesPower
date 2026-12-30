// The hole for a pole: the auger cuts where its tip is, what comes up lies in a ring round it, and goes back in when it is pushed back
// or shovelled. No calls into the game: test/auger.cpp digs with it.
#pragma once
#include "../base/ground.h"
#include <vector>

namespace auger {
constexpr double RADIUS = .5;                                      // m. The pole's foot is a third of that, so there is room to set it and to fill in
constexpr double RING = 1.05, WIDE = 2.1;                          // where the ring of what came up begins and ends
struct Hole {
    double x = 0, z = 0, level = 0;                                // the ground as it was round it
    double carries = 0; int stuff = -1;                            // m3 that ride on the auger, and what they are
};
struct Bite {
    double m3 = 0;                                                 // that were cut just now
    int hard = -1;                                                 // it met this, and does not get through
    bool bottom = false;                                           // there is nothing to dig in any deeper
};
double Level(base::Land& land, double x, double z);                // of the ground round there, whatever lies in heaps. Not a number off the map
bool Same(const Hole& h, double x, double z);                      // the auger is back in that one
// Cuts everything over the tip away, no more than `most` metres from each cell. hard: the materials it does not cut
Bite Cut(base::Land& land, Hole& h, double tip, const std::vector<int>& hard, double most);
double Throw(base::Land& land, Hole& h, double m3);                // lays that much of what it carries in the ring
struct Shaft { double foot[3] = {}, up[3] = { 0, 1, 0 }; };        // a pole that stands in the hole
double Back(base::Land& land, const Hole& h, double m3, const Shaft* pole = nullptr);      // moves that much from the ring into the hole, round the pole. What it moved
}
