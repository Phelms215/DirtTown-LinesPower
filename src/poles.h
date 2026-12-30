// The poles of the map: which ones stand firm, and what hangs on them
#pragma once
#include "line/pole.h"
#include <cstdint>
#include <string>
#include <vector>

namespace poles {
struct Pole {
    uintptr_t m = 0;
    uint32_t id = 0;                                               // for as long as the map is open, and over a save
    double at[3] = {};                                             // of its foot
    double up[3] = { 0, 1, 0 }, front[3] = { 0, 0, 1 };            // toward its top; where its crossarm looks
    pole::Pole state;
    pole::Look look;
    bool told = false;                                             // it was in a hole when it was last looked at
    double was[2][3] = {};                                         // where its ends were a tick ago
};
struct Stood { uint32_t id = 0; double at[3], up[3], front[3]; };   // how one stood that was firm
// half: the numbers of those in a hole that was not filled in yet, but gripped them. stood: they are put up again if they do not stand like that.
// While the mod is off, after an update of the game or so, nothing holds them, and they sink and fall over
void Open(const std::vector<uint32_t>& half, std::vector<Stood> stood);
void Close();
void Tick();
bool Grip(Pole& p);                                                // dirt is about to go in round it: it is kept as it stands. False: it does not stand right
std::vector<Pole>& All();
Pole* Of(uint32_t id);
bool Askew(const Pole& p, double* off);                            // its crossarm to the line, see pole::Askew
std::string Way(uintptr_t m);                                      // the same, for the card of one that hangs. Empty: it lies, or there is no line yet
bool InHole(uintptr_t m);                                          // its foot is
bool Bare(uintptr_t m);                                            // no wire, cable or transformer on it
Pole* Near(double x, double z, double within);                     // the nearest foot
void Knock(const double at[3], double lost);                       // something hit a pole there
}
