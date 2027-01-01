// Wire trailers and their big reels: a full reel is lowered onto the shaft with a crane, and turns when wire is drawn off. And bundles of
// poles, whose straps are cut
#pragma once
#include "goods.h"
#include <cstdint>
#include <map>
#include <vector>

namespace reels {
struct Trailer {
    uint32_t id = 0; uintptr_t m = 0;
    bool high = false;                                             // what is on it is for the towers
    double metres = -1;                                            // on its reel. Below 0: there is no reel on it
    double turn = 0;                                               // of the reel, radians
    double from[3] = {}, set = 0;                                  // how far off it was let down onto it, and what is left of that: 1 to 0
    double mouth[3] = {};                                          // where the wire leaves it
};
struct Reel { double metres = -1; bool high = false; };
using All = std::map<uint32_t, Reel>;                              // by the trailer's number
void Open(const All& was);
All Metres();
void Tick();
void Draw();
std::vector<Trailer>& Trailers();
Trailer* Of(uint32_t id);
Trailer* Near(const double at[3], double within);
void Use(uint32_t id, double metres);                              // so much comes off the reel. Below 0: goes back on
bool Cutters(HandHeld* h);                                         // the straps of a bundle
bool Low(uintptr_t bundle);                                        // it lies on the ground, where its straps may be cut
bool Cut(uintptr_t bundle);                                        // them, by a hired worker. false: not there
bool Empty(bool held);                                             // an empty reel
}
