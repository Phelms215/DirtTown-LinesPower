// Wire that is joined, and cut through where it lies on the ground: with a splice kit, by hand. What comes of it is in line/splice.h
#pragma once
#include "line/splice.h"
#include "wires.h"

namespace splices {
bool Held(HandHeld* h);                                            // the kit in the hands. false: no loose end is near
bool End(HandHeld* h, bool needed);                                // a loose end in the hands. needed: it is too short for where one wants it. false: nothing to splice here
bool Cutters(HandHeld* h);                                         // through a wire that lies on the ground
std::vector<double> Shares(const wires::Span& s, int strand);      // where its sleeves are, 0 to 1 along it as it is drawn
}
