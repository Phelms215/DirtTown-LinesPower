#include "crew.h"
#include "../third_party/staff/staff.h"
#include "bucket.h"
#include "fit.h"
#include "line/gang.h"
#include "loads.h"
#include "mains.h"
#include "plan.h"
#include "poles.h"
#include "pots.h"
#include "reels.h"
#include "tags.h"
#include "trucks.h"
#include <algorithm>
#include <cmath>
#include <cstring>

using namespace host;
namespace crew {
using gang::V;
constexpr double AT_HAND = 14, LOOKS = 40;                         // m from the truck that tools and boxes may lie; m the player can point
static const StaffApi* staff = nullptr;
static void Text(char* out, int n, const std::string& s) { if (out && n > 0) { const size_t k = std::min((size_t)n - 1, s.size()); memcpy(out, s.data(), k); out[k] = 0; } }
static V At(const double p[3]) { return { p[0], p[1], p[2] }; }
static double Flat(const double a[3], const V& b) { return std::hypot(a[0] - b.x, a[2] - b.z); }
static trucks::Truck* Of(uint32_t id) { for (trucks::Truck& t : trucks::All()) if (id && t.id == id) return &t; return nullptr; }

struct Real : gang::Site {
    uint32_t job = 0, truck = 0; unsigned seen = 0; bool drill = false; int in_boxes = 0;      // seen: the tick it last looked about for tools
    std::vector<plan::Wanted> poles_wanted, pots_wanted; unsigned planned = 0;
    std::vector<gang::Load> loads_now; std::vector<gang::Arm> arms_now; unsigned loads_at = ~0u, arms_at = ~0u;      // asked several times a tick
    trucks::Truck* T() { return crew::Of(truck); }
    bool Look(gang::Truck* t) override {
        const trucks::Truck* k = T();
        machine::Part c;
        if (!k || !machine::Body(k->m, "chassis", &c)) return false;
        const auto axis = [](const float a[3]) { return V{ a[0], a[1], a[2] }; };
        t->rig = k->rig; t->read = k->read; t->bears = k->boom.Bears(); t->stowed = k->boom.Stowed(*k->rig, k->read); t->still = k->boom.Still(); t->auger = k->boom.Hangs(); t->spins = k->boom.Spins();
        t->at = At(c.at); t->left = axis(c.left); t->up = axis(c.up); t->ahead = axis(c.forward); t->theirs = trucks::Theirs(*k);
        return true;
    }
    void Pull(const boom::Wish& w, bool fills) override { trucks::Ask(truck, w, fills); }
    bool Point(reach::What what, V* at) override {
        static const char* const OF[] = { "hook", "bucket_floor", "auger_tip" };
        const trucks::Truck* k = T(); double p[3];
        if (!k || !World(k->m, host::At(k->figures, OF[what]), p)) return false;
        *at = At(p); return true;
    }
    bool Go(double x, double z, double to) override { return staff->GoTo(job, x, z, 0, to) != 0; }
    int Going(std::string* why) override {
        char s[200] = ""; const int now = staff->Going(job, s, sizeof s); *why = s;
        return now == STAFF_GOES ? gang::GOES : now == STAFF_WAITS ? gang::WAITS : now == STAFF_THERE ? gang::THERE : gang::FAILED;
    }
    void Stand(const V& at, double to, bool floats) override { const double p[3] = { at.x, floats ? at.y : NAN, at.z }; staff->Stand(job, p, to); }
    void Leave() override { staff->Leave(job); }
    void Say(const std::string& s) override { staff->Say(job, s.c_str()); ml->Log(MOD, "worker %u: %s", job, s.c_str()); }
    double Ground(double x, double z) override { return game::Ground(site, x, z); }
    bool Near(const V& at, double within) override { return std::hypot(at.x - me[0], at.y - me[1], at.z - me[2]) < within; }
    V Player() override { return { me[0], me[1] - .95, me[2] }; }
    gang::Pointed Points() override;
    uint32_t Hung(double* n) override { const trucks::Truck* k = T(); uint32_t id = 0; *n = 0; if (k && k->rig->crane) loads::Hooked(k->m, k->figures, &id, n); return id; }
    bool Chain(uint32_t load) override { const trucks::Truck* k = T(); return k && loads::HookOn(k->m, k->figures, load); }
    bool Unchain() override { const trucks::Truck* k = T(); return k && loads::HookOff(k->m, k->figures); }
    void Guide(uint32_t load, const V& to, double to_yaw) override { if (const tags::Thing* t = tags::Of(load)) { const double p[3] = { to.x, to.y, to.z }; loads::Guide(t->m, p, to_yaw + base::PI / 2); } }
    void Plan() { if (planned && ticks - planned < 30) return; planned = ticks; poles_wanted = plan::Wants(layout::POLE); pots_wanted = plan::Wants(layout::TRANSFORMER); }
    std::vector<gang::Hole> Holes() override {
        std::vector<gang::Hole> v; Plan();
        for (const plan::Wanted& w : poles_wanted) {
            gang::Hole h; h.id = w.id; h.yaw = w.yaw; const double level = auger::Level(land, w.at[0], w.at[2]), bottom = game::Ground(site, w.at[0], w.at[2]);
            if (!std::isfinite(level) || !std::isfinite(bottom)) continue;
            h.at = { w.at[0], level, w.at[2] }; h.deep = std::max(0., level - bottom);
            for (const poles::Pole& p : poles::All()) if (Flat(p.at, h.at) < .9 && (p.look.in || p.state.firm)) { h.pole = p.id; h.firm = p.state.firm; h.deep = std::max(h.deep, p.look.deep); }
            v.push_back(h);
        }
        return v;
    }
    std::vector<gang::Load> Loads() override {
        if (loads_at == ticks) return loads_now;
        std::vector<gang::Load>& v = loads_now; v.clear(); loads_at = ticks;
        for (const tags::Thing& g : tags::All()) {
            loads::Lifts l;
            if (!loads::Of(g.id, &l)) continue;
            gang::Load o; o.id = g.id; o.eye = At(l.eye); o.at = At(l.mid); o.ready = l.free; o.title = loads::Title(g.id); if (!o.title.empty()) o.title[0] = (char)tolower(o.title[0]);
            if (g.item == "lp_pole") { const poles::Pole* p = poles::Of(g.id); o.sort = gang::POLE; o.ready &= p && std::fabs(p->up[1]) < .5 && !p->look.in && !p->state.firm && poles::Bare(g.m); }
            else if (g.item == "lp_transformer") { o.sort = gang::POT; o.ready &= !pots::Of(g.id) && !mains::Ruined(g.id); }
            else if (g.item == "lp_pole_bundle") { o.sort = gang::BUNDLE; o.low = reels::Low(g.m); if (machine::Part b; machine::Body(g.m, "thing", &b)) o.yaw = std::atan2(b.forward[0], b.forward[2]); }
            v.push_back(std::move(o));
        }
        return v;
    }
    gang::Stand Pole(uint32_t id) override {
        const poles::Pole* p = poles::Of(id); gang::Stand s;
        if (!p) return s;
        s.there = true; s.in = p->look.in; s.firm = p->state.firm; s.foot = At(p->at); s.up = At(p->up); s.yaw = std::atan2(p->front[0], p->front[2]); s.deep = p->look.deep;
        return s;
    }
    std::vector<gang::Arm> Arms() override {
        static const char* const PINS[3] = { "insulator_1", "insulator_2", "insulator_3" };
        if (arms_at == ticks) return arms_now;
        std::vector<gang::Arm>& v = arms_now; v.clear(); arms_at = ticks; Plan();
        const trucks::Truck* k = T();
        for (const poles::Pole& p : poles::All()) {
            if (!p.state.firm || (k && std::hypot(p.at[0] - k->at[0], p.at[2] - k->at[2]) > gang::ROUND + 30)) continue;
            gang::Arm a; double at[3], eye[3], bolt[2][3]; bool all = true;
            a.pole = p.id; a.yaw = std::atan2(p.front[0], p.front[2]); a.foot = At(p.at); a.pins = plan::Of(p.id) != 0;
            const auto on = fit::Ons().find(p.id);
            for (int i = 0; i < 3; i++) { all &= World(p.m, host::At("pole", PINS[i]), at); a.pin[i] = At(at); a.state[i] = on == fit::Ons().end() ? fit::EMPTY : on->second.pin[i]; }
            if (!all || !pots::Seat(p.id, eye, bolt)) continue;
            a.eye = At(eye); for (int i = 0; i < 2; i++) a.bolt[i] = At(bolt[i]);
            for (const plan::Wanted& w : pots_wanted) a.pot |= Flat(w.at, a.foot) < 1.3;
            if (const pots::Pot* o = pots::On(p.id)) { a.has = o->id; a.tight[0] = o->bolt[0]; a.tight[1] = o->bolt[1]; }
            v.push_back(a);
        }
        return v;
    }
    // ---- tools and boxes: on the bucket's hooks, and round the truck
    std::vector<goods::Lying> Lie(goods::Kind k, double within = AT_HAND) { std::vector<goods::Lying> v; if (const trucks::Truck* t = T()) for (const goods::Lying& l : goods::All(k)) if (std::hypot(l.at[0] - t->at[0], l.at[2] - t->at[2]) < within) v.push_back(l); return v; }
    bucket::Hook* Hanging(goods::Kind k, bucket::Rim* r) { const auto i = bucket::Rims().find(truck); if (i == bucket::Rims().end()) return nullptr; *r = i->second; for (bucket::Hook& h : r->hook) if (h.has && h.t.kind == k) return &h; return nullptr; }
    void Seek() {                                                  // what lies about, once a second
        if (seen && ticks - seen < 60) return;
        seen = ticks; drill = !Lie(goods::DRILL).empty(); in_boxes = 0;
        for (const goods::Kind k : { goods::BOX, goods::BAG }) for (const goods::Lying& l : Lie(k)) in_boxes += Count(l.rock);
        in_boxes += (int)Lie(goods::INSULATOR).size();
    }
    static int Count(size_t rock) { goods::Thing t; return goods::What(rock, &t) ? t.n : 0; }
    bool Drill(bool up) override { bucket::Rim r; if (Hanging(goods::DRILL, &r)) return true; if (up) return false; Seek(); return drill; }
    int Insulators(bool up) override { bucket::Rim r; int n = 0; if (Hanging(goods::BAG, &r)) for (const bucket::Hook& h : r.hook) if (h.has && h.t.kind == goods::BAG) n += h.t.n; if (up) return n; Seek(); return n + in_boxes; }
    bool HangUp(goods::Kind k) {                                   // from the ground beside the truck onto a free hook of the bucket
        bucket::Rim r; if (Hanging(k, &r)) return true;
        int free_ = -1; for (int i = 0; i < bucket::HOOKS; i++) if (!r.hook[i].has) { free_ = i; break; }
        const auto l = Lie(k); goods::Thing t;
        if (free_ < 0 || l.empty() || !goods::What(l[0].rock, &t)) return false;
        goods::Take(l[0].rock); bucket::Hang(truck, free_, t); return true;
    }
    bool Stock(std::string* why) override {
        seen = 0;
        if (!HangUp(goods::DRILL)) { *why = "there is no drill, or no free hook for it on the bucket"; return false; }
        if (!HangUp(goods::BAG)) { *why = "there is no bag to carry insulators up in, or no free hook for it on the bucket"; return false; }
        bucket::Rim r; bucket::Hook* bag = Hanging(goods::BAG, &r); if (!bag) return false;
        const int hook = (int)(bag - r.hook); int have = bag->t.n;
        while (have < goods::FULL) {                               // one box after the other: what was taken changes the numbers of the rest
            const auto boxes = Lie(goods::BOX); const auto ones = Lie(goods::INSULATOR); goods::Thing t;
            if (!boxes.empty() && goods::What(boxes[0].rock, &t) && t.n > 0) {
                const int n = std::min(goods::FULL - have, t.n); const goods::Lying b = boxes[0]; goods::Take(b.rock); have += n;
                if (t.n > n) { const double low[3] = { b.at[0], b.at[1] - .15, b.at[2] }; goods::Put({ goods::BOX, t.n - n }, low, b.yaw); break; }
            } else if (!ones.empty()) { goods::Take(ones[0].rock); have++; }
            else break;
        }
        bucket::Hang(truck, hook, { goods::BAG, have });
        return true;
    }
    bool TakeInsulator() override { bucket::Rim r; if (!Hanging(goods::BAG, &r)) return false; for (int i = 0; i < bucket::HOOKS; i++) if (r.hook[i].has && r.hook[i].t.kind == goods::BAG && r.hook[i].t.n > 0) { bucket::Hang(truck, i, { goods::BAG, r.hook[i].t.n - 1 }); return true; } return false; }
    bool Cutters() override { bucket::Rim r; return Hanging(goods::CUTTERS, &r) || !Lie(goods::CUTTERS, 40).empty(); }
    bool Cut(uint32_t id) override { const tags::Thing* t = tags::Of(id); return t && reels::Cut(t->m); }
    void Pin(uint32_t pole, int i, int state) override { fit::Set(pole, i, state); if (fit::Ready(pole)) ml->Log(MOD, "worker %u: pole %u has its three insulators", job, pole); }
    bool Fits(uint32_t pot, uint32_t pole) override { return pots::Could(pot, pole); }
    bool Bolt(uint32_t pot, uint32_t pole, int i) override { return pots::Bolt(pot, pole, i); }
    bool Lead(uint32_t pole, bool clamp) override { return pots::Lead(pole, clamp); }
};
// What the player looks at: a pole or a load close to that line, else the ground
gang::Pointed Real::Points() {
    gang::Pointed p;
    if (!foot) return p;
    const double c = std::cos(look), d[3] = { ahead[0] * c, std::sin(look), ahead[1] * c }, e[3] = { me[0], me[1] + .55, me[2] };
    double best = .6, far_ = LOOKS;
    for (double s = .6; s < LOOKS; s += .25) { const double x = e[0] + d[0] * s, y = e[1] + d[1] * s, z = e[2] + d[2] * s, g = game::Ground(site, x, z); if (std::isfinite(g) && y <= g) { p.on = true; p.at = { x, g, z }; far_ = s; break; } }
    const auto by = [&](const V& q, uint32_t load, uint32_t pole, double wide) {      // how far the line passes beside that place
        const double w[3] = { q.x - e[0], q.y - e[1], q.z - e[2] }, s = w[0] * d[0] + w[1] * d[1] + w[2] * d[2];
        if (s < .4 || s > far_ + 1.5) return;
        if (const double off = std::hypot(w[0] - d[0] * s, w[1] - d[1] * s, w[2] - d[2] * s) - wide; off < best) { best = off; p.on = true; p.at = q; p.load = load; p.pole = pole; }
    };
    for (const poles::Pole& k : poles::All()) if (k.state.firm && Flat(k.at, { me[0], 0, me[2] }) < LOOKS) for (double h = 1.9; h < 12; h += .25) by({ k.at[0] + k.up[0] * h, k.at[1] + k.up[1] * h, k.at[2] + k.up[2] * h }, 0, k.id, .1);
    for (const gang::Load& l : Loads()) if (std::hypot(l.at.x - me[0], l.at.z - me[2]) < LOOKS) by(l.at, l.id, 0, .5);
    return p;
}

// ---- the three jobs, for Staff
struct One { Real site; std::unique_ptr<gang::Gang> gang; std::string kept; double pace = 1; unsigned since = 0; };
static std::map<uint32_t, One> jobs;
enum { WITH, POLES, GEAR };
static const trucks::Truck* TruckOf(uint64_t m) { for (const trucks::Truck& t : trucks::All()) if (t.m == (uintptr_t)m) return &t; return nullptr; }
static const poles::Pole* Marked() {           // the one the player looks at, or the nearest to them
    Real r; const gang::Pointed p = r.Points();
    if (p.pole) return poles::Of(p.pole);
    const poles::Pole* best = nullptr; double d = 40;
    for (const poles::Pole& k : poles::All()) if (k.state.firm) if (const double f = std::hypot(k.at[0] - me[0], k.at[2] - me[2]); f < d) { d = f; best = &k; }
    return best;
}
template <int KIND> static void Offers(const StaffMachine* m, StaffLine add, void* to) {
    const trucks::Truck* t = site && m ? TruckOf(m->machine) : nullptr;
    if (!t || !t->id) return;
    if constexpr (KIND == WITH) { if (const poles::Pole* p = Marked()) add(to, 0, Says("Work with me at the pole %.0f m from me", std::hypot(p->at[0] - me[0], p->at[2] - me[2])).c_str(), 0); else add(to, 0, "Work with me: come to where I stand", 0); }
    Real r; r.truck = t->id;
    if constexpr (KIND == POLES) if (t->rig->crane && !r.Holes().empty()) add(to, 0, "Set the planned poles", 0);
    if constexpr (KIND == GEAR) if (reach::Has(*t->rig, reach::BUCKET)) for (const gang::Arm& a : r.Arms()) if ((a.pins && (a.state[0] < 2 || a.state[1] < 2 || a.state[2] < 2)) || (a.pot && !a.has)) { add(to, 0, t->rig->crane ? "Hang the planned insulators and transformers" : "Put on the insulators of the planned poles", 0); break; }
}
template <int KIND> static int Start(uint32_t job, int, const char* kept, char* why, int n) {
    StaffWorker w = {};
    const auto no = [&](const std::string& s) { Text(why, n, s); return 0; };
    if (!site || !staff->Worker(job, &w)) return no("the map is not ready yet");
    One one; one.site.job = job; one.pace = w.pace > .1 ? w.pace : 1; one.since = ticks;
    if (kept) { if (!gang::Again(kept, one.pace)) return no("nobody knows any more what this was about"); one.kept = kept; jobs[job] = std::move(one); return 1; }      // the trucks may not be there yet: Step looks for it
    const trucks::Truck* t = TruckOf(w.machine);
    if (!t) return no("that is no line truck");
    one.site.truck = t->id;
    std::string text;
    if constexpr (KIND == POLES) { if (!gang::Sets(one.site, &text)) return no(text); one.gang = std::make_unique<gang::Poles>(one.pace); }
    else if constexpr (KIND == GEAR) { if (!gang::Hangs(*t->rig, one.site, &text)) return no(text); one.gang = std::make_unique<gang::Gear>(one.pace); }
    else { const poles::Pole* p = Marked(); one.gang = std::make_unique<gang::With>(one.pace, p ? At(p->at) : V{ me[0], me[1] - .95, me[2] }, p ? p->id : 0); }
    jobs[job] = std::move(one);
    return 1;
}
static void Step(uint32_t job, double dt) {
    const auto i = jobs.find(job);
    if (i == jobs.end() || !site) return;
    One& o = i->second;
    if (!o.gang) {                                                 // taken up again after a save
        StaffWorker w = {};
        const trucks::Truck* t = staff->Worker(job, &w) ? TruckOf(w.machine) : nullptr;
        if (t && ticks > 480) { o.site.truck = t->id; o.gang = gang::Again(o.kept, o.pace); }      // by then poles, loads and the plan are there
        else if (ticks - o.since > 1800) { jobs.erase(i); staff->End(job, "That truck is not there any more"); }
        return;
    }
    o.gang->Step(dt, o.site);
    if (!o.gang->over) return;
    const std::string text = o.gang->ended;
    jobs.erase(i);
    ml->Log(MOD, "worker %u is done: %s", job, text.c_str());
    staff->End(job, text.c_str());
}
static void Stop(uint32_t job, int) { jobs.erase(job); }
static int Doing(uint32_t job, char* out, int n) { const auto i = jobs.find(job); if (i == jobs.end()) return 0; const One& o = i->second; Text(out, n, o.gang ? o.gang->doing : "gets in"); return o.gang && o.gang->paid; }
static void Keep(uint32_t job, char* out, int n) { const auto i = jobs.find(job); Text(out, n, i == jobs.end() ? "" : i->second.gang ? i->second.gang->Keep() : i->second.kept); }
static void Orders(uint32_t job, StaffLine add, void* to) { const auto i = jobs.find(job); if (i != jobs.end() && i->second.gang && site) for (const gang::Line& l : i->second.gang->Orders(i->second.site)) add(to, l.choice, l.text.c_str(), 0); }
static void Told(uint32_t job, int choice) { const auto i = jobs.find(job); if (i != jobs.end() && i->second.gang && site) i->second.gang->Told(choice, i->second.site); }

void Tick() {
    static bool told = false;
    static int tries = 0;
    if (told || tries > 20 || ticks % 60) return;
    tries++;                                                       // it may come after us
    staff = StaffBind();
    if (!staff) return;
    told = true;
    if (staff->version < 2) { ml->Log(MOD, "no hired workers on the line trucks: that takes Staff 0.3.0 or newer"); return; }
    StaffKind k = {};
    k.size = sizeof k; k.mod = MOD; k.needs = STAFF_WITH_MACHINE; k.Step = Step; k.Stop = Stop; k.Doing = Doing; k.Keep = Keep; k.Orders = Orders; k.Told = Told;
    k.name = "work_with_me"; k.Offers = Offers<WITH>; k.Start = Start<WITH>; int n = staff->Know(&k);
    k.name = "set_poles"; k.Offers = Offers<POLES>; k.Start = Start<POLES>; n += staff->Know(&k);
    k.name = "hang_gear"; k.Offers = Offers<GEAR>; k.Start = Start<GEAR>; n += staff->Know(&k);
    ml->Log(MOD, "%d of 3 jobs for hired workers on the line trucks", n);
}
void Close() { for (auto& [id, o] : jobs) if (o.gang) { o.kept = o.gang->Keep(); o.gang.reset(); } }      // Staff may write its save only after this, and ends them itself
}
