#include "loads.h"
#include "bucket.h"
#include "game/chain.h"
#include "game/hold.h"
#include "host.h"
#include "line/steady.h"
#include "poles.h"
#include "tags.h"
#include "trucks.h"
#include "work.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <initializer_list>
#include <map>
#include <set>

using namespace host;
namespace loads {
struct Kind { const char *item, *title; double kg, mass[3], from[3], to[3]; std::initializer_list<const double*> eyes; };      // as the items' files have them; the box it fills
static const double POLE[][3] = {                                  // its three rings, then the same places at its other sides, where a chain goes round it
    { 0, .347, 4 }, { 0, .363, 0 }, { 0, .383, -4.6 }, { .182, .165, 4 }, { .198, .165, 0 }, { .218, .165, -4.6 },
    { -.182, .165, 4 }, { -.198, .165, 0 }, { -.218, .165, -4.6 }, { 0, -.017, 4 }, { 0, -.033, 0 }, { 0, -.053, -4.6 } }, REEL[] = { 0, 2.02, 0 }, POT[] = { 0, 1.42, 0 },
    SUPPLY[] = { 1.2, 2.1, 0 }, GENERATOR[] = { 0, 1.46, .62 };
// The bundle lies on any of its sides, and the game puts a chain only on what one sees from where one stands. So it has places all round it, three along it
static const double BUNDLE[][3] = {
    { 0, .939, 0 }, { 0, .939, 1.2 }, { 0, .939, -1.2 }, { .574, .5345, 0 }, { .574, .5345, 1.2 }, { .574, .5345, -1.2 },
    { -.574, .5345, 0 }, { -.574, .5345, 1.2 }, { -.574, .5345, -1.2 }, { 0, .13, 0 }, { 0, .13, 1.2 }, { 0, .13, -1.2 } };
static const double                                                // the sections of a tower: the lifting eye, then the four places where one is tied down
    STEEL_BASE[][3] = { { 0, 1.29, 4.16 }, { 1.052, 0.3275, 2.1 }, { 1.177, 0.2025, -0.9 }, { -1.052, 0.3275, 2.1 }, { -1.177, 0.2025, -0.9 } },
    STEEL_MIDDLE[][3] = { { 0, 1.04, 3.56 }, { 0.795, 0.335, 1.5 }, { 0.925, 0.205, -1.5 }, { -0.795, 0.335, 1.5 }, { -0.925, 0.205, -1.5 } },
    STEEL_TOP[][3] = { { 0, 0.78, 3.06 }, { 0.565, 0.305, 1.25 }, { 0.675, 0.195, -1.25 }, { -0.565, 0.305, 1.25 }, { -0.675, 0.195, -1.25 } },
    STEEL_ARM[][3] = { { 0, 1.93, 0.2 }, { 0, 0.055, 1 }, { 0, 0.055, -1 }, { 0, 0.88, 1 }, { 0, 0.88, -1 } };
static const double HV_SOURCE[] = { 0.8, 2.7, 0 }, HV_SWITCH[] = { 0.8, 2.7, 0 }, HV_BREAKER[] = { 0.8, 2.12, 0 }, HV_TRANSFORMER[] = { 0.5, 3.62, 0.04 }, HV_FRAME[] = { 0, 9.78, 0 }, HV_BUS[] = { 0.8, 2.76, 0 }, HV_HOUSE[] = { 0, 3.03, 0 }, HV_REEL[] = { 0, 2.02, 0 },
    PLANT_GEAR[] = { 0, 2.58, 0 }, PLANT_POT[] = { 0, 2.22, 0 }, PLANT_FRAME[] = { .45, 7.4, 0 }, ROAD_LIGHT[] = { -.17, 1.9, 0 };
static const Kind KINDS[] = {
    { "lp_pole", "Wood pole", 450, { 0, .175, 0 }, { -.15, .02, -5.2 }, { .15, .33, 6.8 }, { POLE[0], POLE[1], POLE[2], POLE[3], POLE[4], POLE[5], POLE[6], POLE[7], POLE[8], POLE[9], POLE[10], POLE[11] } },
    { "lp_big_reel", "Big reel", 640, { 0, 1.02, 0 }, { -.62, .02, -.95 }, { .62, 2, .95 }, { REEL } },
    { "lp_transformer", "Transformer", 250, { 0, .47, 0 }, { -.3, 0, -.3 }, { .3, 1.2, .3 }, { POT } },
    { "lp_pole_bundle", "Bundle of poles", 2740, { 0, .5345, 0 }, { -.5, .2, -5.9 }, { .5, .86, 5.9 }, { BUNDLE[0], BUNDLE[1], BUNDLE[2], BUNDLE[3], BUNDLE[4], BUNDLE[5], BUNDLE[6], BUNDLE[7], BUNDLE[8], BUNDLE[9], BUNDLE[10], BUNDLE[11] } },
    { "lp_supply", "Grid supply", 2200, { 0, .9, 0 }, { -1.3, 0, -.9 }, { 1.3, 2.2, .9 }, { SUPPLY } },
    { "lp_generator", "Generator", 1400, { 0, .7, 0 }, { -.55, 0, -1.3 }, { .55, 1.42, 1.3 }, { GENERATOR } },
    { "lp_tower_base", "Tower section, base", 1100, { 0, 1.29, -0.15 }, { -1.15, 0.04, -3.6 }, { 1.15, 2.54, 3.6 }, { STEEL_BASE[0], STEEL_BASE[1], STEEL_BASE[2], STEEL_BASE[3], STEEL_BASE[4] } },
    { "lp_tower_middle", "Tower section, middle", 800, { 0, 1.04, -0.15 }, { -0.9, 0.04, -3 }, { 0.9, 2.04, 3 }, { STEEL_MIDDLE[0], STEEL_MIDDLE[1], STEEL_MIDDLE[2], STEEL_MIDDLE[3], STEEL_MIDDLE[4] } },
    { "lp_tower_top", "Tower section, top", 500, { 0, 0.78, -0.15 }, { -0.64, 0.04, -2.5 }, { 0.64, 1.52, 2.5 }, { STEEL_TOP[0], STEEL_TOP[1], STEEL_TOP[2], STEEL_TOP[3], STEEL_TOP[4] } },
    { "lp_tower_arm", "Tower crossarm", 600, { 0, 0.62, 0.2 }, { -0.42, 0, -4.8 }, { 0.42, 0.85, 4.8 }, { STEEL_ARM[0], STEEL_ARM[1], STEEL_ARM[2], STEEL_ARM[3], STEEL_ARM[4] } },
    { "lp_hv_source", "Off-map power source", 1500, { 0, 1, 0 }, { -2.1, 0, -0.85 }, { 2.15, 3.96, 0.85 }, { HV_SOURCE } },
    { "lp_hv_switch", "Disconnect switch", 900, { 0, 1.7, 0 }, { -2, 0, -0.95 }, { 2, 3.71, 0.95 }, { HV_SWITCH } },
    { "lp_hv_breaker", "Circuit breaker", 1800, { 0, 1.1, 0 }, { -1.95, 0, -0.9768 }, { 2.03, 3.326, 0.9768 }, { HV_BREAKER } },
    { "lp_hv_transformer", "Substation transformer", 2900, { 0, 1.25, 0 }, { -1.55, 0.04, -1.3 }, { 1.78, 4.045, 1.3 }, { HV_TRANSFORMER } },
    { "lp_hv_frame", "Dead-end frame", 2200, { 0, 2.6, 0 }, { -4.95, 0, -1.25 }, { 4.95, 9.6, 1.25 }, { HV_FRAME } },
    { "lp_hv_bus", "Bus stand", 520, { 0, 1.7, 0 }, { -1.9, 0, -3 }, { 1.9, 3.72, 3 }, { HV_BUS } },
    { "lp_hv_house", "Control house", 2800, { 0, 1.25, 0 }, { -1.39, 0, -2.8 }, { 1.43, 2.9, 2.54 }, { HV_HOUSE } },
    { "lp_hv_reel", "Reel of high-voltage wire", 780, { 0, 1.02, 0 }, { -0.62, 0, -0.7 }, { 0.62, 2.02, 0.7 }, { HV_REEL } },
    { "lp_plant_switchgear", "Factory switchgear", 2400, { 0, 1.05, 0 }, { -2.2, 0, -0.8 }, { 2.2, 2.48, 0.8 }, { PLANT_GEAR } },
    { "lp_plant_transformer", "Factory transformer", 2800, { 0, 1, 0 }, { -1.55, 0, -1.635 }, { 1.55, 2.55, 0.75 }, { PLANT_POT } },
    { "lp_plant_frame", "Factory line frame", 1200, { 0, 3, 0 }, { -2.35, 0, -0.8 }, { 2.35, 7.67, 0.8 }, { PLANT_FRAME } },
    { "lp_road_light", "Road light", 980, { .05, .7, 0 }, { -.55, 0, -.55 }, { .55, 6.6, .55 }, { ROAD_LIGHT } },
};
constexpr double REACH = 2.3;                                      // m from the shoulders to an eye
constexpr double CLOSE = 3.5;                                      // m from a hook to an eye that one can still span with a chain
constexpr float DAMP = .35f;                                       // of their turning, all of them
static steady::Hold hold;
static uintptr_t holding = 0;
static double grip[3];                                             // where it is held then

void Open() { hold = {}; holding = 0; }
static bool Read(uintptr_t m, const Kind& k, steady::Load* l) {
    machine::Part b;
    if (!machine::Body(m, "thing", &b)) return false;
    double mid[3];
    for (int i = 0; i < 3; i++) { mid[i] = (k.from[i] + k.to[i]) / 2; l->half[i] = (k.to[i] - k.from[i]) / 2; l->axis[0][i] = b.left[i]; l->axis[1][i] = b.up[i]; l->axis[2][i] = b.forward[i]; }
    machine::Place(b, mid, l->at);
    machine::Place(b, k.mass, l->mass);
    l->kg = k.kg;
    return true;
}
static std::map<uint32_t, double> pulls;                           // of the chains on our hooks, over the last half second: a load swings
double Pull(uint32_t chain) { const auto i = pulls.find(chain); return i == pulls.end() ? 0 : i->second; }
static std::set<uint32_t> lifted;                                 // those a boom or a hook is just being raised with
static void Weigh() {
    std::map<uint32_t, double> now;
    lifted.clear();
    for (const trucks::Truck& t : trucks::All()) {
        double hook[3];
        game::Chain c;
        if (!t.rig->crane || !World(t.m, host::At(t.figures, "hook"), hook) || !game::ChainAt(site, hook, .4, &c)) continue;
        if (t.lifts) lifted.insert(c.id);
        const auto i = pulls.find(c.id);
        now[c.id] = i == pulls.end() ? c.pull : i->second + (c.pull - i->second) / 30;
    }
    pulls = std::move(now);
}
enum { FREE, TIED, CHAINED, HANGS };                               // TIED: a chain is on it, but its other end is on none of our hooks
static bool Reach(const double at[3]) { return std::hypot(at[0] - me[0], at[1] - me[1] - .3, at[2] - me[2]) < REACH; }
static int State(uintptr_t m, const Kind& k, uint32_t* chain) {      // chain: 0 when its eye is too far off
    machine::Part b;
    if (!machine::Body(m, "thing", &b)) return FREE;
    int is = FREE;
    for (const double* e : k.eyes) {
        double at[3];
        game::Chain c;
        machine::Place(b, e, at);
        if (!game::ChainAt(site, at, .3, &c)) continue;
        const int one = !pulls.count(c.id) ? TIED : Pull(c.id) > .3 * k.kg * 9.81 ? HANGS : CHAINED;
        if (one > is) { is = one; *chain = Reach(at) ? c.id : 0; }
    }
    return is;
}
static bool AtEye(uintptr_t m, const Kind& k) {                    // one looks right at one of its eyes, and it is at hand
    machine::Part b;
    if (!machine::Body(m, "thing", &b)) return false;
    for (const double* e : k.eyes) { double at[3]; machine::Place(b, e, at); if (Reach(at) && work::Off(at) < .4) return true; }
    return false;
}
struct Hook { const trucks::Truck* truck = nullptr; int eye = 0; double far_ = 0; bool through = false; };      // through: the load is in the way
static Hook Over(uintptr_t m, const Kind& k) {                     // the hook that hangs nearest to one of its eyes
    Hook h;
    machine::Part b;
    if (!machine::Body(m, "thing", &b)) return h;
    steady::Load l;
    if (!Read(m, k, &l)) return h;
    for (const trucks::Truck& t : trucks::All()) {
        double hook[3], at[3];
        game::Chain c;
        if (!t.rig->crane || !World(t.m, host::At(t.figures, "hook"), hook) || game::ChainAt(site, hook, .4, &c)) continue;
        int i = 0;
        for (const double* e : k.eyes) {
            machine::Place(b, e, at);
            if (const double d = std::hypot(at[0] - hook[0], at[1] - hook[1], at[2] - hook[2]); d < CLOSE && Reach(at))
                if (const bool through = steady::Between(l, at, hook); !h.truck || (through != h.through ? h.through : d < h.far_)) h = { &t, i, d, through };
            i++;
        }
    }
    return h;
}
static const Kind* KindOf(uintptr_t m) { for (const Kind& k : KINDS) if (machine::Is(m, k.item)) return &k; return nullptr; }
void Chains(uintptr_t m, std::vector<uint32_t>* all) {
    const Kind* k = KindOf(m);
    machine::Part b;
    if (!k || !machine::Body(m, "thing", &b)) return;
    for (const double* e : k->eyes) {
        double at[3];
        game::Chain c;
        machine::Place(b, e, at);
        if (game::ChainAt(site, at, .15, &c) && std::find(all->begin(), all->end(), c.id) == all->end()) all->push_back(c.id);
    }
}

static int Eye(const trucks::Truck& t) { return (int)Number(t.figures, "hook_number", -1); }
static std::vector<Slung> waits;                                   // hung there when the game was saved
static unsigned tries;
static int line = -1, round_bundle = -1, round_pole = -1;          // the models of a rope in the hands and of the chains
void Hang(const std::vector<Slung>& was) { waits = was; tries = 0; line = Model("lp_guide_line.mesh"); round_bundle = Model("lp_bundle_chain.mesh"); round_pole = Model("lp_pole_chain.mesh"); }
std::vector<Slung> Keep() {
    if (!waits.empty()) return waits;
    std::vector<Slung> all;
    for (const trucks::Truck& t : trucks::All()) {
        double hook[3], at[3];
        game::Chain c;
        if (!t.rig->crane || !t.id || !World(t.m, host::At(t.figures, "hook"), hook) || !game::ChainAt(site, hook, .4, &c)) continue;
        for (const tags::Thing& g : tags::All()) {
            const Kind* k = KindOf(g.m);
            machine::Part b;
            if (!k || !machine::Body(g.m, "thing", &b)) continue;
            int i = 0;
            for (const double* e : k->eyes) {
                machine::Place(b, e, at);
                if (steady::Load l; std::hypot(at[0] - c.other[0], at[1] - c.other[1], at[2] - c.other[2]) < .3 && Read(g.m, *k, &l)) {
                    all.push_back({ t.id, g.id, i, std::max(.5, std::hypot(at[0] - hook[0], at[1] - hook[1], at[2] - hook[2])), {} });
                    if (!game::Lies(site, g.m, l.mass, (float)k->kg, DAMP, &all.back().lies)) all.back().lies.turned[3] = 0;      // it is held: it stays where it is by itself
                }
                i++;
            }
        }
    }
    return all;
}
// A pole that was turned while its foot is in the hole stays like that when one lets go: the wall of the hole is against it. Else the chain
// would twist it back, and it would take a second one to hold it while the first fills in
static uintptr_t turned = 0;
static double turned_to = 0;
static void StaysTurned() {
    if (hold.on && holding && machine::Is(holding, KINDS[0].item)) {
        steady::Load l;
        if (Read(holding, KINDS[0], &l)) { turned = holding; turned_to = std::atan2(l.axis[0][0], l.axis[0][2]); }
        return;
    }
    if (!turned) return;
    bool there = false;
    for (size_t i = 0; i < game::Machines(site) && !there; i++) there = game::Machine(site, i) == turned;
    steady::Load l;
    if (!there || !poles::InHole(turned) || game::Held(turned) || !Read(turned, KINDS[0], &l)) { turned = 0; return; }
    const double here[3] = { l.at[0], l.at[1], l.at[2] };
    Guide(turned, here, turned_to);
}
static void StandsPlumb() {
    for (size_t i = 0; i < game::Machines(site); i++) {
        const uintptr_t m = game::Machine(site, i);
        steady::Load l;
        steady::Push p[2];
        if (!m || !machine::Is(m, KINDS[0].item) || !poles::InHole(m) || game::Held(m) || PullOn(m) < 300 || !Read(m, KINDS[0], &l)) continue;
        if (!game::Speed(site, m, l.mass, (float)KINDS[0].kg, DAMP, l.speed, l.spin) || !steady::Plumb(l, p)) continue;
        for (const steady::Push& one : p) game::Push(site, m, one.force, one.spot, 0);
    }
}
void Wait() {                                                      // it hung there when the game was saved: without its chain it would fall until everything else is there
    for (const Slung& w : waits) {
        const tags::Thing* g = tags::Of(w.load);
        const Kind* k = g ? KindOf(g->m) : nullptr;
        steady::Load l;
        if (!k || !Read(g->m, *k, &l)) continue;
        game::Stir(site, g->m, l.mass, (float)k->kg, DAMP);        // held up there for a while it falls asleep in the air, and stays there
        if (game::Lying is; !game::Lies(site, g->m, l.mass, (float)k->kg, DAMP, &is) || std::hypot(is.at[0] - w.lies.at[0], is.at[1] - w.lies.at[1], is.at[2] - w.lies.at[2]) > .03)
            game::Lay(site, g->m, l.mass, (float)k->kg, DAMP, w.lies);      // where it is right already it is left alone: it may touch the truck
    }
}
struct Wrap { int model; Pose at; };
static std::vector<Wrap> wraps;                                    // chains round poles and bundles, whoever put them on
static void Wraps() {
    wraps.clear();
    for (size_t i = 0; i < game::Machines(site); i++) {
        const uintptr_t m = game::Machine(site, i);
        const Kind* k = m ? KindOf(m) : nullptr;
        machine::Part b;
        const bool pole = k == KINDS;
        if (!k || (!pole && k->eyes.size() < 12) || !machine::Body(m, "thing", &b) || std::hypot(b.at[0] - me[0], b.at[2] - me[2]) > 150) continue;
        bool there[3] = {};                                        // three places along it, each with four sides
        int n = 0;
        for (const double* e : k->eyes) {
            const int place = n % 3, side = n++ / 3;
            double at[3];
            game::Chain c;
            machine::Place(b, e, at);
            if (there[place] || (pole && !side) || !game::ChainAt(site, at, pole ? .1 : .15, &c)) continue;      // on a pole's own ring it needs none round it
            there[place] = true;
            const double mid[3] = { 0, pole ? POLE[3][1] : 0, e[2] };
            const float wide = pole ? (float)((std::fabs(POLE[3 + place][0]) - .029) / (POLE[4][0] - .029)) : 1;      // a pole tapers
            Wrap w{ pole ? round_pole : round_bundle, {} };
            machine::Place(b, mid, at);
            for (int a = 0; a < 3; a++) { w.at.x[a] = b.left[a] * wide; w.at.y[a] = b.up[a] * wide; w.at.z[a] = b.forward[a]; w.at.at[a] = at[a]; }
            w.at.at[3] = at[2];
            wraps.push_back(w);
        }
    }
}
void Tick() {
    Weigh();
    StaysTurned();
    StandsPlumb();
    Wraps();
    if (waits.empty()) return;
    tries++;
    Wait();
    for (size_t i = waits.size(); i-- > 0;) {
        const Slung& w = waits[i];
        const tags::Thing* g = tags::Of(w.load);
        const Kind* k = g ? KindOf(g->m) : nullptr;
        steady::Load l;
        if (!k || !Read(g->m, *k, &l)) continue;
        for (const trucks::Truck& t : trucks::All()) if (t.id == w.truck && game::ChainOn(site, tags::Place(t.m), Eye(t), tags::Place(g->m), w.eye, w.length + .01 + (tries - 1) * .006)) {
            ml->Log(MOD, "hung on the hook again, %.2f m of chain, at try %u", w.length + .01 + (tries - 1) * .006, tries);
            waits.erase(waits.begin() + (ptrdiff_t)i);
            break;
        }
    }
    if (tries > 105) waits.clear();                                // they are not there any more
}

static double On(uintptr_t m, bool lifts) {
    const Kind* k = pulls.empty() ? nullptr : KindOf(m);
    machine::Part b;
    if (!k || !machine::Body(m, "thing", &b)) return 0;
    double most = 0;
    for (const double* e : k->eyes) {
        double at[3];
        game::Chain c;
        machine::Place(b, e, at);
        if (game::ChainAt(site, at, .3, &c) && (!lifts || lifted.count(c.id))) most = std::max(most, Pull(c.id));
    }
    return most;
}
double PullOn(uintptr_t m) { return On(m, false); }
double DrawsOn(uintptr_t m) { return On(m, true); }
void Guide(uintptr_t m, const double to[3], double along) {
    const Kind* k = KindOf(m);
    steady::Load l;
    steady::Push p;
    static std::map<uintptr_t, unsigned> guided;                   // one hand on it is enough: a hired worker and the bracket itself may both want to
    const auto [by, first] = guided.try_emplace(m, ticks);
    if (!first && by->second == ticks) return;
    by->second = ticks;
    if (guided.size() > 64) guided.clear();
    if (!k || (hold.on && holding == m) || game::Held(m) || !Read(m, *k, &l) || !game::Speed(site, m, l.mass, (float)k->kg, DAMP, l.speed, l.spin)) return;
    if (steady::Guide(l, to, along, &p)) game::Push(site, m, p.force, p.spot, p.turn);
}

void Draw() {
    for (const Wrap& w : wraps) game::Draw(site, w.model, w.at);
    // out of arm's reach a load is held by a rope
    if (!hold.on || !holding) return;
    const double fists[3] = { me[0] + ahead[0] * .32, me[1] + .02, me[2] + ahead[1] * .32 };
    if (std::hypot(grip[0] - me[0], grip[1] - me[1] - .3, grip[2] - me[2]) > steady::ARM * .8) DrawBar(line, fists, grip, .008);
}
static bool Hands(bool pressed, bool other, bool held) {
    const double from[3] = { me[0], me[1] + .3, me[2] };
    if (!held) Open();
    if (hold.on) {
        for (size_t i = 0; i < game::Machines(site); i++) if (game::Machine(site, i) == holding) {
            const Kind* k = KindOf(holding);
            steady::Load l;
            steady::Push p;
            if (!k || game::Held(holding) || !Read(holding, *k, &l) || !game::Speed(site, holding, l.mass, (float)k->kg, DAMP, l.speed, l.spin) || !steady::Pull(&hold, l, from, yaw, &p)) break;
            game::Push(site, holding, p.force, p.spot, p.turn);
            for (int n = 0; n < 3; n++) grip[n] = p.spot[n];
            const std::string way = k == KINDS ? poles::Way(holding) : "";
            Card(k->title, "It goes where you go and turns as you turn", "Hold on to it", nullptr, way.empty() ? nullptr : way.c_str());
            return true;
        }
        Open();
    }
    double best = steady::TAG;
    uintptr_t found = 0;
    const Kind* what = nullptr;
    steady::Load load;
    for (size_t i = 0; i < game::Machines(site); i++) {
        const uintptr_t m = game::Machine(site, i);
        const Kind* k = m ? KindOf(m) : nullptr;
        steady::Load l;
        double spot[3], place[3];
        if (!k || !game::Where(m, place) || std::hypot(place[0] - me[0], place[2] - me[2]) > 9 || !Read(m, *k, &l)) continue;
        const double d = steady::Nearest(l, from, spot);
        if (d > best) continue;
        if (game::Held(m)) {                                       // it is fixed where it is, but the chain may still come off, or go on to draw it out
            uint32_t c = 0;
            const int is = State(m, *k, &c);
            if (is == FREE ? k != KINDS || !AtEye(m, *k) || !poles::Bare(m) : !c) continue;
        }
        double at[3];
        for (int n = 0; n < 3; n++) at[n] = l.at[n] + spot[0] * l.axis[0][n] + spot[1] * l.axis[1][n] + spot[2] * l.axis[2][n];
        if (d > .3 && work::Off(at) > (d > steady::LINE ? .45 : 1.1)) continue;
        if (uint32_t c = 0; d > steady::LINE && State(m, *k, &c) != HANGS) continue;      // a long line only on what hangs
        best = d; found = m; what = k; load = l;
    }
    if (!found) return false;
    uint32_t chain = 0;
    const int state = State(found, *what, &chain);
    double low[3], knee[3] = { me[0], me[1] - .4, me[2] };          // what lies on the ground is reached by bending down
    if (state != HANGS && std::min(best, steady::Nearest(load, knee, low)) > steady::ARM + .2 && !game::Held(found) && !AtEye(found, *what)) return false;      // from the bucket it is only the eye that is at hand
    if (state == HANGS && game::Held(found)) {
        Card(what->title, "It is fixed, but the hook still pulls on it", nullptr, nullptr, "Let the hook down until the chain is slack");
        return true;
    }
    if (state == HANGS) {
        if (held && work::Ready()) { hold = steady::Take(load, from, yaw, steady::TAG); holding = found; }
        const std::string way = what == KINDS ? poles::Way(found) : "";
        Card(what->title, "It hangs from the hook", "Hold it steady and turn it", nullptr, way.empty() ? nullptr : way.c_str());
        return true;
    }
    if (state == TIED) {
        if (other && chain && game::ChainOff(site, chain)) { work::Changed(); return true; }
        Card(what->title, "A chain is on it", nullptr, chain ? "Take the chain off" : nullptr, game::Held(found) ? nullptr : "Put the chain's other end on the crane's hook to lift it");
        return true;
    }
    if (state == CHAINED) {
        if (other && chain && game::ChainOff(site, chain)) { work::Changed(); return true; }
        Card(what->title, game::Held(found) ? "It is fixed. The chain is still on" : "The chain is on. The truck can lift it now", nullptr, chain ? "Take the chain off" : nullptr, what == KINDS && game::Held(found) && poles::Bare(found) ? "Pull hard with the hook or the boom, and it comes out of the ground" : nullptr);
        return true;
    }
    if (const Hook h = Over(found, *what); h.truck) {
        if (h.through) { Card(what->title, "The hook hangs on its other side. Bring it over the top"); return true; }
        if (pressed) {
            work::Changed();
            bool on = false;                                       // the game measures it a little longer than we do when the hook hangs askew
            for (double more = 0; more < .5 && !on; more = more * 2 + .05) on = game::ChainOn(site, tags::Place(h.truck->m), Eye(*h.truck), tags::Place(found), h.eye, std::max(.5, h.far_ + more));
            if (!on) SayNear(load.at, "The chain does not reach");
            else ml->Log(MOD, "a chain on eye %d of pole or load, %.2f m to the hook", h.eye, h.far_);
            return true;
        }
        const bool firm = game::Held(found);
        Card(what->title, firm ? "It stands firm, and nothing hangs on it" : "A crane's hook hangs close to its eye", "Chain it to the hook", nullptr, firm ? "Pull hard and it comes out of the ground again" : nullptr);
        return true;
    }
    if (found && what != KINDS) for (const trucks::Truck& t : trucks::All()) if (t.rig->crane && t.boom.Bears() && std::hypot(t.at[0] - me[0], t.at[2] - me[2]) < 16) {
        Card(what->title, "Bring the hook over it, then chain it on", nullptr, nullptr, machine::Is(found, "lp_pole_bundle") ? "Or put a tow chain round it yourself, and its other end on the hook" : nullptr);
        return true;
    }
    return false;
}
bool Holding() { return hold.on && holding; }
static bool Beyond() {                                             // up in the bucket, looking at the eye of a pole that leans, but a bit too far off
    if (!bucket::Aboard()) return false;
    for (size_t i = 0; i < game::Machines(site); i++) {
        const uintptr_t m = game::Machine(site, i);
        machine::Part b;
        double at[3];
        uint32_t chain = 0;
        if (!m || !machine::Is(m, KINDS[0].item) || game::Held(m) || !machine::Body(m, "thing", &b)) continue;
        machine::Place(b, *KINDS[0].eyes.begin(), at);
        if (Reach(at) || std::hypot(at[0] - me[0], at[1] - me[1] - .3, at[2] - me[2]) > 5 || work::Off(at) > .3 || State(m, KINDS[0], &chain) != FREE) continue;
        Card(KINDS[0].title, "Its lifting eye is out of reach", nullptr, nullptr, "Bring the bucket closer, then chain it to the hook");
        return true;
    }
    return false;
}
bool Empty(bool pressed, bool other, bool held) { return Hands(pressed, other, held) || Beyond(); }

// ---- for a hired worker
static int Top(uintptr_t m, const Kind& k, double at[3]) {         // its eye that is highest just now: of a pole only those near its upper end
    machine::Part b;
    int best = -1, i = 0;
    if (!machine::Body(m, "thing", &b)) return best;
    for (const double* e : k.eyes) {
        double p[3];
        machine::Place(b, e, p);
        if ((&k != KINDS && k.eyes.size() < 12 ? i == 0 : i % 3 == 0) && (best < 0 || p[1] > at[1] + .02)) { best = i; memcpy(at, p, sizeof p); }
        i++;
    }
    return best;
}
bool Of(uint32_t load, Lifts* l) {
    const tags::Thing* t = tags::Of(load);
    const Kind* k = t ? KindOf(t->m) : nullptr;
    steady::Load is;
    if (!k || !Read(t->m, *k, &is) || Top(t->m, *k, l->eye) < 0) return false;
    std::vector<uint32_t> chains;
    Chains(t->m, &chains);
    l->id = load; l->kg = k->kg; l->free = chains.empty() && !game::Held(t->m);
    memcpy(l->mid, is.at, sizeof l->mid);
    return true;
}
const char* Title(uint32_t load) { const tags::Thing* t = tags::Of(load); const Kind* k = t ? KindOf(t->m) : nullptr; return k ? k->title : ""; }
bool Hooked(uintptr_t truck, const char* figures, uint32_t* load, double* newtons) {
    double hook[3];
    game::Chain c;
    *load = 0; *newtons = 0;
    if (!World(truck, host::At(figures, "hook"), hook) || !game::ChainAt(site, hook, .4, &c)) return false;
    *newtons = Pull(c.id); *load = ~0u;
    for (const tags::Thing& g : tags::All()) {
        const Kind* k = std::hypot(g.at[0] - c.other[0], g.at[1] - c.other[1], g.at[2] - c.other[2]) < 12 ? KindOf(g.m) : nullptr;
        machine::Part b;
        if (!k || !machine::Body(g.m, "thing", &b)) continue;
        for (const double* e : k->eyes) if (double at[3]; machine::Place(b, e, at), std::hypot(at[0] - c.other[0], at[1] - c.other[1], at[2] - c.other[2]) < .3) { *load = g.id; return true; }
    }
    return true;
}
bool HookOn(uintptr_t truck, const char* figures, uint32_t load) {
    const tags::Thing* t = tags::Of(load);
    const Kind* k = t ? KindOf(t->m) : nullptr;
    double hook[3], at[3];
    game::Chain c;
    steady::Load is;
    const int eye = k ? Top(t->m, *k, at) : -1, own = (int)Number(figures, "hook_number", -1);
    if (eye < 0 || own < 0 || !Read(t->m, *k, &is) || !World(truck, host::At(figures, "hook"), hook) || game::ChainAt(site, hook, .4, &c) || steady::Between(is, at, hook)) return false;
    const double far_ = std::hypot(at[0] - hook[0], at[1] - hook[1], at[2] - hook[2]);
    bool on = false;
    if (far_ < 1.6) for (double more = 0; more < .5 && !on; more = more * 2 + .05) on = game::ChainOn(site, tags::Place(truck), own, tags::Place(t->m), eye, std::max(.5, far_ + more));
    ml->Log(MOD, "a worker chains %s %u to the hook: %s, %.2f m", k->item, load, on ? "done" : "it does not reach", far_);
    return on;
}
bool HookOff(uintptr_t truck, const char* figures) {
    double hook[3];
    game::Chain c;
    return World(truck, host::At(figures, "hook"), hook) && game::ChainAt(site, hook, .6, &c) && Pull(c.id) <= 1200 && game::ChainOff(site, c.id);
}
}
