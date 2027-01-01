#include "reach.h"
#include <algorithm>
#include <cmath>

namespace reach {
constexpr double DEG = 3.14159265358979 / 180;
// The joints' places, as tools/trucks.py has them. test/reach.cpp compares with the finished models
constexpr double CRANE_AXIS = -.55, TRUCK_AXIS = -.7, PICKER_AXIS = -4.2;
static bool Picker(const boom::Rig& r) { return r.limit > 0; }
double Axis(const boom::Rig& r) { return Picker(r) ? PICKER_AXIS : r.crane ? CRANE_AXIS : TRUCK_AXIS; }
bool Has(const boom::Rig& r, What w) { return w == BUCKET ? r.turn || r.upper : r.crane; }
Pose Now(const boom::Read& n) { Pose p; p.slew = n.slew; p.lower = n.lower; p.upper = n.upper; p.turn = n.turn; p.hoist = n.hoist; p.feed = n.feed; for (const double v : n.reach) p.out += v; return p; }

// Before it is turned: x to the left, z ahead of the turntable's middle, y up from the chassis
static V Flat(const boom::Rig& r, const Pose& p, What w) {
    const double s = std::sin(p.lower * DEG), c = std::cos(p.lower * DEG), t = p.turn * DEG;
    if (r.upper) {
        const double v = (p.upper - p.lower) * DEG, l = 4.8 + p.out;
        return { 1.37, 3.15 + 4.7 * s + l * std::sin(v) - .974, -4.7 * c + l * std::cos(v) };
    }
    if (Picker(r)) {
        const double l = 10.31 + p.out;
        return { .66 * std::sin(t), 4.1 + l * s - 2.44 * c - .904, -.8 + l * c + 2.44 * s + .16 + .66 * std::cos(t) };
    }
    if (w == AUGER) { const double l = 5.97 + p.out; return { -.72, 3.3 + l * s - 3.5 - p.feed, .75 - l * c }; }
    const double l = 6.45 + p.out;
    if (w == HOOK) return { 0, 3.3 + l * s - .68 - p.hoist, .55 - l * c };
    return { .92 + .6 * std::sin(t), 3.3 + l * s - 1.094, .75 - l * c + .6 * std::cos(t) };
}
V Where(const boom::Rig& r, const Pose& p, What w) {
    const V f = Flat(r, p, w); const double s = std::sin(p.slew * DEG), c = std::cos(p.slew * DEG);
    return { f.x * c + f.z * s, f.y, Axis(r) - f.x * s + f.z * c };
}
static double Floor(const boom::Rig& r, double slew, double out, bool auger, double turn) {
    double v = -90;
    for (const double o : { out, std::max(0., out - .35) }) { v = std::max(v, boom::Least(r.bare, slew, o)); if (auger) v = std::max(v, boom::Least(r.hangs, slew, o)); }
    if (r.turn && !r.crane && std::fabs(turn) > .6) v = std::max(v, std::fabs(slew) <= 25 ? 8. : 2.);
    return v + 2 + .2 * r.lower_rate;                              // boom.cpp lets nobody down any closer than that
}
bool Find(const boom::Rig& r, const Want& w, const Pose& from, Pose* to) {
    if (!Has(r, w.what) || !std::isfinite(w.at.x + w.at.y + w.at.z)) return false;
    const double dx = w.at.x, dz = w.at.z - Axis(r), far_ = std::hypot(dx, dz), most = r.reaches * r.reach;
    double best = 1e9;
    const auto check = [&](Pose p) {                               // its length and its angles are known, and the height is right: does it turn there, and is it allowed
        const V f = Flat(r, p, w.what);
        p.slew = std::remainder(std::atan2(dx, dz) - std::atan2(f.x, f.z), 360 * DEG) / DEG;
        if (std::fabs(p.slew) > 171 || p.out < 0 || p.out > most || p.lower < Floor(r, p.slew, p.out, w.what == AUGER, p.turn)) return;
        if (r.upper && ((p.lower > 25 && p.upper < p.lower + 3) || (p.out > .03 && p.upper < 64) || p.upper > 166)) return;
        if (r.limit > 0 && far_ > r.limit - .2) return;
        const double cost = std::fabs(p.lower - from.lower) * .5 + std::fabs(p.upper - from.upper) * .2 + std::fabs(p.out - from.out) * 2 + std::fabs(p.slew - from.slew) * .3 + (w.what == HOOK ? std::fabs(p.hoist - w.hoist) * 4 : 0) + (r.crane ? std::fabs(p.turn - from.turn) * .05 : 0);
        if (cost < best) { best = cost; *to = p; }
    };
    const double top = r.upper ? 80 : r.crane ? 69 : 76, low = r.crane ? -3 : 1;
    std::vector<double> turns{ 0 };
    if (w.what == BUCKET && r.turn) { turns.clear(); if (w.turn >= -180) turns = { w.turn }; else for (double t = r.crane ? 0 : -90; t <= (r.crane ? 120 : 90); t += 15) turns.push_back(t); }
    else turns = { from.turn };
    for (const double turn : turns) {
        // for a boom that stands like that: how long it has to be to get so far out. NaN: it cannot be
        const auto length = [&](Pose& p) {
            const double x = Flat(r, p, w.what).x; if (std::fabs(x) > far_) return false;
            const double z = std::sqrt(far_ * far_ - x * x) * (Picker(r) ? 1 : -1);
            p.out = 0; const double a = Flat(r, p, w.what).z; p.out = 1; const double by = Flat(r, p, w.what).z - a;
            if (std::fabs(by) < .02) return false;
            p.out = (z - a) / by;
            return p.out >= -1e-6 && p.out <= most + 1e-6;
        };
        const auto off = [&](const Pose& p) { return Flat(r, p, w.what).y - w.at.y; };
        Pose p; p.turn = turn; p.hoist = w.what == HOOK ? w.hoist : 0; p.feed = w.what == AUGER ? .1 : 0;
        const double step = r.upper ? 2 : 1;
        for (double fold = r.upper ? 20 : 0; fold <= (r.upper ? 166 : 0); fold += 4) {
            bool had = false; double was = 0, was_at = 0;
            for (double l = low; l <= top; l += step) {
                Pose q = p; q.lower = l; if (r.upper) q.upper = l + fold;
                if (!length(q)) { had = false; continue; }
                if (w.what == HOOK) {                              // the line makes up for the height
                    q.hoist = 0; const double high = Flat(r, q, HOOK).y; q.hoist = high - w.at.y;
                    if (q.hoist >= w.hoist - 1e-6 && q.hoist <= 19.3 && high + .68 >= w.least) check(q);
                    continue;
                }
                const double now = off(q);
                if (had && now * was <= 0) {                       // between the two it is right
                    double a = was_at, b = l, ya = was; Pose m = q;
                    for (int i = 0; i < 30; i++) { const double c = (a + b) / 2; Pose k = p; k.lower = c; if (r.upper) k.upper = c + fold; if (!length(k)) break; const double y = off(k); m = k; if (y * ya <= 0) b = c; else { a = c; ya = y; } }
                    if (std::fabs(off(m)) < .02) check(m);
                }
                had = true; was = now; was_at = l;
            }
        }
    }
    return best < 1e8;
}
static double To(double at, double to, double rate, double near_ = .02) { const double d = to - at; return std::fabs(d) < near_ ? 0 : std::clamp(d * 1.5 / rate, -1., 1.); }
bool Steer(const boom::Rig& r, const boom::Read& n, const Pose& to, bool auger, boom::Wish* w) {
    const Pose p = Now(n);
    const double turns = to.slew - p.slew; const bool turned = std::fabs(turns) < .3;
    double over = Floor(r, p.slew, p.out, auger, p.turn);          // how high it has to be on its way round
    if (!turned) for (double k = std::min(p.slew, to.slew) - 9; k <= std::max(p.slew, to.slew) + 9; k += 1) over = std::max(over, Floor(r, std::clamp(k, -174., 174.), p.out, auger, std::fabs(p.turn) > .6 || std::fabs(to.turn) > .6 ? 5 : 0));
    over += .6;
    const bool clear = p.lower >= over - .3;
    bool there = turned && std::fabs(to.lower - p.lower) < .3 && std::fabs(to.out - p.out) < .03;
    if (r.upper) there &= std::fabs(to.upper - p.upper) < .4;
    // up at once, down only when it is where it goes
    const double up = turned ? to.lower : std::max(to.lower, over);
    w->lower = To(p.lower, up, r.lower_rate, .1);
    if (w->lower < 0 && !turned) w->lower = 0;
    if (!turned && clear) w->slew = To(p.slew, to.slew, r.slew_rate, .1);
    if (r.upper) {                                                 // the upper boom first when it opens, and last when it folds; the slider only while that is open
        const bool opens = to.upper > p.upper;
        if (w->lower > 0 && p.lower > 22 && p.upper < p.lower + 5) { w->lower = 0; w->upper = 1; }
        else if (opens || p.out < .05 || to.upper > 66) w->upper = To(p.upper, to.upper, r.upper_rate, .1);
        if (w->upper < 0 && p.lower > 24 && p.upper < p.lower + 5) w->upper = 0;
        w->reach = To(p.out, to.out, r.reach_rate, .01);
        if (w->reach > 0 && p.upper < 64) { w->reach = 0; if (w->upper == 0) w->upper = .5; }
    } else if (clear || to.out > p.out) w->reach = To(p.out, to.out, r.reach_rate * r.reaches, .01);
    if (r.turn) { there &= std::fabs(to.turn - p.turn) < 1.2; if (p.lower >= (r.crane ? -90 : 9.5)) w->turn = To(p.turn, to.turn, 30, .3); else if (std::fabs(to.turn - p.turn) > 1.2) w->lower = 1; }
    if (r.crane && !auger) { w->hoist = To(p.hoist, to.hoist, .8, .01); there &= std::fabs(to.hoist - p.hoist) < .03; }
    return there;
}
}
