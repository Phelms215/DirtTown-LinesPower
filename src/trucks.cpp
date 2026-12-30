#include "trucks.h"
#include "host.h"
#include "poles.h"
#include <algorithm>
#include <cmath>
#include <cstring>

using namespace host;
namespace trucks {
constexpr double AHEAD = .06;                                     // m: it cuts that far under its point, which is solid to the game
constexpr double BACK = .30;                                       // m3 a second that are pushed back into a hole
constexpr double LEG_X = 1.28, LEG_Z[2] = { .7, -4.98 };
static const char* const LEGS[4] = { "leg_fl", "leg_fr", "leg_rl", "leg_rr" };
static const char* const REACH[4] = { "reach_a", "reach_b", "reach_c", "reach_d" };
static std::vector<Truck> all;
static uint32_t next = 1;
static int hook_line = -1;
static std::vector<int> hard;                                      // materials no auger gets through

std::vector<Truck>& All() { return all; }
void Open() {
    all.clear(); next = 1; hard.clear();
    hook_line = Model("lp_hook_line.mesh");
    for (const char* name : { "bedrock", "rock", "stone", "concrete", "asphalt", "granite", "limestone" }) if (const int n = game::Material(site, name); n >= 0) hard.push_back(n);
}
static void Find() {
    std::vector<Truck> now;
    for (size_t i = 0; i < machine::Count(site); i++) {
        const uintptr_t m = machine::Get(site, i);
        const boom::Rig* rig = nullptr;
        for (const boom::Rig& r : boom::Rigs()) if (machine::Is(m, r.item)) rig = &r;
        if (!rig) continue;
        const auto was = std::find_if(all.begin(), all.end(), [&](const Truck& t) { return t.m == m && t.rig == rig; });
        Truck t;
        if (was != all.end()) t = *was; else { t.m = m; t.id = next++; t.rig = rig; t.figures = rig->item + 3; }
        now.push_back(t);
    }
    all = std::move(now);
}
static double J(const Truck& t, const char* name) { double v; return machine::Joint(t.m, name, &v) ? v : 0; }
static double Nod(uintptr_t m, const char* body) {                 // degrees it is turned about its own left side: its front goes down
    machine::Part p;
    return machine::Body(m, body, &p) ? std::atan2(-p.forward[1], p.up[1]) * 180 / base::PI : 0;
}
static void Read(Truck& t) {
    boom::Read& r = t.read;
    const boom::Rig& g = *t.rig;
    machine::Part c;
    game::Where(t.m, t.at);
    r.slew = J(t, "slew"); r.lower = J(t, "lower"); r.upper = g.upper ? J(t, "upper") : 0; r.turn = g.turn ? J(t, "turn") : 0;
    for (int i = 0; i < g.reaches; i++) r.reach[i] = J(t, g.reaches == 1 ? "reach" : REACH[i]);
    if (g.crane) { r.hoist = J(t, "hoist"); r.swing = J(t, "auger_swing"); r.feed = J(t, "auger_feed"); r.claws = J(t, "claw_l"); r.hangs = 90 - Nod(t.m, "mast"); }
    r.nod = Nod(t.m, g.upper ? "basket" : "head");
    r.speed = machine::Speed(t.m);
    r.over = false; r.away = 0;
    if (machine::Body(t.m, "chassis", &c)) {
        const auto of = [&](const double p[3], int k) {            // a point as the truck sees it
            const double d[3] = { p[0] - c.at[0], p[1] - c.at[1], p[2] - c.at[2] };
            const float* a = k == 0 ? c.left : c.forward;
            return d[0] * a[0] + d[1] * a[1] + d[2] * a[2];
        };
        double p[3];
        if (g.crane && World(t.m, host::At(t.figures, "auger_tip"), p)) { const double x = of(p, 0), z = of(p, 2); r.over = std::fabs(x) < 1.9 && z > -6.6 && z < 5.6; }
        if (World(t.m, host::At(t.figures, "bucket_floor"), p)) r.away = std::hypot(of(p, 0), of(p, 2) - (g.limit > 0 ? -4.2 : g.crane ? -.55 : -.7));
        r.off = std::acos(std::clamp((double)c.up[1], -1., 1.)) * 180 / base::PI;
        for (int i = 0; i < 4; i++) { r.leg[i] = J(t, LEGS[i]); r.high[i] = ((i & 1 ? -LEG_X : LEG_X) * c.left[1] + (LEG_Z[i >> 1] + 2.1) * c.forward[1]) / 3; }
    }
}
static boom::Wish Cab(const Truck& t) {                            // what whoever sits in it asks
    boom::Wish w;
    if (!machine::Occupied(t.m)) return w;
    const auto lever = [&](const char* name) { double v; return machine::Lever(t.m, name, &v) ? v : 0; };
    w.legs = lever("legs"); w.slew = lever("slew"); w.lower = lever("lower"); w.reach = lever("reach");
    if (t.rig->upper) w.upper = lever("upper");
    if (t.rig->turn) w.turn = lever("turn");
    w.fine = machine::Pressed(t.m, "fine"); w.stow = machine::Pressed(t.m, "stow");
    if (t.rig->crane) {
        w.hoist = lever("hoist"); w.winch = lever("winch"); w.feed = lever("feed");
        w.auger = machine::Pressed(t.m, "auger"); w.spin = machine::Pressed(t.m, "spin"); w.claws = machine::Pressed(t.m, "claws");
    }
    return w;
}
static void Moves(const Truck& t) {
    const boom::Ask& a = t.ask;
    const boom::Rig& g = *t.rig;
    const auto ram = [&](const char* name, double v) { machine::Ram(t.m, name, (float)v); };
    static const char* const LEG_RAMS[4] = { "leg_fl_ram", "leg_fr_ram", "leg_rl_ram", "leg_rr_ram" };
    static const char* const REACH_RAMS[4] = { "reach_a_ram", "reach_b_ram", "reach_c_ram", "reach_d_ram" };
    for (int i = 0; i < 4; i++) ram(LEG_RAMS[i], a.legs[i]);
    ram("slew_ram", a.slew); ram("lower_ram", a.lower); ram("level_ram", a.level);
    if (g.upper) ram("upper_ram", a.upper);
    if (g.turn) ram("turn_ram", a.turn);
    for (int i = 0; i < g.reaches; i++) ram(g.reaches == 1 ? "reach_ram" : REACH_RAMS[i], a.reach[i]);
    if (!g.crane) return;
    ram("hoist_ram", a.hoist); ram("auger_swing_ram", a.swing); ram("auger_feed_ram", a.feed); ram("spin_ram", a.spin);
    ram("claw_l_ram", a.claws); ram("claw_r_ram", a.claws); ram("winch_ram", a.winch);
}

// ---- the hole
static bool Tip(const Truck& t, double out[3]) { return World(t.m, host::At(t.figures, "auger_tip"), out); }
static void Digs(Truck& t, bool fills) {
    double tip[3];
    if (!t.rig->crane || !Tip(t, tip)) return;
    const bool in_own = t.dug && auger::Same(t.hole, tip[0], tip[2]);
    const double level = in_own ? t.hole.level : game::Ground(site, tip[0], tip[2]);
    t.read.digging = t.boom.Hangs() && std::isfinite(level) && tip[1] < level - .08;
    if (t.boom.Spins() && std::isfinite(level) && tip[1] < level + AHEAD && ticks % 3 == 0) {
        if (!in_own) {
            t.hole = {}; t.hole.x = tip[0]; t.hole.z = tip[2]; t.hole.level = auger::Level(land, tip[0], tip[2]);
            t.dug = std::isfinite(t.hole.level); t.told = 0;
            if (!t.dug) return;
        }
        const auger::Bite b = auger::Cut(land, t.hole, tip[1] - AHEAD, hard, .05);
        if (b.hard >= 0 || b.bottom) {
            if ((t.stopped += .05) > 1.5) { SayNear(t.at, b.bottom ? "It gets no deeper here" : "The auger meets something hard. Try a little beside it"); t.stopped = -4; }
        } else if (b.m3 > 0) t.stopped = 0;
        const double deep = t.hole.level - tip[1];
        if (deep >= t.told + .5) { t.told = std::floor(deep * 2) / 2; SayNear(t.at, Says("%.1f m deep", t.told)); }
    }
    if (t.hole.carries > 0 && ticks % 6 == 0) auger::Throw(land, t.hole, std::max(.02, t.hole.carries * .1));
    if (!fills || ticks % 6) return;
    if (!t.dug) { if (ticks % 90 == 0) SayNear(t.at, "It has dug no hole here"); return; }
    if (t.read.digging) { if (ticks % 90 == 0) SayNear(t.at, "Bring the auger out of the hole first"); return; }
    if (auger::Back(land, t.hole, BACK / 10) < 1e-6 && ticks % 90 == 0) SayNear(t.at, "There is nothing left to push back in");
}
static void Hits(Truck& t) {                                       // it ran into a pole
    const double lost = std::fabs(t.was_speed) - std::fabs(t.read.speed);
    t.was_speed = t.read.speed;
    if (lost < 1.5) return;
    if (const poles::Pole* p = poles::Near(t.at[0], t.at[2], 8)) poles::Knock(p->at, lost * 2);
}
void Tick() {
    if (ticks % 15 == 0) Find();
    for (Truck& t : all) {
        Read(t);
        double v = 0;
        const bool fills = t.rig->crane && machine::Occupied(t.m) && machine::Lever(t.m, "fill", &v) && v > .5;
        Digs(t, fills);
        t.ask = t.boom.Step(*t.rig, t.read, Cab(t), 1 / 60.);
        if (!t.ask.says.empty()) SayNear(t.at, t.ask.says);
        Moves(t);
        Hits(t);
    }
}
void Draw() {
    for (const Truck& t : all) {
        if (!t.rig->crane || std::hypot(t.at[0] - me[0], t.at[2] - me[2]) > 250) continue;
        double p[5][3];
        int n = 0;
        for (const char* name : { "line_drum", "line_roller", "line_sheave", "line_end", "hook_top" }) n += World(t.m, host::At(t.figures, name), p[n]);
        if (n < 5) continue;
        for (int i = 0; i + 1 < n; i++) if (i != 2 || true) DrawBar(hook_line, p[i], p[i + 1], .011);
    }
}
}
