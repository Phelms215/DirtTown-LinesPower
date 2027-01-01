#include "../src/line/reach.h"
#include "check.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>
using namespace boom;
using namespace reach;
constexpr double DT = 1 / 60.;

struct Sim {                                                       // rams that do as they are asked, and a hook that hangs plumb
    const Rig& r; Read n; Boom b; std::string said;
    explicit Sim(const Rig& rig) : r(rig) {}
    void Step(const Wish& w) {
        const Ask a = b.Step(r, n, w, DT); if (!a.says.empty()) said = a.says;
        const auto go = [&](double& at, double ask, double rate, double lo, double hi) { at = std::clamp(at + ask * rate * DT, lo, hi); };
        for (int k = 0; k < LEGS; k++) { go(n.leg[k], a.legs[k], .3, 0, .4); n.corner[k] = 1 + n.leg[k] * .937; }
        const double u = n.upper, l = n.lower;
        go(n.slew, a.slew, r.slew_rate, -175, 175); go(n.lower, a.lower, r.lower_rate, -8, 85); if (r.upper) go(n.upper, a.upper, r.upper_rate, 0, 170);
        for (int k = 0; k < r.reaches; k++) go(n.reach[k], a.reach[k], r.reach_rate, 0, r.reach);
        if (r.turn) go(n.turn, a.turn, 30, r.crane ? 0 : -90, r.crane ? 180 : 90);
        n.nod += (n.lower - l) - (n.upper - u); go(n.nod, a.level, 40, -90, 90);
        if (r.crane) { go(n.hoist, a.hoist, .8, 0, 19.5); go(n.swing, a.swing, 25, 0, 105); go(n.feed, a.feed, .6, 0, 2.8); n.hangs = 90 - n.lower - n.swing; }
    }
    void Legs() { Wish w; w.legs = 1; for (int i = 0; i < 60 * 4; i++) Step(w); }
    double Bring(const Want& w, double most, bool auger = false) {      // seconds, or below 0
        Pose to; if (!Find(r, w, Now(n), &to)) return -2;
        for (int i = 0; i < most * 60; i++) { Wish s; const bool there = Steer(r, n, to, auger, &s); if (there && b.Still()) return i / 60.; Step(s); }
        printf("%s %d stuck at slew %.1f>%.1f lower %.1f>%.1f upper %.1f>%.1f out %.2f>%.2f turn %.1f>%.1f hoist %.2f>%.2f: %s\n", r.item, w.what, n.slew, to.slew, n.lower, to.lower, n.upper, to.upper, Now(n).out, to.out, n.turn, to.turn, n.hoist, to.hoist, said.c_str());
        return -1;
    }
};
int main() {
    {   // the models say the same: tools/poses.py moved the real ones
        std::ifstream f("build/poses.txt"); std::string line; int seen = 0; double worst = 0;
        while (std::getline(f, line)) {
            std::istringstream s(line); std::string item; int what; Pose p; V at; s >> item >> what >> p.slew >> p.lower >> p.upper >> p.out >> p.turn >> p.hoist >> p.feed >> at.x >> at.y >> at.z;
            const V v = Where(*RigOf(item.c_str()), p, (What)what); const double d = std::hypot(v.x - at.x, v.y - at.y, v.z - at.z); worst = std::max(worst, d); seen++;
            if (d > .02) printf("%s %d: %.3f %.3f %.3f, the model %.3f %.3f %.3f\n", item.c_str(), what, v.x, v.y, v.z, at.x, at.y, at.z);
        }
        printf("     %d poses, %.4f m off at most\n", seen, worst); Check("the sums are those of the models", seen >= 60 && worst < .02);
    }
    unsigned seed = 5; const auto dice = [&](double a, double b) { seed = seed * 1103515245u + 12345u; return a + (b - a) * ((seed >> 16) % 10000) / 1e4; };
    for (const Rig& r : Rigs()) for (const What what : { HOOK, BUCKET, AUGER }) if (Has(r, what)) {
        Sim s(r); s.Legs(); int tried = 0, found = 0, got = 0; double slow = 0, off = 0;
        if (what == AUGER) { Wish up; up.lower = 1; for (int i = 0; i < 60 * 8; i++) s.Step(up); s.Step({}); for (int i = 0; i < 60; i++) s.Step({}); Wish a; a.auger = true; s.Step(a); for (int i = 0; i < 60 * 8; i++) s.Step({}); Check("the auger hangs", s.b.Hangs()); }
        for (int i = 0; i < 60; i++) {
            const double far_ = dice(r.limit > 0 ? 9 : 5.5, r.limit > 0 ? 17 : r.crane ? 12.5 : 9), turn = dice(-2.6, 2.6), face = r.limit > 0 ? 0 : 3.14159265;
            Want w; w.what = what; w.at = { far_ * std::sin(turn + face), what == AUGER ? dice(-.3, .6) : r.upper ? dice(5, 11) : dice(.5, 9), Axis(r) + far_ * std::cos(turn + face) }; w.turn = -999;
            Pose to; tried++; if (!Find(r, w, Now(s.n), &to)) { continue; }
            found++; const V at = Where(r, to, what); Check("it is where it was asked to be", std::hypot(at.x - w.at.x, at.y - w.at.y, at.z - w.at.z) < .05);
            const double t = s.Bring(w, 90, what == AUGER); if (t < 0) continue;
            const V is = Where(r, Now(s.n), what); const double d = std::hypot(is.x - w.at.x, is.z - w.at.z, what == AUGER ? 0 : is.y - w.at.y); got++; slow = std::max(slow, t); off = std::max(off, d);
        }
        printf("     %s %s: %d places, %d in reach, %d reached, %.0f s at most, %.2f m off at most\n", r.item, what == HOOK ? "hook" : what == BUCKET ? "bucket" : "auger", tried, found, got, slow, off);
        Check((std::string(r.item) + " gets to all it can reach").c_str(), got == found && found > 25 && off < .12);
    }
    {   // what is asked at least
        const Rig& r = *RigOf("lp_crane_digger"); Pose p; Want w; w.at = { 7, 1, -4 }; w.least = 11; w.hoist = 2; Check("a tall tip", Find(r, w, {}, &p) && p.hoist >= 2 && Where(r, p, HOOK).y + p.hoist + .68 > 10.95);
        w.at = { 0, 1, 9 }; w.least = 0; Check("not over its own cab", !Find(r, w, {}, &p)); w.at = { 30, 1, 0 }; Check("not that far", !Find(r, w, {}, &p)); w.what = BUCKET; Check("it has no bucket", !Find(r, w, {}, &p)); w.at.x = std::nan(""); w.what = HOOK; Check("no place", !Find(r, w, {}, &p));
    }
    return Done();
}
