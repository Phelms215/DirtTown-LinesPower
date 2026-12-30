#include "loads.h"
#include "game/chain.h"
#include "game/hold.h"
#include "host.h"
#include "line/steady.h"
#include "tags.h"
#include "trucks.h"
#include "work.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <initializer_list>
#include <map>

using namespace host;
namespace loads {
struct Kind { const char *item, *title; double kg, mass[3], from[3], to[3]; std::initializer_list<const double*> eyes; };      // as the items' files have them; the box it fills
static const double POLE[][3] = { { 0, .347, 4 }, { 0, .363, 0 }, { 0, .383, -4.6 } }, REEL[] = { 0, 2.02, 0 }, POT[] = { 0, 1.42, 0 },
    BUNDLE[][3] = { { 0, 1.119, 0 }, { 0, 1.119, .8 }, { 0, 1.119, -.8 } }, SUPPLY[] = { 1.2, 2.1, 0 }, GENERATOR[] = { 0, 1.46, .62 };
static const Kind KINDS[] = {
    { "lp_pole", "Wood pole", 450, { 0, .175, 0 }, { -.15, .02, -5.2 }, { .15, .33, 6.8 }, { POLE[0], POLE[1], POLE[2] } },
    { "lp_big_reel", "Big reel", 640, { 0, 1.02, 0 }, { -.62, .02, -.95 }, { .62, 2, .95 }, { REEL } },
    { "lp_transformer", "Transformer", 250, { 0, .47, 0 }, { -.3, 0, -.3 }, { .3, 1.2, .3 }, { POT } },
    { "lp_pole_bundle", "Bundle of poles", 2740, { 0, .5345, 0 }, { -.5, .2, -5.9 }, { .5, .86, 5.9 }, { BUNDLE[0], BUNDLE[1], BUNDLE[2] } },
    { "lp_supply", "Grid supply", 2200, { 0, .9, 0 }, { -1.3, 0, -.9 }, { 1.3, 2.2, .9 }, { SUPPLY } },
    { "lp_generator", "Generator", 1400, { 0, .7, 0 }, { -.55, 0, -1.3 }, { .55, 1.42, 1.3 }, { GENERATOR } },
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
static void Weigh() {
    std::map<uint32_t, double> now;
    for (const trucks::Truck& t : trucks::All()) {
        double hook[3];
        game::Chain c;
        if (!t.rig->crane || !World(t.m, host::At(t.figures, "hook"), hook) || !game::ChainAt(site, hook, .4, &c)) continue;
        const auto i = pulls.find(c.id);
        now[c.id] = i == pulls.end() ? c.pull : i->second + (c.pull - i->second) / 30;
    }
    pulls = std::move(now);
}
enum { FREE, CHAINED, HANGS };
static bool Reach(const double at[3]) { return std::hypot(at[0] - me[0], at[1] - me[1] - .3, at[2] - me[2]) < REACH; }
static int State(uintptr_t m, const Kind& k, uint32_t* chain) {      // chain: 0 when its eye is too far off
    machine::Part b;
    if (!machine::Body(m, "thing", &b)) return FREE;
    for (const double* e : k.eyes) {
        double at[3];
        game::Chain c;
        machine::Place(b, e, at);
        if (!game::ChainAt(site, at, .3, &c)) continue;
        *chain = Reach(at) ? c.id : 0;
        return Pull(c.id) > .3 * k.kg * 9.81 ? HANGS : CHAINED;
    }
    return FREE;
}
struct Hook { const trucks::Truck* truck = nullptr; int eye = 0; double far_ = 0; bool through = false; };      // through: the load is in the way
static Hook Over(uintptr_t m, const Kind& k) {                     // the hook that hangs nearest to one of its eyes
    Hook h;
    machine::Part b;
    if (!machine::Body(m, "thing", &b)) return h;
    steady::Load l;
    if (!Read(m, k, &l)) return h;
    h.far_ = CLOSE;
    for (const trucks::Truck& t : trucks::All()) {
        double hook[3], at[3];
        game::Chain c;
        if (!t.rig->crane || !World(t.m, host::At(t.figures, "hook"), hook) || game::ChainAt(site, hook, .4, &c)) continue;
        int i = 0;
        for (const double* e : k.eyes) {
            machine::Place(b, e, at);
            if (const double d = std::hypot(at[0] - hook[0], at[1] - hook[1], at[2] - hook[2]); d < h.far_ && Reach(at)) h = { &t, i, d, steady::Between(l, at, hook) };
            i++;
        }
    }
    return h;
}
static const Kind* KindOf(uintptr_t m) { for (const Kind& k : KINDS) if (machine::Is(m, k.item)) return &k; return nullptr; }

static int Eye(const trucks::Truck& t) { return (int)Number(t.figures, "hook_number", -1); }
static std::vector<Slung> waits;                                   // hung there when the game was saved
void Hang(const std::vector<Slung>& was) { waits = was; }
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
void Tick() {
    Weigh();
    if (waits.empty()) return;
    for (size_t i = waits.size(); i-- > 0;) {
        const Slung& w = waits[i];
        const tags::Thing* g = tags::Of(w.load);
        const Kind* k = g ? KindOf(g->m) : nullptr;
        steady::Load l;
        if (!k || !Read(g->m, *k, &l)) continue;
        game::Lay(site, g->m, l.mass, (float)k->kg, DAMP, w.lies);      // it has fallen since the map opened
        for (const trucks::Truck& t : trucks::All()) if (t.id == w.truck && game::ChainOn(site, tags::Place(t.m), Eye(t), tags::Place(g->m), w.eye, w.length + (ticks > 120 ? .1 : .01))) {
            ml->Log(MOD, "hung on the hook again, %.2f m of chain, %u ticks after the map opened", w.length, ticks);
            waits.erase(waits.begin() + (ptrdiff_t)i);
            break;
        }
    }
    if (ticks > 180) waits.clear();                                // they are not there any more
}

void Guide(uintptr_t m, const double to[3], double along) {
    const Kind* k = KindOf(m);
    steady::Load l;
    steady::Push p;
    if (!k || (hold.on && holding == m) || game::Held(m) || !Read(m, *k, &l) || !game::Speed(site, m, l.mass, (float)k->kg, DAMP, l.speed, l.spin)) return;
    if (steady::Guide(l, to, along, &p)) game::Push(site, m, p.force, p.spot, p.turn);
}
void Draw() {                                                      // out of arm's reach it is held by a rope
    if (!hold.on || !holding) return;
    static int line = -1;
    if (line < 0) line = Model("lp_guide_line.mesh");
    const double fists[3] = { me[0] + ahead[0] * .32, me[1] + .02, me[2] + ahead[1] * .32 };
    if (std::hypot(grip[0] - me[0], grip[1] - me[1] - .3, grip[2] - me[2]) > steady::ARM * .8) DrawBar(line, fists, grip, .008);
}
bool Empty(bool pressed, bool other, bool held) {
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
            Card(k->title, "It goes where you go and turns as you turn", "Hold on to it");
            return true;
        }
        Open();
    }
    double best = steady::LINE;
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
        if (game::Held(m)) { uint32_t c = 0; if (State(m, *k, &c) == FREE || !c) continue; }      // it is fixed where it is, but the chain may still come off
        double at[3];
        for (int n = 0; n < 3; n++) at[n] = l.at[n] + spot[0] * l.axis[0][n] + spot[1] * l.axis[1][n] + spot[2] * l.axis[2][n];
        if (d > .3 && work::Off(at) > 1.1) continue;
        best = d; found = m; what = k; load = l;
    }
    if (!found) return false;
    uint32_t chain = 0;
    const int state = State(found, *what, &chain);
    double low[3], knee[3] = { me[0], me[1] - .4, me[2] };          // what lies on the ground is reached by bending down
    if (state != HANGS && std::min(best, steady::Nearest(load, knee, low)) > steady::ARM + .2 && !game::Held(found)) return false;
    if (state == HANGS && game::Held(found)) {
        Card(what->title, "It is fixed, but the hook still pulls on it", nullptr, nullptr, "Let the hook down until the chain is slack");
        return true;
    }
    if (state == HANGS) {
        if (held && work::Ready()) { hold = steady::Take(load, from, yaw); holding = found; }
        Card(what->title, "It hangs from the hook", "Hold it steady and turn it");
        return true;
    }
    if (state == CHAINED) {
        if (other && chain && game::ChainOff(site, chain)) { work::Changed(); return true; }
        Card(what->title, game::Held(found) ? "It is fixed. The chain is still on" : "The chain is on. The truck can lift it now", nullptr, chain ? "Take the chain off" : nullptr);
        return true;
    }
    if (const Hook h = Over(found, *what); h.truck) {
        if (h.through) { Card(what->title, "It is in the way of the chain. Bring the hook over its eye"); return true; }
        if (pressed) {
            work::Changed();
            if (!game::ChainOn(site, tags::Place(h.truck->m), Eye(*h.truck), tags::Place(found), h.eye, std::max(.5, h.far_))) SayNear(load.at, "The chain does not go on");
            return true;
        }
        Card(what->title, "A crane's hook hangs close to its eye", "Chain it to the hook");
        return true;
    }
    if (found && what != KINDS) for (const trucks::Truck& t : trucks::All()) if (t.rig->crane && t.boom.Bears() && std::hypot(t.at[0] - me[0], t.at[2] - me[2]) < 16) {
        Card(what->title, "Bring the hook over it, then chain it on");
        return true;
    }
    return false;
}
}
