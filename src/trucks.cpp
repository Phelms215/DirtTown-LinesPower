#include "trucks.h"
#include "bucket.h"
#include "host.h"
#include "loads.h"
#include "line/room.h"
#include "tags.h"
#include "game/chain.h"
#include "game/hold.h"
#include "poles.h"
#include <algorithm>
#include <cmath>
#include <cstring>

using namespace host;
namespace trucks {
constexpr double AHEAD = .06;                                     // m: it cuts that far under its point, which is solid to the game
constexpr double BACK = .30;                                       // m3 a second that are pushed back into a hole
constexpr double LEG_X = 1.28, LEG_Z[2] = { .7, -4.98 };
static double Gap(const machine::Part& chassis, int i, double out) {      // m from a foot down to the ground: it leans out as it goes down, as tools/trucks.py has it
    const double side = LEG_X + .35 * out, pad[3] = { i & 1 ? -side : side, .47 - .937 * out, LEG_Z[i >> 1] };
    double w[3];
    machine::Place(chassis, pad, w);
    const double g = game::Ground(site, w[0], w[2]);
    return std::isfinite(g) ? w[1] - g : 9;
}
static const char* const LEGS[4] = { "leg_fl", "leg_fr", "leg_rl", "leg_rr" };
static const char* const REACH[4] = { "reach_a", "reach_b", "reach_c", "reach_d" };
static std::vector<Truck> all;
static int hook_line = -1;
static std::vector<int> hard;                                      // materials no auger gets through

std::vector<Truck>& All() { return all; }
static std::map<uint32_t, Dug> were;
std::map<uint32_t, Dug> Holes() {
    std::map<uint32_t, Dug> h = were;
    for (const Truck& t : all) if (t.dug || t.hole.carries > 0) h[t.id] = { t.hole, t.top };
    return h;
}
void Open(const std::map<uint32_t, Dug>& was) {
    were = was;
    all.clear(); hard.clear();
    hook_line = Model("lp_hook_line.mesh");
    for (const char* name : { "bedrock", "rock", "stone", "concrete", "asphalt", "granite", "limestone" }) if (const int n = game::Material(site, name); n >= 0) hard.push_back(n);
}
static void Find() {
    std::vector<Truck> now;
    for (const tags::Thing& g : tags::All()) {
        const boom::Rig* rig = boom::RigOf(g.item.c_str());
        if (!rig) continue;
        const auto was = std::find_if(all.begin(), all.end(), [&](const Truck& t) { return t.id == g.id; });
        Truck t;
        if (was != all.end()) t = *was;
        else if (const auto h = were.find(g.id); h != were.end()) { t.hole = h->second.hole; t.top = h->second.top; t.dug = true; were.erase(h); }
        t.m = g.m; t.id = g.id; t.rig = rig; t.figures = rig->item + 3;
        now.push_back(t);
    }
    all = std::move(now);
}
static double J(const Truck& t, const char* name) { double v; return machine::Joint(t.m, name, &v) ? v : 0; }
static double Nod(uintptr_t m, const char* body) {                 // degrees it is turned about its own left side: its front goes down
    machine::Part p;
    return machine::Body(m, body, &p) ? std::atan2(-p.forward[1], p.up[1]) * 180 / base::PI : 0;
}
// The air round the head of whoever stands in t's bucket
struct Solid { std::string body; double at[3], half[3]; };
static const std::vector<Solid>& Solids(const std::string& what) {
    static std::map<std::string, std::vector<Solid>> known;
    const auto [i, fresh_] = known.try_emplace(what);
    if (fresh_) for (int k = 1;; k++) {
        const Point &p = host::At(what.c_str(), Says("solid_%d", k).c_str()), &h = host::At(what.c_str(), Says("solid_%d_half", k).c_str());
        if (!p.there || !h.there) break;
        i->second.push_back({ p.body, { p.at[0], p.at[1], p.at[2] }, { h.at[0], h.at[1], h.at[2] } });
    }
    return i->second;
}
static double Room(const Truck& t) {
    double least = 9;
    if (bucket::Aboard() != &t) return least;
    const double feet[3] = { me[0], me[1] - .95, me[2] };
    for (const tags::Thing& o : tags::All()) {
        if (o.m == t.m || o.item.size() < 4 || std::hypot(o.at[0] - me[0], o.at[2] - me[2]) > 24) continue;
        machine::Part part;
        const std::string* body = nullptr;
        for (const Solid& s : Solids(o.item.substr(3))) {
            if ((!body || *body != s.body) && !machine::Body(o.m, s.body.c_str(), &part)) continue;
            body = &s.body;
            room::Box b;
            machine::Place(part, s.at, b.at);
            for (int k = 0; k < 3; k++) { b.half[k] = s.half[k]; b.left[k] = part.left[k]; b.up[k] = part.up[k]; b.front[k] = part.forward[k]; }
            least = std::min(least, room::Left(feet, b));
        }
    }
    return least;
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
    r.speed = machine::Speed(t.m); r.room = Room(t);
    r.over = r.rests = r.chained = r.under = false; r.away = 0;
    if (double p[3]; g.crane && World(t.m, host::At(t.figures, "hook"), p)) { const double y = game::Ground(site, p[0], p[2]); r.rests = std::isfinite(y) && p[1] < y + .12; game::Chain h; r.chained = game::ChainAt(site, p, .4, &h); r.under = r.chained && p[1] < h.other[1] - .2; }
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
        for (int i = 0; i < 4; i++) { const double q[3] = { i & 1 ? -LEG_X : LEG_X, .5, LEG_Z[i >> 1] }; double w[3]; machine::Place(c, q, w); r.corner[i] = w[1]; r.leg[i] = J(t, LEGS[i]); r.gap[i] = Gap(c, i, r.leg[i]); r.high[i] = ((i & 1 ? -LEG_X : LEG_X) * c.left[1] + (LEG_Z[i >> 1] + 2.1) * c.forward[1]) / 3; }
    }
}
void Ask(uint32_t id, const boom::Wish& w, bool fills) { for (Truck& t : all) if (t.id == id) { t.asked = w; t.asked_fills = fills; t.asked_at = ticks; } }
static bool Idle(const boom::Wish& w) { return !w.legs && !w.slew && !w.lower && !w.upper && !w.reach && !w.turn && !w.hoist && !w.feed && !w.winch && !w.fine && !w.stow && !w.auger && !w.spin && !w.claws; }
bool Theirs(const Truck& t) { return machine::Driven(site) == t.m || (bucket::Works(t) && (!Idle(bucket::Levers(t)) || bucket::Lever("push the dirt back in"))); }
static bool Hired(const Truck& t) { return t.asked_at && ticks - t.asked_at <= 2 && !Theirs(t); }
static boom::Wish Cab(const Truck& t) {                            // what whoever sits in it asks, or stands in its bucket, or has the remote control
    boom::Wish w;
    if (Hired(t)) return t.asked;
    if (!machine::Occupied(t.m)) return bucket::Works(t) ? bucket::Levers(t) : w;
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
    if (Traces() && (std::fabs(a.slew) + std::fabs(a.lower) + std::fabs(a.upper) + std::fabs(a.reach[0]) > .02) && ticks % 20 == 0) ml->Log(MOD, "boom %u slew %.1f %+.2f lower %.1f %+.2f upper %.1f reach %.2f %+.2f leans %.1f room %.2f", t.id, t.read.slew, a.slew, t.read.lower, a.lower, t.read.upper, t.read.reach[0], a.reach[0], t.read.off, t.read.room);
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

// What hangs on the hook comes off from the cab: a pole's eye is seven metres up once it stands. Only when nothing hangs on it any more
constexpr double SLACK = 1200;                                     // N the hook may still carry: the chain itself
static void Unhooks(const Truck& t) {
    if (!t.rig->crane || !(machine::Occupied(t.m) ? machine::Pressed(t.m, "unhook") : bucket::Works(t) && unhook_pressed)) return;
    double at[3];
    game::Chain c;
    const bool there = World(t.m, host::At(t.figures, "hook"), at) && game::ChainAt(site, at, .6, &c);
    ml->Log(MOD, "hook at %.2f %.2f %.2f: chain %u, pull %.0f N", at[0], at[1], at[2], c.id, loads::Pull(c.id));
    if (!there) { SayNear(t.at, "There is no chain on the hook"); return; }
    if (loads::Pull(c.id) > SLACK) { SayNear(t.at, t.read.under ? "The chain is tight. Let the hook up a little" : "Something hangs on it. Let the hook down until the rope is slack"); return; }
    SayNear(t.at, game::ChainOff(site, c.id) ? "The hook is open. The chain is off" : "The hook does not open");
}

// ---- the hole
static bool Tip(const Truck& t, double out[3]) { return World(t.m, host::At(t.figures, "auger_tip"), out); }
static void Digs(Truck& t, bool fills) {
    double tip[3];
    if (!t.rig->crane || !Tip(t, tip)) return;
    const bool in_own = t.dug && auger::Same(t.hole, tip[0], tip[2]);
    const double top = in_own ? t.top : game::Ground(site, tip[0], tip[2]);      // of the ground there, before it was dug
    t.read.digging = t.boom.Hangs() && std::isfinite(top) && tip[1] < top - .08;
    if (t.boom.Spins() && std::isfinite(top) && tip[1] < top + AHEAD && ticks % 3 == 0) {
        if (!in_own) {
            const double carries = t.hole.carries;
            const int stuff = t.hole.stuff;
            t.hole = {}; t.hole.carries = carries; t.hole.stuff = stuff; t.top = top; t.hole.x = tip[0]; t.hole.z = tip[2]; t.hole.level = auger::Level(land, tip[0], tip[2]);
            t.dug = std::isfinite(t.hole.level); t.told = 0;
            if (!t.dug) return;
        }
        const auger::Bite b = auger::Cut(land, t.hole, tip[1] - AHEAD, hard, .05);
        if (b.hard >= 0 || b.bottom) {
            if ((t.stopped += .05) > 1.5) { SayNear(t.at, b.bottom ? "It gets no deeper here" : "The auger meets something hard. Try a little beside it"); t.stopped = -4; }
        } else if (b.m3 > 0) t.stopped = 0;
        const double deep = t.top - tip[1];
        if (deep >= t.told + .5) { t.told = std::floor(deep * 2) / 2; SayNear(t.at, Says("%.1f m deep", t.told)); }
    }
    if (t.hole.carries > 0 && ticks % 6 == 0) auger::Throw(land, t.hole, std::max(.02, t.hole.carries * .1));
    if (!fills || ticks % 6) return;
    if (t.read.digging) { if (ticks % 90 == 0) SayNear(t.at, "Bring the auger out of the hole first"); return; }
    // round the pole that stands in a hole near the end of the boom, whoever dug that. Else into its own
    double head[3];
    poles::Pole* p = World(t.m, host::At(t.figures, "line_sheave"), head) ? poles::Near(head[0], head[2], 4.5) : nullptr;
    if (p && p->look.in && !p->state.firm) {
        auger::Hole h;
        h.x = p->at[0]; h.z = p->at[2]; h.level = auger::Level(land, h.x, h.z);
        if (!poles::Grip(*p)) { if (ticks % 90 == 0) SayNear(t.at, pole::Says(p->look, false)); return; }
        if (std::isfinite(h.level) && auger::Back(land, h, BACK / 10) < 1e-6 && ticks % 90 == 0) SayNear(t.at, "There is no dirt left round the hole. Bring some more");
        return;
    }
    if (p && p->state.firm && t.dug && auger::Same(t.hole, p->at[0], p->at[2])) { if (ticks % 90 == 0) SayNear(t.at, "The pole stands firm"); return; }
    if (!t.dug) { if (ticks % 90 == 0) SayNear(t.at, "There is no hole to fill in at the end of the boom"); return; }
    if (auger::Back(land, t.hole, BACK / 10) < 1e-6 && ticks % 90 == 0) SayNear(t.at, "There is nothing left to push back in");
}
static void Hits(Truck& t) {                                       // it ran into a pole
    const double lost = std::fabs(t.was_speed) - std::fabs(t.read.speed);
    t.was_speed = t.read.speed;
    if (lost < 1.5) return;
    if (const poles::Pole* p = poles::Near(t.at[0], t.at[2], 8)) poles::Knock(p->at, lost * 2);
}
// The game sets whoever gets out down under a truck that stands high on its legs, and there they are stuck. They get out at the door
static void GetsOut(Truck& t) {
    const bool in = machine::Driven(site) == t.m, out = foot && (t.sat || t.fresh);
    if (foot || in) t.fresh = false;
    t.sat = in || (t.sat && !foot);
    machine::Part c;
    if (!out || !machine::Body(t.m, "chassis", &c)) return;
    const double d[3] = { me[0] - c.at[0], me[1] - c.at[1], me[2] - c.at[2] };
    const auto along = [&](const float a[3]) { return d[0] * a[0] + d[1] * a[1] + d[2] * a[2]; };
    if (std::fabs(along(c.left)) > 1.7 || along(c.forward) > 5.4 || along(c.forward) < -7.2 || along(c.up) > 1.6) return;
    for (const double side : { 2.15, -2.15 }) {
        const double door[3] = { side, 0, 2.2 };
        double p[3];
        machine::Place(c, door, p);
        const double y = game::Ground(site, p[0], p[2]);
        if (!std::isfinite(y) || std::fabs(y - (me[1] - .95)) > 1.2) continue;
        const double feet[3] = { p[0], y + .05, p[2] };
        goods::Go(feet);
        return;
    }
}
static bool tracing = false;
bool Traces() { return tracing; }
void Tick() {

    if (ticks % 15 == 0) Find();
    if (char s[16]; ticks % 60 == 0) tracing = ml->Setting(MOD, "write the trucks' state into the log", s, sizeof s) && s[0] == 'y';
    if (tracing && foot && ticks % 60 == 0) { static char s[4000]; game::NearBodies(site, me, 1.6, s, sizeof s); ml->Log(MOD, "me %.2f %.2f %.2f near %s", me[0], me[1], me[2], s); }
    for (Truck& t : all) {
        Read(t);
        double v = 0;
        const bool fills = t.rig->crane && (Hired(t) ? t.asked_fills : machine::Occupied(t.m) ? machine::Lever(t.m, "fill", &v) && v > .5 : bucket::Works(t) && bucket::Lever("push the dirt back in"));
        Digs(t, fills);
        Unhooks(t);
        boom::Wish w = Cab(t);
        t.asked.fine = t.asked.stow = t.asked.auger = t.asked.spin = t.asked.claws = false;      // those count once
        t.lifts = w.lower > .1 || w.upper > .1 || w.hoist < -.1;
        t.draw = t.line ? w.winch * (t.boom.Slow() ? .45 : 1) : 0;
        t.ask = t.boom.Step(*t.rig, t.read, w, 1 / 60.);
        if (!t.ask.says.empty()) SayNear(t.at, t.ask.says);
        Moves(t);
        if (tracing && t.rig->crane && machine::Occupied(t.m) && ticks % 30 == 0) {
            double p[3] = {};
            Tip(t, p);
            ml->Log(MOD, "tip %.2f %.2f %.2f ground %.2f level %.2f hangs %.1f feed %.2f ask %.2f swing %.2f digging %d spins %d dug %d carries %.3f stopped %.2f bears %d off %.1f", p[0], p[1], p[2], game::Ground(site, p[0], p[2]), t.dug ? t.hole.level : 0., t.read.hangs, t.read.feed, t.ask.feed, t.ask.swing, t.read.digging, t.boom.Spins(), t.dug, t.hole.carries, t.stopped, t.boom.Bears(), t.read.off);
        }
        if (tracing && (ticks < 700 ? ticks % 20 == 0 : ticks % 600 == 0) && t.read.leg[0] > .1) ml->Log(MOD, "legs of %s at tick %u: %.3f %.3f %.3f %.3f asked %.2f %.2f %.2f %.2f, high %.3f %.3f %.3f %.3f, gap %.3f %.3f %.3f %.3f, off %.1f", t.rig->item, ticks, t.read.leg[0], t.read.leg[1], t.read.leg[2], t.read.leg[3], t.ask.legs[0], t.ask.legs[1], t.ask.legs[2], t.ask.legs[3], t.read.corner[0], t.read.corner[1], t.read.corner[2], t.read.corner[3], t.read.gap[0], t.read.gap[1], t.read.gap[2], t.read.gap[3], t.read.off);
        Hits(t);
        GetsOut(t);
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
