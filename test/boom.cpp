#include "../src/line/boom.h"
#include "check.h"
#include <algorithm>
#include <cmath>
using namespace boom;
#define CHECK(x) Check(#x, x)
constexpr double DT = 1 / 60.;

struct Truck {                                                     // rams that do as they are asked
    const Rig& r; Read n; Boom b; std::string said; double ground[LEGS] = { .4, .4, .4, .4 }; bool bad = false; double least = 0;
    Truck(const char* item) : r(*RigOf(item)) {}
    void Go(Wish w, double seconds) {
        for (int i = 0; i < seconds * 60; i++) {
            const Ask a = b.Step(r, n, w, DT);
            if (!a.says.empty()) said = a.says;
            w.fine = w.stow = w.auger = w.spin = w.claws = false;
            const auto move = [&](double& at, double ask, double rate, double lo, double hi) { bad |= !(std::fabs(ask) <= 1); at = std::clamp(at + ask * rate * DT, lo, hi); };
            for (int k = 0; k < LEGS; k++) { move(n.leg[k], a.legs[k], .3, 0, ground[k]); }
            move(n.slew, a.slew, r.slew_rate, -175, 175); move(n.lower, a.lower, r.lower_rate, -8, 85);
            const double u = n.upper, l = n.lower;
            if (r.upper) move(n.upper, a.upper, r.upper_rate, 0, 170);
            for (int k = 0; k < r.reaches; k++) move(n.reach[k], a.reach[k], r.reach_rate, 0, r.reach);
            if (r.turn) move(n.turn, a.turn, 30, -180, 180);
            n.nod += (n.lower - l) - (n.upper - u);
            move(n.nod, a.level, 40, -90, 90);
            if (r.crane) {
                move(n.hoist, a.hoist, .8, 0, 19.5); move(n.swing, a.swing, 25, 0, 105); move(n.feed, a.feed, .6, 0, 2.8); move(n.claws, a.claws, 60, 0, 60);
                n.hangs = 90 - n.lower - n.swing;
            }
            for (const Zone& z : r.zones) if (std::fabs(n.slew) > std::max(z.from, 2.) && std::fabs(n.slew) < z.to - 1 && n.lower < z.lift - 1) least = std::max(least, z.lift - n.lower);
        }
    }
};
int main() {
    for (const Rig& r : Rigs()) {
        Truck t(r.item);
        Wish w; w.slew = 1;
        t.Go(w, 2); CHECK(t.n.slew == 0 && t.said == "Set the legs down first" && !t.b.Bears());
        w = {}; w.legs = 1; t.Go(w, 4); CHECK(t.b.Bears());
        w = {}; w.slew = 1; t.Go(w, 2); CHECK(t.n.slew == 0 && t.said == "Lift the boom clear of the truck first");
        w = {}; w.lower = 1; t.Go(w, 8); CHECK(t.n.lower > 20);
        w = {}; w.slew = 1; w.reach = 1; w.upper = 1; t.Go(w, 9); CHECK(t.n.slew > 30 && t.n.reach[0] > 1);
        CHECK(std::fabs(t.n.reach[0] - t.n.reach[r.reaches - 1]) < .05);
        t.Go({}, 1.5); CHECK(std::fabs(t.n.nod) < .5 && t.b.Still());
        w = {}; w.legs = -1; t.Go(w, 2); CHECK(t.b.Bears() && t.n.leg[0] > .3 && t.said == "Stow the boom before you lift the legs");
        w = {}; w.lower = -1; w.slew = -1; t.Go(w, 60);            // whatever one holds, it never goes through its own truck
        CHECK(t.least < 1.1);
        w = {}; w.slew = 1; w.lower = -1; t.Go(w, 60); CHECK(t.least < 1.1);
        w = {}; w.stow = true; t.Go(w, 200); CHECK(t.b.Stowed(r, t.n) && t.said == "All stowed. The legs can come up" && t.least < 1.1);
        w = {}; w.legs = -1; t.Go(w, 4); CHECK(!t.b.Bears() && t.n.leg[0] == 0);
        CHECK(!t.bad); if (t.least >= 1.1) printf("%s %.1f\n", r.item, t.least);
    }
    {   // the auger: only beside the truck, hangs straight whatever the boom does, and stays put while it is in the ground
        Truck t("lp_crane_digger");
        Wish w; w.legs = 1; t.Go(w, 4);
        w = {}; w.auger = true; t.Go(w, .1); CHECK(t.said == "Turn the boom out beside the truck first" && !t.b.Hangs());
        w = {}; w.lower = 1; t.Go(w, 4); w = {}; w.slew = 1; t.Go(w, 8);
        w = {}; w.spin = true; t.Go(w, .1); CHECK(t.said == "Swing the auger out first");
        w = {}; w.auger = true; t.Go(w, 6); CHECK(t.b.Hangs() && std::fabs(t.n.hangs) < 1);
        w = {}; w.lower = -1; t.Go(w, 2); t.Go({}, 1); CHECK(std::fabs(t.n.hangs) < 1);
        w = {}; w.feed = 1; t.Go(w, 6); CHECK(t.n.feed < 1.6);
        w = {}; w.spin = true; t.Go(w, .1); CHECK(t.b.Spins());
        t.n.digging = true; w = {}; w.feed = 1; t.Go(w, 6); CHECK(t.n.feed > 2.7);
        const double at = t.n.slew; w = {}; w.slew = 1; t.Go(w, 2); CHECK(t.n.slew == at && t.said == "The auger is in the ground: bring it up first");
        w = {}; w.auger = true; t.Go(w, .1); CHECK(t.said == "Bring the auger out of the ground first");
        w = {}; w.feed = -1; t.Go(w, 6); t.n.digging = false;
        w = {}; w.slew = -1; t.Go(w, 20); CHECK(t.n.slew >= 26 && t.said == "Put the auger back on the boom first");
        w = {}; w.auger = true; t.Go(w, 6); CHECK(!t.b.Hangs() && t.n.swing < .5);
        w = {}; w.claws = true; t.Go(w, 2); CHECK(t.n.claws > 59);
    }
    {   // on a slope: the high corners go slower
        Truck t("lp_bucket_truck");
        t.n.high[0] = t.n.high[1] = .05;
        Wish w; w.legs = 1; t.Go(w, .5); CHECK(t.n.leg[0] < t.n.leg[2] * .5);
    }
    {   // opened with the boom out
        Truck t("lp_bucket_crane");
        for (double& l : t.n.leg) l = .4;
        t.n.lower = 40; t.n.slew = 90; t.n.nod = 0;
        Wish w; w.slew = 1; t.Go(w, 2); CHECK(t.n.slew > 95);
        t.n.speed = 2; const double at = t.n.lower; w = {}; w.lower = 1; t.Go(w, 1); CHECK(t.said == "Stop the truck first" && t.n.lower - at < 3);
    }
    return Done();
}
