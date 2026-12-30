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
    double by[8];
    int m = 0;
    for (int i = 0; i < 8; i++) if (const double a = i * .7853981633974483, y = g(l.foot[0] + .2 * std::cos(a), l.foot[2] + .2 * std::sin(a)); std::isfinite(y)) by[m++] = y;
    std::sort(by, by + m);
    if (m) k.over = std::max(0., by[m / 3] - l.foot[1]);           // a low one: on one side it may stand right against the wall of the hole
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
bool Askew(const double front[3], const std::vector<Other>& to, double* off) {
    const Other *a = nullptr, *b = nullptr;
    const auto far_ = [](const Other& o) { return std::hypot(o.x, o.z); };
    for (const Other& o : to) if (!a || far_(o) < far_(*a)) a = &o;
    if (!a || far_(*a) < .1 || std::hypot(front[0], front[2]) < .1) return false;
    const double la = far_(*a);
    for (const Other& o : to) if (const double d = far_(o); (o.x * a->x + o.z * a->z) < -.35 * d * la && (!b || d < far_(*b))) b = &o;
    double x = a->x / la, z = a->z / la;
    if (b) { x -= b->x / far_(*b); z -= b->z / far_(*b); }
    *off = std::remainder(std::atan2(x, z) - std::atan2(front[0], front[2]), 3.141592653589793) * 57.29577951308232;      // it may look up the line or down it
    return true;
}
bool Pole::Grip(const Look& k) {
    if (firm || grip) return true;
    if (drawn || !k.in || k.off > UPRIGHT || k.deep < DEEP) return false;
    wait = WAIT;
    return grip = true;
}
Turn Pole::Tick(const Lie& l, const Look& k) {
    if (!k.known) return SAME;
    const bool first = !seen, right = k.in && k.off <= UPRIGHT && k.deep >= DEEP;
    seen = true;
    if (wait > 0) wait--;
    drawing = l.drawn > DRAWS ? drawing + 1 : 0;
    if (drawn && (l.drawn < LETS || !k.in)) drawn = false;
    if ((firm || grip) && drawing > DRAWING) {
        firm = grip = false; still = wait = drawing = 0;
        drawn = true;
        return DRAWN_OUT;
    }
    if (firm) {
        if (k.deep >= LOOSE || k.off > 60) return SAME;            // held firm it cannot move: only the ground can go
        firm = grip = false; still = 0;
        return CAME_LOOSE;
    }
    if (first && Is(k) == READY) { firm = true; return FIRM; }     // as it was saved
    if (!grip) {
        still = 0;
        if (drawn || !right || k.over < EARTH || l.speed > 1) return SAME;
        grip = true;
        return GRIPPED;
    }
    if (k.deep < LOOSE || (!wait && k.over < EARTH * .5)) { grip = false; still = 0; return SLIPPED; }
    if (Is(k) != READY) { still = 0; return SAME; }
    if (++still < STILL) return SAME;
    firm = true; grip = false;
    return FIRM;
}
bool Pole::Hit(double lost) {
    if (!(firm || grip) || lost < KNOCK) return false;
    firm = grip = false; still = wait = 0;
    return true;
}
}
