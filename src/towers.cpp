#include "towers.h"
#include "game/chain.h"
#include "game/hold.h"
#include "host.h"
#include "loads.h"
#include "plan.h"
#include "setdown.h"
#include "pulls.h"
#include "tags.h"
#include "wires.h"
#include "work.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <map>
#include <set>

using namespace host;
namespace towers {
static const char* const ITEMS[] = { "lp_tower_base", "lp_tower_middle", "lp_tower_top", "lp_tower_arm" };
constexpr float DAMP = .35f;                                       // as their files have it
constexpr double STUB = 1.2;                                       // m of the base that go into the ground
static const char* Fig(int part) { return ITEMS[part] + 3; }
static std::vector<Section> all;
static std::vector<Tower> stand;
static std::vector<Saved> waits;
static std::set<uint32_t> leaves;                                  // those that were just lifted off: not back on before they were clear of it
static std::map<uint32_t, int> pulled;                             // ticks a crane has pulled hard at one that is up

const std::vector<Tower>& All() { return stand; }
const Tower* Of(uint32_t id) { for (const Tower& t : stand) if (t.id == id) return &t; return nullptr; }
uintptr_t Arm(uint32_t id) {
    const Tower* t = Of(id);
    if (t && t->up == tower::PARTS) for (const Section& s : all) if (s.on == id && s.part == tower::ARM) return s.m;
    return 0;
}
bool Waits() { return !waits.empty(); }
bool Fixed(uintptr_t m) { for (const Section& s : all) if (s.m == m) return s.on != 0; return false; }
void Open(std::vector<Saved> was) { all.clear(); stand.clear(); leaves.clear(); pulled.clear(); waits = std::move(was); }
void Close() { Open({}); }
std::vector<Saved> Keep() {
    std::vector<Saved> v = waits;
    for (const Section& s : all) if (const Tower* t = s.on ? Of(s.on) : nullptr) v.push_back({ s.id, s.on, { t->foot[0], t->foot[1], t->foot[2] }, t->yaw });
    return v;
}
static void Middle(int part, double out[3]) { memcpy(out, host::At(Fig(part), "middle").at, 3 * sizeof(double)); }
static double Tall(int part) { return Number(Fig(part), "tall", 0); }
static double Kg(int part) { return Number(Fig(part), "kg", 0); }
static double Under(int part) { double y = 0; for (int p = 0; p < part; p++) y += Tall(p); return y; }      // m from the tower's place to that of this section
static bool Is(const Section& s, tower::Place* p) {                // how it is just now
    machine::Part b;
    if (!machine::Body(s.m, "thing", &b)) return false;
    for (int k = 0; k < 3; k++) { p->at[k] = b.at[k]; p->axis[0][k] = b.left[k]; p->axis[1][k] = b.up[k]; p->axis[2][k] = b.forward[k]; }
    return true;
}
static tower::Place Goal(const Tower& t, int part) {
    const double place[3] = { t.foot[0], t.foot[1] + Under(part), t.foot[2] };
    return tower::Stand(part, host::At(Fig(part), "foot").at, place, t.yaw);
}
static setdown::Place To(const tower::Place& p) { setdown::Place q; memcpy(q.at, p.at, sizeof q.at); memcpy(q.axis, p.axis, sizeof q.axis); return q; }
static bool Put(const Section& s, const Tower& t) {
    double mid[3];
    Middle(s.part, mid);
    return setdown::Put(s.m, mid, (float)Kg(s.part), DAMP, To(Goal(t, s.part)));
}
static void Free(const Section& s) { std::vector<uint32_t> on; loads::Chains(s.m, &on); for (const uint32_t c : on) if (!game::ChainOff(site, c)) ml->Log(MOD, "a chain of %s did not come off", ITEMS[s.part]); }

static void Find() {
    std::vector<Section> now;
    for (const tags::Thing& g : tags::All()) for (int p = 0; p < tower::PARTS; p++) if (g.item == ITEMS[p]) {
        Section s;
        for (const Section& was : all) if (was.id == g.id) s = was;
        s.m = g.m; s.id = g.id; s.part = p;
        now.push_back(s);
    }
    all = std::move(now);
}
static void Count() {                                              // what stands without the one below it does not stand
    for (Tower& t : stand) {
        const int was = t.up;
        t.up = 0;
        for (int p = 0; p < tower::PARTS; p++) if (t.up == p) for (const Section& s : all) if (s.on == t.id && s.part == p) { t.up++; break; }
        for (Section& s : all) if (s.on == t.id && s.part >= t.up) { game::LetGo(s.m); s.on = 0; leaves.insert(s.id); }
        if (was != t.up) work::Changed();
    }
    std::erase_if(stand, [](const Tower& t) { return t.up == 0; });
}
static void Again() {                                              // the map was opened: those that were up are up again, from below
    for (size_t i = 0; i < waits.size();) {
        const Saved w = waits[i];
        const auto s = std::find_if(all.begin(), all.end(), [&](const Section& k) { return k.id == w.id; });
        Tower t;
        t.id = w.on; t.yaw = w.yaw; memcpy(t.foot, w.foot, sizeof t.foot);
        if (s == all.end() || !Put(*s, t)) { if (ticks < 240) { i++; continue; } }
        else { s->on = w.on; if (!Of(w.on)) stand.push_back(t); }
        waits.erase(waits.begin() + (ptrdiff_t)i);
    }
}
static double Lean(const tower::Place& p, int part) { return p.axis[part == tower::ARM ? 1 : 2][1]; }
static bool Chained(const Section& s, game::Chain* c = nullptr) {
    double eye[3];
    game::Chain one;
    return World(s.m, host::At(Fig(s.part), "eye"), eye) && game::ChainAt(site, eye, .3, c ? c : &one);
}
static void GoesUp(Section& s, Tower t) {
    if (!Put(s, t)) return;
    loads::Open();                                                 // whoever steadied it lets go
    Free(s);
    if (s.part == tower::BASE) { std::erase_if(stand, [&](const Tower& o) { return o.id == t.id; }); stand.push_back(t); }
    s.on = t.id;
    Count();
    work::Changed();
    SayNear(t.foot, s.part == tower::ARM ? "The tower stands, all four sections" : Says("The %s is on, and the chain is off. %s", tower::Name(s.part), tower::Next(s.part + 1).c_str()), 80);
}
static void Base(Section& s, const tower::Place& p) {
    double place[3], at[3], turned = 0;
    tower::Out(p, host::At(Fig(tower::BASE), "foot").at, place);
    const bool planned = plan::Planned("power.tower", place[0], place[2], tower::PLANNED, at, &turned);
    if (!planned) { memcpy(at, place, sizeof at); turned = std::atan2(-p.axis[1][0], -p.axis[1][2]); }
    for (const Tower& t : stand) if (std::hypot(t.foot[0] - at[0], t.foot[2] - at[2]) < 6) return;
    at[1] = game::Ground(site, at[0], at[2]);
    if (!std::isfinite(at[1])) return;
    // over its place on the plan it goes there. Without one, where it is set down: its legs are at the ground then
    const double off[3] = { planned ? place[0] - at[0] : 0, place[1] - STUB - at[1], planned ? place[2] - at[2] : 0 };
    const tower::Fit fit = tower::Fits(off, Lean(p, s.part));
    if (fit == tower::AWAY) { leaves.erase(s.id); return; }
    if (leaves.count(s.id) || fit == tower::NEARBY || (!planned && off[1] > .25)) return;
    if (fit == tower::TILTED) { if (planned && ticks % 240 < 6) SayNear(at, "Hold it upright: hook it by the eye on its top", 40); return; }
    Tower t;
    t.id = s.id; t.yaw = turned; memcpy(t.foot, at, sizeof t.foot);
    GoesUp(s, t);
}
static void Higher(Section& s, const tower::Place& p) {
    double place[3];
    bool clear = true;
    tower::Out(p, host::At(Fig(s.part), "foot").at, place);
    for (const Tower& t : stand) {
        const double head = t.foot[1] + Under(std::min(t.up, (int)tower::ARM)), off[3] = { place[0] - t.foot[0], place[1] - head, place[2] - t.foot[2] };
        if (t.up >= tower::PARTS) continue;
        const tower::Fit fit = tower::Fits(off, Lean(p, s.part));
        if (fit != tower::AWAY) clear = false;
        if (fit < tower::TILTED || leaves.count(s.id)) continue;
        const bool say = ticks % 240 < 6;
        if (s.part != t.up) { if (say) SayNear(t.foot, Says("Not the %s yet. %s", tower::Name(s.part), tower::Next(t.up).c_str()), 80); continue; }
        if (fit == tower::TILTED) { if (say) SayNear(t.foot, "Hold it upright: hook it by its lifting eye", 80); continue; }
        GoesUp(s, t);
        return;
    }
    if (clear) leaves.erase(s.id);
}
static void ComesOff(Section& s) {                                 // the one on top, when a crane pulls harder than it weighs. Not with wires on it
    const Tower* t = Of(s.on);
    game::Chain c;
    if (!t || s.part != t->up - 1 || !Chained(s, &c) || c.pull < 1.4 * 9.81 * Kg(s.part)) { pulled.erase(s.id); return; }
    if ((pulled[s.id] += 6) < 45) return;
    const std::vector<wires::Span>& spans = wires::All();
    if (pulls::Uses(t->id) || std::any_of(spans.begin(), spans.end(), [&](const wires::Span& w) { return (w.end[0] == t->id && w.tied[0]) || (w.end[1] == t->id && w.tied[1]); })) {
        if (ticks % 240 < 6) SayNear(t->foot, "It carries wire. Cut that off first", 80);
        return;
    }
    pulled.erase(s.id);
    game::LetGo(s.m);
    s.on = 0; leaves.insert(s.id);
    Count();
    SayNear(t ? t->foot : me, Says("The %s comes off", tower::Name(s.part)), 80);
}
void Tick() {
    if (ticks % 15 == 0 || ticks < 60) { Find(); if (!waits.empty()) Again(); if (ticks >= 60) Count(); }
    if (ticks < 75 || ticks % 6 != 1) return;
    for (size_t i = 0; i < all.size(); i++) {
        Section& s = all[i];
        tower::Place p;
        if (s.on) { ComesOff(s); continue; }
        if (!Is(s, &p) || !Chained(s)) continue;                   // only what hangs on a hook goes anywhere by itself
        if (s.part == tower::BASE) Base(s, p); else Higher(s, p);
    }
}

// ---- on the flatbeds
static std::set<uint32_t> lies, loose;                             // sections that lie on one; those whose tie-downs were taken off since
static tower::Shape Shape(int part) {
    tower::Shape s;
    Middle(part, s.middle);
    const char* const f = Fig(part);
    const char* const name[] = { "under_rear", "under_front", "over_rear", "over_front" };
    for (int i = 0; i < 4; i++) { const Point& p = host::At(f, name[i]); if (i == 2) s.bears = p.there; memcpy(i < 2 ? s.under[i] : s.over[i - 2], p.at, sizeof p.at); }
    s.side = part == tower::ARM;
    return s;
}
static const Section* Below(const tower::Place& bed, const double rear[3], const double front[3], tower::Place* place) {
    for (const Section& s : all) if (tower::Place is; !s.on && Is(s, &is)) {
        const tower::Shape k = Shape(s.part);
        *place = tower::Lay(k, bed, rear, front);
        if (tower::Lies(is, *place, k.middle)) return &s;
    }
    return nullptr;
}
static void Local(const tower::Place& bed, const double w[3], double out[3]) { for (int a = 0; a < 3; a++) { out[a] = 0; for (int k = 0; k < 3; k++) out[a] += (w[k] - bed.at[k]) * bed.axis[a][k]; } }
static void Ties(uintptr_t bed, const Section& s, bool upper) {    // two of the game's own chains, corner to corner. The one on top gets the other two corners
    static const char* const EYES[] = { "tie_1", "tie_2", "tie_3", "tie_4" };      // left front, left rear, right front, right rear: on the bed and on a section
    for (const int corner : { upper ? 1 : 0, upper ? 2 : 3 }) {
        double a[3], b[3];
        game::Chain c;
        if (!World(bed, host::At("flatbed", EYES[corner]), a) || !World(s.m, host::At(Fig(s.part), EYES[corner]), b) || game::ChainAt(site, b, .15, &c)) continue;
        if (!game::ChainOn(site, tags::Place(bed), corner, tags::Place(s.m), corner + 1, std::hypot(a[0] - b[0], a[1] - b[1], a[2] - b[2]) + .03)) ml->Log(MOD, "%s could not be chained down", ITEMS[s.part]);
    }
}
void Loads() {
    if (ticks % 6 != 4 || all.empty()) return;
    std::set<uint32_t> now;
    const double middle = Number("flatbed", "half_long", 4.5) - .5;
    for (const tags::Thing& g : tags::All()) {
        machine::Part b;
        if (g.item != "lp_flatbed" || std::hypot(g.at[0] - me[0], g.at[2] - me[2]) > 200 || !machine::Body(g.m, "frame", &b)) continue;
        tower::Place bed;
        for (int k = 0; k < 3; k++) { bed.at[k] = b.at[k]; bed.axis[0][k] = b.left[k]; bed.axis[1][k] = b.up[k]; bed.axis[2][k] = b.forward[k]; }
        const Point& deck = host::At("flatbed", "deck");
        double rear[3] = { deck.at[0], deck.at[1], deck.at[2] - middle }, front[3] = { deck.at[0], deck.at[1], deck.at[2] + middle };
        tower::Place at;
        const Section *low = Below(bed, rear, front, &at), *high = nullptr;
        if (low) {
            now.insert(low->id);
            const tower::Shape k = Shape(low->part);
            if (k.bears) {
                double w[3];
                tower::Out(at, k.over[0], w); Local(bed, w, rear);
                tower::Out(at, k.over[1], w); Local(bed, w, front);
                if (front[2] < rear[2]) std::swap(rear, front);
                if (tower::Place top; (high = Below(bed, rear, front, &top)) != nullptr) now.insert(high->id);
            }
        }
        for (const Section* s : { low, high }) if (s) {
            game::Chain c;
            if (Chained(*s, &c) && c.pull > .3 * 9.81 * Kg(s->part) && !loose.count(s->id)) {      // a crane takes it: the tie-downs come off
                loose.insert(s->id);
                double eye[3];
                for (const char* n : { "tie_1", "tie_2", "tie_3", "tie_4" }) if (game::Chain d; World(s->m, host::At(Fig(s->part), n), eye) && game::ChainAt(site, eye, .15, &d) && d.id != c.id) game::ChainOff(site, d.id);
                SayNear(b.at, "Its tie-downs are off", 40);
            } else if (!lies.count(s->id) && !loose.count(s->id)) Ties(g.m, *s, s == high);      // it was there when the map was opened: the game forgets its chains
        }
        for (Section& s : all) {
            tower::Place p;
            if (s.on || &s == low || &s == high || leaves.count(s.id) || !Is(s, &p) || !Chained(s)) continue;
            const tower::Shape k = Shape(s.part);
            double w[3], l[3], least = 99;
            tower::Out(p, k.middle, w); Local(bed, w, l);
            if (std::fabs(l[0]) > 1.6 || std::fabs(l[2] - deck.at[2]) > 3) continue;
            for (const auto& u : k.under) { double q[3]; tower::Out(p, u, w); Local(bed, w, q); least = std::min(least, q[1]); }
            least -= (rear[1] + front[1]) / 2;
            if (least < -.6 || least > 1.5) continue;
            const char* no = high ? "Two sections is all it carries" : tower::Refuses(low ? low->part : -1, s.part);
            if (no) { if (ticks % 240 < 6) SayNear(b.at, no, 40); continue; }
            double from[3], mid[3];
            Middle(s.part, mid);
            game::Lying is, to;
            memcpy(from, mid, sizeof from);
            tower::Place goal = tower::Lay(k, bed, rear, front);
            for (int i = 0; i < 3; i++) goal.at[i] += bed.axis[1][i] * .01;
            if (!setdown::Goal(s.m, from, (float)Kg(s.part), DAMP, To(goal), &is, &to) || !game::Lay(site, s.m, is.at, (float)Kg(s.part), DAMP, to)) continue;
            loads::Open();
            Free(s);
            Ties(g.m, s, low != nullptr);
            now.insert(s.id); loose.erase(s.id);
            work::Changed();
            SayNear(b.at, Says("The %s is on the flatbed, chained down", tower::Name(s.part)), 60);
            break;
        }
    }
    std::erase_if(loose, [&](uint32_t id) { return !now.count(id); });
    lies = std::move(now);
}
bool Tells() {
    const Tower* t = nullptr;
    for (const Tower& o : stand) if (std::hypot(o.foot[0] - me[0], o.foot[2] - me[2]) < 3.2 && std::fabs(o.foot[1] - me[1]) < 4) t = &o;
    if (!t) return false;
    Card("Steel tower", tower::Next(t->up), nullptr, nullptr, t->up < tower::PARTS ? "Hang it upright on a crane's hook and bring it over the tower: it goes on by itself" : nullptr);
    return true;
}
}
