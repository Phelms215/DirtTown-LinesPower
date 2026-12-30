#include "pole.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

namespace pole {
Look At(const Lie& l, const Ground& g) {
    Look k;
    k.off = std::acos(std::clamp(l.up[1], -1., 1.)) * 57.29577951308232;
    if (k.off > 60) { k.known = true; return k; }
    // the ground as it is round the hole: the middle one of many places, so that a heap of spoil on one side does not count
    std::vector<double> far;
    for (double r : { 1.75, 2.25 }) for (int i = 0; i < 12; i++) {
        const double a = i * 6.283185307179586 / 12 + r, y = g(l.foot[0] + r * std::cos(a), l.foot[2] + r * std::sin(a));
        if (std::isfinite(y)) far.push_back(y);
    }
    if (far.size() < 8) return k;
    k.known = true;
    std::sort(far.begin(), far.end());
    const double level = far[far.size() / 3];                      // rather the lower ones: the spoil lies on top
    k.deep = level - l.foot[1];
    k.in = k.deep > .25;
    if (!k.in) return k;
    int n = 0, open = 0;
    double miss = 0;
    // round the pole where it comes out of the ground, a hand's width off it
    const double up = std::max(.3, l.up[1]), x = l.foot[0] + l.up[0] * k.deep / up, z = l.foot[2] + l.up[2] * k.deep / up;
    for (double r : { .4, .6 }) for (int i = 0; i < 8; i++) {
        const double a = i * .7853981633974483, y = g(x + r * std::cos(a), z + r * std::sin(a));
        if (!std::isfinite(y)) continue;
        n++;
        const double less = level - y;
        open += less > .35;
        miss += std::clamp(less, 0., k.deep);
    }
    if (n) { k.open = (double)open / n; k.fill = miss / n; }
    return k;
}
How Is(const Look& k) {
    if (!k.in) return k.off < 60 ? HANGS : LIES;
    if (k.off > UPRIGHT) return LEANS;
    if (k.deep < DEEP) return SHALLOW;
    return k.open > .13 ? OPEN : READY;
}
std::string Says(const Look& k, bool firm) {
    char s[96] = "";
    switch (firm ? READY : Is(k)) {
        case LIES: return "It lies here";
        case HANGS: return "It is not in a hole";
        case LEANS: snprintf(s, sizeof s, "It leans %.0f degrees. Hold it upright, then fill in", std::max(k.off, UPRIGHT + 1)); return s;
        case SHALLOW: snprintf(s, sizeof s, "%.1f m in the ground. It needs %.1f", k.deep, DEEP); return s;
        case OPEN: snprintf(s, sizeof s, "Fill in round it: %.1f m to go", std::max(k.fill, .1)); return s;
        case READY: snprintf(s, sizeof s, firm ? "It stands firm, %.1f m in the ground" : "Keep it still for a moment", k.deep); return s;
    }
    return s;
}
bool Pole::Tick(const Lie& l, const Look& k) {
    if (!k.known) return false;
    if (firm) {
        if (k.deep >= LOOSE || k.off > 60) return false;           // held firm it cannot move: only the ground can go
        firm = false; still = 0;
        return true;
    }
    if (Is(k) != READY || l.speed > .05) { still = 0; return false; }
    if (++still < STILL) return false;
    return firm = true;
}
bool Pole::Hit(double lost) {
    if (!firm || lost < KNOCK) return false;
    firm = false; still = 0;
    return true;
}
}
