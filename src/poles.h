// The poles of the map: which ones stand firm, and what hangs on them
#pragma once
#include "line/pole.h"
#include <cstdint>
#include <vector>

namespace poles {
struct Pole {
    uintptr_t m = 0;
    uint32_t id = 0;                                               // for as long as the map is open, and over a save
    double at[3] = {};                                             // of its foot
    double up[3] = { 0, 1, 0 }, front[3] = { 0, 0, 1 };            // toward its top; where its crossarm looks
    pole::Pole state;
    pole::Look look;
    double was[2][3] = {};                                         // where its ends were a tick ago
};
void Open(const std::vector<uint32_t>& half);                      // half: the numbers of those in a hole that was not filled in yet, but gripped them
void Close();
void Tick();
bool Grip(Pole& p);                                                // dirt is about to go in round it: it is kept as it stands. False: it does not stand right
std::vector<Pole>& All();
Pole* Of(uint32_t id);
Pole* Near(double x, double z, double within);                     // the nearest foot
void Knock(const double at[3], double lost);                       // something hit a pole there
}
