#include "tower.h"
#include <cmath>
#include <cstring>

namespace tower {
const char* Name(int part) { static const char* const N[] = { "base", "middle", "top", "crossarm" }; return part >= 0 && part < PARTS ? N[part] : ""; }
std::string Next(int up) { return up >= PARTS ? "It stands, all four sections" : up <= 0 ? "The base comes first" : std::string("Next: the ") + Name(up); }

Fit Fits(const double off[3], double up) {
    const double flat = std::hypot(off[0], off[2]);
    if (flat < 1.3 && off[1] > -1 && off[1] < 1.6) return up > .9 ? ONTO : TILTED;      // 26 degrees
    return flat < 2.5 && off[1] > -2 && off[1] < 3 ? NEARBY : AWAY;
}
void Out(const Place& p, const double l[3], double out[3]) { for (int k = 0; k < 3; k++) out[k] = p.at[k] + p.axis[0][k] * l[0] + p.axis[1][k] * l[1] + p.axis[2][k] * l[2]; }
Place Stand(int part, const double item[3], const double foot[3], double yaw) {
    const double c = std::cos(yaw), s = std::sin(yaw), left[3] = { c, 0, -s }, up[3] = { 0, 1, 0 }, back[3] = { -s, 0, -c };
    const double* axis[3] = { part == ARM ? back : left, part == ARM ? up : back, part == ARM ? left : up };
    Place p;
    for (int a = 0; a < 3; a++) memcpy(p.axis[a], axis[a], sizeof p.axis[a]);
    double off[3];
    Out(p, item, off);
    for (int k = 0; k < 3; k++) p.at[k] = foot[k] - off[k];
    return p;
}
Place Lay(const Shape& s, const Place& bed, const double rear[3], const double front[3]) {
    // first in the flatbed's own frame: on its side if it goes so, then tipped until the two lines are one
    const auto turn = [&](const double v[3], double out[3]) { out[0] = s.side ? -v[1] : v[0]; out[1] = s.side ? v[0] : v[1]; out[2] = v[2]; };
    double a[3], b[3], m[3];
    turn(s.under[0], a); turn(s.under[1], b); turn(s.middle, m);
    const double tip = std::atan2(front[1] - rear[1], front[2] - rear[2]) - std::atan2(b[1] - a[1], b[2] - a[2]), c = std::cos(tip), n = std::sin(tip);
    const auto tipped = [&](double v[3]) { const double y = v[1] * c + v[2] * n, z = v[2] * c - v[1] * n; v[1] = y; v[2] = z; };
    tipped(a); tipped(m);
    const double z = (rear[2] + front[2]) / 2 - m[2], at[3] = { (rear[0] + front[0]) / 2 - m[0], rear[1] + (front[1] - rear[1]) * (z + a[2] - rear[2]) / (front[2] - rear[2]) - a[1], z };
    Place p;
    Out(bed, at, p.at);
    for (int i = 0; i < 3; i++) {
        const double one[3] = { i == 0 ? 1. : 0., i == 1 ? 1. : 0., i == 2 ? 1. : 0. };
        double v[3];
        turn(one, v); tipped(v);
        for (int k = 0; k < 3; k++) p.axis[i][k] = bed.axis[0][k] * v[0] + bed.axis[1][k] * v[1] + bed.axis[2][k] * v[2];
    }
    return p;
}
bool Lies(const Place& is, const Place& should, const double middle[3]) {
    double a[3], b[3], up = 0;
    Out(is, middle, a); Out(should, middle, b);
    for (int k = 0; k < 3; k++) up += is.axis[1][k] * should.axis[1][k];
    return std::hypot(a[0] - b[0], a[1] - b[1], a[2] - b[2]) < .7 && up > .9;
}
const char* Refuses(int below, int part) {
    if (below < 0) return nullptr;
    if (below == ARM) return "The crossarm lies on the deck. Nothing goes on top of that";
    if (part <= below || part == MIDDLE) return "That one goes on the deck, under the smaller ones";
    return nullptr;
}
}
