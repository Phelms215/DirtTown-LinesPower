#include "../src/line/boom.h"
#include "../src/base/data.h"
#include "../src/base/file.h"
#include "check.h"
#include <algorithm>
#include <cmath>
using namespace boom;
#define CHECK(x) Check(#x, x)
constexpr double DT = 1 / 60.;

struct Truck { double jam = 0;                                                      // rams that do as they are asked
    const Rig& r; Read n; Boom b; std::string said; double ground[LEGS] = { .4, .4, .4, .4 }; double sink[LEGS] = {}; bool bad = false; double least = 0; const char* why = ""; double wall = 180, roof = 99, lag = 1, asks = 0, lifts = 0;
    Truck(const char* item) : r(*RigOf(item)) {}
    void Go(Wish w, double seconds) {
        for (int i = 0; i < seconds * 60; i++) {
            const Ask a = b.Step(r, n, w, DT);
            if (!a.says.empty()) said = a.says;
            w.fine = w.stow = w.auger = w.spin = w.claws = false;
            const auto move = [&](double& at, double ask, double rate, double lo, double hi) { bad |= !(std::fabs(ask) <= 1); at = std::clamp(at + ask * rate * DT, lo, hi); };
            for (int k = 0; k < LEGS; k++) { move(n.leg[k], a.legs[k], .3, 0, ground[k]); n.corner[k] = 1 + n.leg[k] * .937 - sink[k]; }
            move(n.slew, a.slew * lag, r.slew_rate, -175, std::min(175., wall)); move(n.lower, a.lower * lag, r.lower_rate, -8, std::min(85., roof)); asks = a.slew; lifts = a.lower;
            const double u = n.upper, l = n.lower;
            if (r.upper) move(n.upper, a.upper, r.upper_rate, 0, 170);
            for (int k = 0; k < r.reaches; k++) move(n.reach[k], a.reach[k], r.reach_rate, k ? 0 : std::min(jam, n.reach[k]), r.reach);
            if (r.turn) move(n.turn, a.turn, 30, r.crane ? 0 : -90, r.crane ? 180 : 90);
            n.nod += (n.lower - l) - (n.upper - u);
            move(n.nod, a.level, 40, -90, 90);
            if (r.crane) {
                move(n.hoist, a.hoist, .8, 0, 19.5); move(n.swing, a.swing, 25, 0, 105); move(n.feed, a.feed, .6, 0, 2.8); move(n.claws, a.claws, 60, 0, 60);
                n.hangs = 90 - n.lower - n.swing;
            }
            // what the models can stand: tools/rig.py says the same
            double sum = 0; for (int k = 0; k < r.reaches; k++) sum += n.reach[k];
            const auto under = [&](double lift, const char* what) { if (n.lower < lift - .05 && lift - n.lower > least) { least = lift - n.lower; why = what; } };
            under(Least(r.bare, n.slew, sum), "the truck");
            if (b.Hangs() && std::fabs(n.hangs) < 8) under(Least(r.hangs, n.slew, sum), "hanging"); else if (n.swing > .5) under(Least(r.swings, n.slew, sum), "swinging");
            if (r.upper && n.lower > 30 && n.upper < n.lower - 10) under(99, "the upper boom");
            if (r.upper && n.reach[0] > .05 && n.upper < 60) under(98, "reaching too early");
            if (r.crane && n.claws > 16 && n.turn > 140) under(97, "claws and bucket");
            if (!r.crane && r.turn && std::fabs(n.turn) > 1 && n.lower < (std::fabs(n.slew) < 25 ? 8 : 2)) under(96, "the bucket turned");
            if (n.over && n.feed > .05) under(95, "the auger over the truck");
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
        t.said = "";
        w = {}; w.slew = 1; w.reach = 1; w.upper = 1; t.Go(w, 9); CHECK(t.n.slew > 30 && t.n.reach[0] > (r.upper ? .5 : 1));
        CHECK(std::fabs(t.n.reach[0] - t.n.reach[r.reaches - 1]) < .05);
        t.Go({}, 1.5); CHECK(std::fabs(t.n.nod) < .5 && t.b.Still());
        w = {}; w.legs = -1; t.Go(w, 2); CHECK(t.b.Bears() && t.n.leg[0] > .3 && t.said == "Stow the boom before you lift the legs");
        w = {}; w.lower = -1; w.slew = -1; t.Go(w, 60);            // whatever one holds, it never goes through its own truck
        CHECK(t.least < .1);
        w = {}; w.slew = 1; w.lower = -1; t.Go(w, 60); CHECK(t.least < .1);
        if (r.crane) { t.n.chained = true; w = {}; w.stow = true; t.Go(w, .1); CHECK(t.said.rfind("There is a chain on the hook", 0) == 0 && t.asks == 0); t.n.chained = false; t.Go({}, .1); }
        if (r.crane) { const double was = t.n.hoist; t.n.under = true; t.said = ""; w = {}; w.hoist = 1; t.Go(w, 3); CHECK(t.said == "The chain is slack now" && t.n.hoist < was + .02); w.hoist = -1; t.Go(w, 1); CHECK(t.n.hoist <= was); t.n.under = false; w = {}; w.hoist = 1; t.Go(w, 1); CHECK(t.n.hoist > was); w.hoist = -1; t.Go(w, 3); t.Go({}, .5); }
        w = {}; w.stow = true; t.Go(w, 200); CHECK(t.b.Stowed(r, t.n) && t.said == "All stowed. The legs can come up" && t.least < .1);
        w = {}; w.legs = -1; t.Go(w, 4); CHECK(!t.b.Bears() && t.n.leg[0] == 0);
        CHECK(!t.bad); if (t.least >= .1) printf("%s %.1f %s\n", r.item, t.least, t.why);
    }
    {   // a foot sinks: its leg goes after it, as far as it has something left
        Truck t("lp_crane_digger");
        for (double& g : t.ground) g = .88;
        Wish w; w.legs = 1; t.Go(w, 5); CHECK(t.b.Bears() && std::fabs(t.n.leg[0] - .76) < .02);
        t.Go({}, 1);
        const double was = t.n.corner[2];
        for (int i = 0; i < 50; i++) { t.sink[2] += .001; t.Go({}, .1); }
        t.Go({}, 2); CHECK(was - t.n.corner[2] < .006 && t.n.leg[2] > .8 && std::fabs(t.n.leg[0] - .76) < .02);
        t.sink[2] = .3; t.Go({}, 5); CHECK(t.n.leg[2] < .881 && t.b.Bears());
        w = {}; w.legs = -1; t.Go(w, 4); t.Go({}, 1); CHECK(t.n.leg[2] == 0);      // up, it stays up
    }
    {   // the auger: only beside the truck, hangs straight whatever the boom does, and stays put while it is in the ground
        Truck t("lp_crane_digger");
        Wish w; w.legs = 1; t.Go(w, 4);
        w = {}; w.auger = true; t.Go(w, .1); CHECK(t.said == "Lift the boom higher first, or turn it out beside the truck" && !t.b.Hangs());
        w = {}; w.lower = 1; t.Go(w, 4); w = {}; w.slew = 1; t.Go(w, 11);
        w = {}; w.spin = true; t.Go(w, .1); CHECK(t.said == "Swing the auger out first");
        w = {}; w.auger = true; t.Go(w, 6); CHECK(t.b.Hangs() && std::fabs(t.n.hangs) < 1);
        w = {}; w.lower = -1; t.Go(w, 2); t.Go({}, 1); CHECK(std::fabs(t.n.hangs) < 1);
        w = {}; w.feed = 1; t.Go(w, 6); CHECK(t.n.feed < 1.6);
        w = {}; w.spin = true; t.Go(w, .1); CHECK(t.b.Spins());
        t.n.digging = true; w = {}; w.feed = 1; t.Go(w, 12); CHECK(t.n.feed > 2.7);
        const double at = t.n.slew; w = {}; w.slew = 1; t.Go(w, 2); CHECK(t.n.slew == at && t.said == "The auger is in the ground: bring it up first");
        w = {}; w.auger = true; t.Go(w, .1); CHECK(t.said == "Bring the auger out of the ground first");
        w = {}; w.feed = -1; t.Go(w, 6); t.n.digging = false;
        w = {}; w.lower = 1; t.Go(w, 2); w = {}; w.slew = -1; t.Go(w, 20); CHECK(t.n.slew >= 40 && t.said == "The auger would hit the truck. Lift the boom, or put it back");
        w = {}; w.auger = true; t.Go(w, 1); CHECK(t.b.Hangs() && t.said == "Lift the boom higher first, or turn it out beside the truck");
        w = {}; w.slew = 1; t.Go(w, 5); w = {}; w.auger = true; t.Go(w, 6); CHECK(!t.b.Hangs() && t.n.swing < .5);
        t.n.digging = false; t.n.over = true; w = {}; w.slew = 1; t.Go(w, 5); w = {}; w.auger = true; t.Go(w, 6); w = {}; w.feed = 1; t.Go(w, 3); CHECK(t.b.Hangs() && t.n.feed < .05 && t.said == "The auger is over the truck");
        t.n.over = false; w = {}; w.auger = true; t.Go(w, 6); CHECK(!t.b.Hangs() && t.least < .1); if (t.least >= .1) printf("auger: %.1f %s\n", t.least, t.why);
        w = {}; w.claws = true; t.Go(w, 2); CHECK(t.n.claws > 58); t.Go(w, 2); CHECK(t.n.claws < 1);
    }
    {   // on a slope: the high corners go slower
        Truck t("lp_bucket_truck");
        t.n.high[0] = t.n.high[1] = .05;
        Wish w; w.legs = 1; t.Go(w, .5); CHECK(t.n.leg[0] < t.n.leg[2] * .5);
    }
    {   // on real ground: the feet of the high side wait where they are, however long one holds the key
        const Rig& r = *RigOf("lp_bucket_crane");
        for (double steep : { 0., .15, .3, .55 }) {                // m from the front feet's ground down to the rear ones'
            Read n; Boom b; Wish w; w.legs = 1;
            const double g[LEGS] = { steep, steep, 0, 0 };
            double pitch = 0;
            for (int i = 0; i < 60 * 30; i++) {
                double end[2];                                     // how high the truck is over its front and rear feet: on its wheels, or on the legs
                for (int e = 0; e < 2; e++) end[e] = std::max(g[e * 2] + .47, g[e * 2] + .937 * n.leg[e * 2]);
                pitch = (end[0] - end[1]) / 5.68;
                for (int k = 0; k < LEGS; k++) { n.corner[k] = end[k >> 1]; n.gap[k] = end[k >> 1] - .937 * n.leg[k] - g[k]; n.high[k] = (k < 2 ? .933 : -.96) * pitch; }
                const Ask a = b.Step(r, n, w, DT);
                for (int k = 0; k < LEGS; k++) n.leg[k] = std::clamp(n.leg[k] + a.legs[k] * .3 * DT, 0., .88);
            }
            const double off = std::fabs(std::atan(pitch)) * 57.3;
            Check("a truck on a slope comes up level, or as good as its legs can", b.Bears() && n.gap[0] < .03 && n.gap[2] < .03 && off < (steep < .4 ? .8 : 2.6));
            if (off >= .8) printf("     %.2f m of slope: %.1f degrees are left\n", steep, off);
        }
    }
    {   // opened with the boom out
        Truck t("lp_bucket_crane");
        for (double& l : t.n.leg) l = .4;
        t.n.lower = 40; t.n.slew = 90; t.n.nod = 0;
        Wish w; w.slew = 1; t.Go(w, 2); CHECK(t.n.slew > 95);
        t.n.speed = 2; const double at = t.n.lower; w = {}; w.lower = 1; t.Go(w, 1); CHECK(t.said == "Stop the truck first" && t.n.lower - at < 3);
    }
    {   // whoever pulls whatever levers, for an hour each: nothing goes through anything, and it always finds home again
        unsigned seed = 7; const auto dice = [&](int n) { seed = seed * 1103515245u + 12345u; return (int)(seed >> 16) % n; };
        for (const Rig& r : Rigs()) {
            Truck t(r.item);
            Wish legs; legs.legs = 1; t.Go(legs, 4);
            int homes = 0, tried = 0;
            for (int i = 0; i < 900; i++) {
                Wish w;
                const auto one = [&] { return dice(3) ? 0. : dice(2) ? 1. : -1.; };
                w.slew = one(); w.lower = one(); w.upper = one(); w.reach = one(); w.turn = one(); w.hoist = one(); w.feed = one();
                w.auger = !dice(6); w.claws = !dice(9); w.fine = !dice(30); w.stow = !dice(40);
                t.n.digging = false;
                t.Go(w, 1 + dice(6));
                if (i % 30 == 29) { w = {}; t.Go(w, 1); if (t.b.Stowed(r, t.n)) continue; w.stow = true; t.said = ""; t.Go(w, .1); if (t.said == "Stopped") t.Go(w, .1); w = {}; t.Go(w, 280); tried++; homes += t.b.Stowed(r, t.n); if (!t.b.Stowed(r, t.n)) printf("%s stays out: slew %.1f lower %.1f upper %.1f reach %.2f turn %.1f swing %.1f feed %.2f hoist %.2f: %s\n", r.item, t.n.slew, t.n.lower, t.n.upper, t.n.reach[0], t.n.turn, t.n.swing, t.n.feed, t.n.hoist, t.said.c_str()); }
            }
            Check((std::string(r.item) + " home every time").c_str(), homes == tried && tried > 10);
            Check((std::string(r.item) + " never through itself").c_str(), t.least < .1 && !t.bad);
            if (t.least >= .1) printf("%s: %.2f %s\n", r.item, t.least, t.why);
        }
    }
    {   // it leans on something while it stows: it says so and stops
        Truck t("lp_bucket_crane");
        Wish w; w.legs = 1; t.Go(w, 4); w = {}; w.lower = 1; t.Go(w, 6); w = {}; w.reach = 1; t.Go(w, 3);
        t.jam = .1; t.said = ""; w = {}; w.stow = true; t.Go(w, 60);
        CHECK(t.said.rfind("Something is in the way", 0) == 0 && t.b.Still() && t.n.lower > 10);
        t.jam = 0; t.Go(w, 200); CHECK(t.b.Stowed(t.r, t.n));
    }
    for (const Rig& r : Rigs()) {   // something hangs over the bucket: it stops short of it, and comes down again
        Truck t(r.item);
        Wish w; w.legs = 1; t.Go(w, 4);
        const auto up = [&](double to, double seconds) { for (int i = 0; i < seconds * 60; i++) { t.n.room = (to - t.n.lower) * .1; Wish x; x.lower = to > 0 ? w.lower : 0; t.Go(x, 1 / 60.); } };
        w = {}; w.lower = 1; t.said = ""; up(18, 9);
        CHECK(t.n.lower > 13 && t.n.lower < 17.6 && t.said == "You would bump into something: the boom stops");
        const double at = t.n.lower; up(18, 3); CHECK(t.n.lower < at + .1);
        w.lower = -1; up(18, 2); CHECK(t.n.lower < at - 3);
        w.lower = 1; up(18, 9); CHECK(t.n.lower < 17.6);
        w.lower = 1; up(60, 3); CHECK(t.n.lower > 19);             // it is gone
    }
    for (const Rig& r : Rigs()) {   // the truck leans once one is up there: no longer, but one comes down, from the bucket too
        Truck t(r.item);
        Wish w; w.legs = 1; t.Go(w, 4);
        w = {}; w.lower = 1; t.Go(w, 8);
        if (r.upper) { w = {}; w.upper = 1; t.Go(w, 20); }
        w = {}; w.slew = 1; t.Go(w, 5); w = {}; w.reach = 1; t.Go(w, 20);
        const double high = t.n.lower, far = t.n.reach[0];
        t.n.off = 8; t.said = ""; w = {}; w.reach = .01; t.Go(w, 1); CHECK(t.said.empty());
        if (r.crane) { t.n.chained = true; t.Go(w, 1); CHECK(t.said.rfind("The truck leans", 0) == 0); t.n.chained = false; }
        t.n.off = 11; w = {}; w.reach = 1; t.said = ""; t.Go(w, 2); CHECK(t.n.reach[0] < far + .06); t.Go({}, 3);
        w = {}; w.lower = -1; t.Go(w, 2); CHECK(t.n.lower > high - 1 && t.said == "The truck leans: make the boom short before you let it down");
        w = {}; w.reach = -1; t.Go(w, 40); w = {}; w.lower = -1; t.Go(w, 30); CHECK(t.n.reach[0] < .1 && t.n.lower < high - 15);
        w = {}; w.stow = true; t.Go(w, 200); CHECK(t.b.Stowed(r, t.n));
    }
    for (const Rig& r : Rigs()) {   // up against a pole: it stops, backs off, and does not go that way until the lever was let go. No stowing through it either
        Truck t(r.item);
        const auto is = [&](const char* what, bool ok) { Check((std::string(r.item) + " " + what).c_str(), ok); };
        Wish w; w.legs = 1; t.Go(w, 4);
        w = {}; w.lower = 1; t.Go(w, 40 / r.lower_rate);
        t.lag = .85; t.said = ""; w = {}; w.slew = -1; t.Go(w, 4); is("a slow drive is not taken for a pole", t.said.empty() && t.n.slew < -10);
        t.lag = 1; t.wall = std::min(t.n.slew + 15, -8.); w.slew = 1; t.said = ""; t.Go(w, 30 / r.slew_rate + 2);
        is("stops at a pole", t.said == "The boom is up against something" && t.asks == 0 && t.n.slew < t.wall - .1 && t.n.slew > t.wall - 4);
        t.said = ""; const double stood = t.n.slew; t.Go(w, 5); is("stays stopped", t.asks == 0 && std::fabs(t.n.slew - stood) < .5);
        is("and says why again while the lever is held", t.said == "The boom is up against something");
        t.Go({}, 3); t.said = ""; t.Go({}, 5); is("but not once it is let go", t.said.empty());
        t.Go({}, .2); w.slew = -1; t.Go(w, 2); is("goes back the other way", t.n.slew < t.wall - 5);
        w = {}; w.stow = true; t.said = ""; for (int i = 0; i < 300 && t.said != "The boom is up against something"; i++) { t.Go(w, 1); w.stow = false; } t.Go({}, 1); is("stowing gives up at it", t.said == "The boom is up against something" && t.asks == 0 && t.n.slew < t.wall - .5);
        t.wall = 180; t.n.lower = std::min(t.n.lower, 60.); t.roof = t.n.lower + 3; if (r.upper) { t.n.upper = 80; t.n.nod = 0; } w = {}; w.lower = 1; t.said = ""; t.Go(w, 4); is("stops under something", t.said.rfind("The boom does not get any further", 0) == 0 && t.lifts == 0);
        t.roof = 99; t.Go({}, .2); w = {}; w.stow = true; t.Go(w, 200); is("and stows once it is clear", t.b.Stowed(r, t.n));
    }
    {   // the limits are those the models were made with
        std::string text, why; base::Data d;
        if (base::ReadFile("build/lines_power/lines_power_models/figures.toml", &text) && base::Parse(text, &d, &why)) for (const Rig& r : Rigs()) {
            const base::Table* g = d.One(std::string(r.item + 3) + ".guard");
            const auto same = [&](const char* key, const Rows& rows) {
                const base::Value* v = g ? g->Find(key) : nullptr;
                const base::Array* a = v ? std::get_if<base::Array>(&v->v) : nullptr;
                bool ok = (a ? a->size() : 0) == rows.size();
                for (size_t i = 0; ok && a && i < a->size(); i++) {
                    const base::Array& q = std::get<base::Array>((*a)[i].v); const auto num = [&](size_t k) { return std::get<double>(q[k].v); };
                    ok = num(0) == rows[i].turned && num(q.size() - 1) == rows[i].lift && (q.size() == 2 ? 0 : num(1)) == rows[i].out;
                }
                Check((std::string(r.item) + " " + key).c_str(), ok);
            };
            same("lower_min", r.bare); same("auger_swing", r.swings); same("auger_hang", r.hangs);
        }
    }
    return Done();
}
