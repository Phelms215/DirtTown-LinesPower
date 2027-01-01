#include "cables.h"
#include "api.h"
#include "bucket.h"
#include "mains.h"
#include "meters.h"
#include "net/lamps.h"
#include "net/layout.h"
#include "pots.h"
#include "tags.h"
#include "work.h"
#include <algorithm>
#include <cmath>

using namespace host;
using rope::V;
using wires::Of;
namespace cables {
constexpr double ARM = 2.8, MAST = 2.2, PLUG = 1.7, TIGHT = layout::TIGHT;      // m one reaches to a transformer's cable, to a building's meter (it is pulled up the mast from there), to a plug; how much longer than straight it hangs
static std::vector<Cable> all;
static uint32_t next = 1;

const std::vector<Cable>& All() { return all; }
uint32_t Next() { return next; }
void Open(std::vector<Cable> was, uint32_t from) {
    all = std::move(was); next = from;
    for (const Cable& c : all) next = std::max(next, c.id + 1);
}
static bool Gives(const std::string& item) { return item == "lp_generator" || item == "lp_generator_trailer"; }
static bool Uses(const std::string& item) { return item == "lp_house" || item == "lp_workshop"; }
static bool Light(uint32_t id) { const tags::Thing* t = tags::Of(id); return t && t->item == "lp_road_light"; }      // three cables go to one, and from one to the next
static bool Where(const End& e, V* at) {                           // false: it is gone
    double p[3];
    if (const guests::Thing* g = api::Guests().Of(e.id)) {         // also one whose mod has not come back yet: its cable stays on it
        if (g->kind != guests::BUILDING && g->kind != guests::LOW) return false;
        *at = g->End(e.plug - 1);
        return true;
    }
    if (const mounts::Mount* m = meters::Of(e.id)) { *at = m->Tie(); return m->up; }
    const tags::Thing* t = tags::Of(e.id);
    if (!t) return false;
    if (t->item == "lp_transformer") { const pots::Pot* pot = pots::Of(e.id); if (!pot || !pots::Low(*pot, p)) return false; }
    else if (!World(t->m, Gives(t->item) ? host::At(t->item.c_str() + 3, Says("plug_%d", std::clamp(e.plug, 1, 3)).c_str()) : host::At(t->item.c_str() + 3, "service"), p)) return false;
    *at = Of(p);
    return true;
}
static bool Waits(uint32_t id) { const guests::Thing* g = api::Guests().Of(id); return g && !g->here; }      // the mod it belongs to is not there, or not yet
static bool IsUser(uint32_t id) { if (const guests::Thing* g = api::Guests().Of(id)) return g->kind == guests::BUILDING; if (meters::Of(id)) return true; const tags::Thing* t = tags::Of(id); return t && (Uses(t->item) || t->item == "lp_road_light"); }
bool Building(const Cable& c, uint32_t* from, uint32_t* to) {
    if (!c.Up()) return false;
    const bool first = IsUser(c.end[0].id);
    *from = c.end[first].id; *to = c.end[!first].id;
    return true;
}
static bool Taken(const End& e) { return std::any_of(all.begin(), all.end(), [&](const Cable& c) { return (c.end[0].id == e.id && c.end[0].plug == e.plug) || (c.end[1].id == e.id && c.end[1].plug == e.plug); }); }
static bool High(const Cable& c) {                                 // one of its ends is up on a pole
    for (const End& e : c.end) if (pots::Of(e.id)) return true;
    return Light(c.end[0].id) && Light(c.end[1].id);
}

static bool Mast(const End& e, double p[3]) {                       // where one gets hold of a building's cable: at its mast, an arm's length over the meter
    if (const guests::Thing* g = api::Guests().Of(e.id)) {
        const V h = g->Hand();
        p[0] = h.x; p[1] = h.y + .8; p[2] = h.z;
        return g->kind == guests::BUILDING;
    }
    if (const mounts::Mount* m = meters::Of(e.id)) { const V h = m->Meter(); p[0] = h.x; p[1] = h.y + .8; p[2] = h.z; return true; }
    const tags::Thing* t = tags::Of(e.id);
    machine::Part b;
    if (!t || !(Uses(t->item) || Light(e.id)) || !World(t->m, host::At(t->item.c_str() + 3, "meter"), p, &b)) return false;
    for (int k = 0; k < 3; k++) p[k] += b.up[k] * .8;
    return true;
}
static double Reached(const End& e, const V& at) { double p[3]; const double d = work::Far(&at.x); return Mast(e, p) ? std::min(d, work::Far(p)) : d; }      // the top of the mast will do as well, from a bucket
static double Aside(const End& e, const V& at) { double p[3]; const double a = work::Off(&at.x); return Mast(e, p) ? std::min(a, work::Off(p)) : a; }

static std::string Through(const std::vector<V>& line, uint32_t end, uint32_t start) {      // the building it would run through. end, start: what it is tied to there
    for (const mounts::Mount& m : meters::All()) if (m.id == end || m.id == start) if (mounts::Through(m, m.id == end ? line.front() : line.back())) return "It would run through the wall. Its pipe has to be higher than the wall, or on the other side";
    if (const guests::Thing* g = api::Guests().Through(line)) return "It would run through something: " + g->title;
    for (const tags::Thing& t : tags::All()) {
        machine::Part b;
        if (!Uses(t.item) || !machine::Body(t.m, "thing", &b)) continue;
        const char* what = t.item.c_str() + 3;
        const double w = host::Number(what, "half_wide", 4), l = host::Number(what, "half_deep", 3), eaves = host::Number(what, "eaves", 3), ridge = host::Number(what, "ridge", 4);
        for (size_t i = 0; i + 1 < line.size(); i++) for (int k = 0; k < 8; k++) {
            const double m = k / 8., d[3] = { line[i].x + (line[i + 1].x - line[i].x) * m - b.at[0], line[i].y + (line[i + 1].y - line[i].y) * m - b.at[1], line[i].z + (line[i + 1].z - line[i].z) * m - b.at[2] };
            const auto Along = [&](const float a[3]) { return d[0] * a[0] + d[1] * a[1] + d[2] * a[2]; };
            const double x = std::fabs(Along(b.left)), z = std::fabs(Along(b.forward)), y = Along(b.up);
            if (x < w && z < l && y > 0 && y < ridge - (ridge - eaves) * z / l) return t.item == "lp_house" ? "It would run through a house" : "It would run through a workshop";
        }
    }
    return "";
}

static bool Joined(uint32_t a, uint32_t b) { return std::any_of(all.begin(), all.end(), [&](const Cable& c) { return (c.end[0].id == a && c.end[1].id == b) || (c.end[0].id == b && c.end[1].id == a); }); }
struct Near { End end; V at{}; const char *what = nullptr, *no = nullptr; };
static Near Here(const Cable* mine) {                              // what it could be connected to, at hand. mine: it is begun already, and has to go to the other sort
    Near n;
    double best = 9;
    const bool user = mine && IsUser(mine->end[0].id);
    const auto look_at = [&](const End& e, double arm, const char* what, const char* no) {
        V p;
        if (!Where(e, &p)) return;
        const double d = Reached(e, p), a = Aside(e, p);
        if (d > arm || d + a * .4 > best) return;
        best = d + a * .4;
        n = { e, p, what, no ? no : mine && mine->end[0].id == e.id ? "It begins here" : mine && Light(mine->end[0].id) && Light(e.id) ? Joined(mine->end[0].id, e.id) ? "A cable joins these two already" : nullptr : mine && user == IsUser(e.id) ? user ? Light(mine->end[0].id) ? "It goes to a transformer, a generator or the next road light" : "It goes from a building to a transformer or a generator" : "It goes to a building or a road light" : nullptr };
    };
    for (const tags::Thing& t : tags::All()) {
        if (std::hypot(t.at[0] - me[0], t.at[2] - me[2]) > 14) continue;
        if (t.item == "lp_transformer") look_at({ t.id, 0 }, ARM, "The transformer's cable side", nullptr);
        else if (Uses(t.item)) look_at({ t.id, 0 }, MAST, t.item == "lp_house" ? "The house's mast" : "The workshop's mast", Taken({ t.id, 0 }) ? "It has a cable already" : nullptr);
        else if (t.item == "lp_road_light") { End e{ t.id, 0 }; while (e.plug < lamps::CABLES - 1 && Taken(e)) e.plug++; look_at(e, MAST, "The road light", Taken(e) ? "It has three cables already" : nullptr); }
        else if (Gives(t.item)) for (int i = 1; i <= 3; i++) if (!Taken({ t.id, i })) look_at({ t.id, i }, PLUG, "A free plug of the generator", nullptr);
    }
    for (const mounts::Mount& m : meters::All()) if (std::hypot(m.on.at.x - me[0], m.on.at.z - me[2]) < 14) {
        static const char* const WHAT[] = { "The pipe of the house's power hookup", "The pipe of the shop's power hookup", "The pipe of the warehouse's power hookup" };
        if (m.up) look_at({ m.id, 0 }, MAST, WHAT[m.sort], Taken({ m.id, 0 }) ? "It has a cable already" : nullptr);
        else if (const V h = m.Meter(); work::Far(&h.x) < MAST && work::Off(&h.x) < best) { best = work::Off(&h.x); n = { { m.id, 0 }, h, WHAT[m.sort], "This power hookup is not whole yet. Put the reel down and finish it" }; }
    }
    for (const guests::Thing& g : api::Guests().All()) {
        if (!g.here) continue;
        if (g.kind == guests::BUILDING) look_at({ g.id, 0 }, MAST, g.title.c_str(), Taken({ g.id, 0 }) ? "It has a cable already" : nullptr);
        else if (g.kind == guests::LOW) for (int i = 1; i <= g.end_count; i++) if (!Taken({ g.id, i })) look_at({ g.id, i }, PLUG, g.title.c_str(), nullptr);
    }
    return n;
}
static const char* Live(const End& e) { return mains::Live(e.id) ? pots::Of(e.id) ? "It is live. Open the transformer's fuse first" : IsUser(e.id) ? "It is live. Switch it off where the power comes from" : api::Guests().Of(e.id) ? "It gives power. Switch it off first" : "The generator runs. Stop it first" : nullptr; }

static void Lie(Cable& c, const V* hand) {                         // how it hangs or lies now
    V a, b;
    if (!Where(c.end[0], &a)) return;
    if (!c.line.holds.empty() && rope::Far(c.line.holds[0].at, a) > .02) { c.line.holds[0].at = a; c.line.n[0] = { a.x, a.z }; }
    if (!c.Up()) {
        rope::Line l = c.line;
        if (hand) l.holds.push_back({ l.Len(), rope::HAND, 0, *hand });
        c.shape = l.Shape(wires::High);
        return;
    }
    if (!Where(c.end[1], &b)) return;
    if (High(c)) { c.shape = wires::Hang(a, b, c.metres, std::clamp((int)(c.metres / 1.5), 6, 24)); return; }
    rope::Line l = c.line;
    l.reel = false;
    l.holds = { { 0, rope::TIED, c.end[0].id, a }, { l.Len(), rope::TIED, c.end[1].id, b } };
    c.shape = l.Shape(wires::High);
}
bool Add(uint32_t gives, uint32_t building) {
    Cable c;
    const tags::Thing* t = tags::Of(gives);
    V a, b;
    c.end[0] = { gives, t && Gives(t->item) ? 1 : 0 }; c.end[1] = { building, 0 };
    if (!t || !Where(c.end[0], &a) || !Where(c.end[1], &b)) return false;
    c.id = next++; c.metres = rope::Far(a, b) * TIGHT;
    c.line.Start(gives, a); c.line.most = std::max(METRES, (int)c.metres + 1);
    if (!High(c)) for (int i = 1, n = (int)std::ceil(c.metres); i <= n; i++) c.line.Carry(a.x + (b.x - a.x) * i / n, a.z + (b.z - a.z) * i / n);
    c.line.reel = false;
    all.push_back(std::move(c));
    Lie(all.back(), nullptr);
    return true;
}
void Tick() {
    if (ticks % 30 == 0) for (const goods::Lying& r : goods::All(goods::CABLE_END)) goods::Take(r.rock);
    if (ticks % 60 == 0) for (const goods::Lying& r : goods::All(goods::CABLE_OUT)) {      // its cable was taken off, or what it was tied to is gone: it is a whole reel again
        if (std::any_of(all.begin(), all.end(), [&](const Cable& c) { return !c.Up() && rope::Flat(c.line.End(), Of(r.at)) < 6; })) continue;
        const double low[3] = { r.at[0], r.at[1] - .27, r.at[2] };
        goods::Take(r.rock);
        goods::Put({ goods::CABLE, 0 }, low, r.yaw);
        break;
    }
    if (ticks < 300) { if (ticks % 30 == 0) for (Cable& c : all) Lie(c, nullptr); return; }
    for (size_t i = all.size(); i-- > 0;) {
        Cable& c = all[i];
        V a, b;
        if (ticks % 15 == 0 && (!Where(c.end[0], &a) || (c.Up() && !Where(c.end[1], &b)))) {      // it is wound up again and lies where one of its ends was
            const V at = c.shape.empty() ? Of(me) : c.shape.back();
            const double low[3] = { at.x, wires::High(at.x, at.z) + .05, at.z };
            if (c.Up()) goods::Put({ goods::CABLE, 0 }, low, 0);
            all.erase(all.begin() + (ptrdiff_t)i);
            continue;
        }
        if (c.Up() && ticks % 15 == 0 && rope::Far(a, b) > c.metres + .8) {      // a trailer drove off with it
            SayNear(&a.x, "The cable came off", 120);
            const double low[3] = { a.x, wires::High(a.x, a.z) + .05, a.z };
            goods::Put({ goods::CABLE, 0 }, low, 0);
            all.erase(all.begin() + (ptrdiff_t)i);
            continue;
        }
        if (ticks % 60 == i % 60) Lie(c, nullptr);
    }
}
void Draw() {
    for (const Cable& c : all) {
        if (c.shape.size() < 2 || rope::Flat(c.shape[0], Of(me)) > 300) continue;
        wires::Strand(wires::CABLE, c.shape);
        for (const End& e : c.end) if (const tags::Thing* t = tags::Of(e.id); t && Uses(t->item)) {      // from its hook into the mast, with a loop that keeps the rain out
            double a[3], b[3];
            if (World(t->m, host::At(t->item.c_str() + 3, "service"), a) && World(t->m, host::At(t->item.c_str() + 3, "service_in"), b)) wires::Strand(wires::CABLE, wires::Hang(Of(a), Of(b), rope::Far(Of(a), Of(b)) * 1.5, 8));
        }
    }
}

// ---- by hand
bool Held(const goods::Thing& t, HandHeld* h) {
    if (t.kind != goods::CABLE && t.kind != goods::CABLE_OUT) return false;
    const char* up = bucket::Near() && !bucket::Aboard() ? "Climb into the bucket" : nullptr;
    if (t.kind == goods::CABLE) {
        const Near n = Here(nullptr);
        if (!n.what) { Card("Service cable, 60 m", "Begin it at a transformer on its pole, or at a generator", nullptr, up, "Then take the reel to the power hookup on the building's wall, or to a road light"); return true; }
        const char* no = n.no ? n.no : Live(n.end);
        Card("Service cable, 60 m", work::Share() > 0 ? Says("Connecting it, %.0f%%", work::Share() * 100) : no ? no : n.what, no ? nullptr : "Hold to connect it here", up);
        if (no || !work::Takes(0xC0000 + n.end.id * 4 + (uint32_t)n.end.plug, 1.6, h->work_held != 0)) return true;
        Cable c;
        c.id = next++; c.end[0] = n.end;
        c.line.Start(n.end.id, n.at);
        c.line.most = METRES;
        all.push_back(std::move(c));
        goods::Swap({ goods::CABLE_OUT, 0 });
        work::Changed();
        return true;
    }
    Cable* c = nullptr;
    double d = 6;
    for (Cable& k : all) if (!k.Up()) if (const double f = rope::Flat(k.line.End(), Of(me)); f < d) { d = f; c = &k; }
    if (!c) { if (!goods::Swapping()) goods::Swap({ goods::CABLE, 0 }); return true; }
    const V hand = wires::Hands(c->line);
    const bool more = c->line.Carry(hand.x, hand.z);
    if (ticks % 2 == 0) Lie(*c, &hand);
    V from;
    if (!Where(c->end[0], &from)) return true;
    const Near n = Here(c);
    const double straight = rope::Far(from, n.what ? n.at : hand);
    if (!n.what) {
        const bool user = IsUser(c->end[0].id);
        Card("Service cable", more && straight < METRES ? Says("%.0f of %d m", std::max((double)c->line.Len(), straight), METRES) : "That is all of it", nullptr, up, Light(c->end[0].id) ? "It goes to the next road light, a transformer or a generator" : user ? "It goes to a transformer or a generator" : "It goes to the power hookup of a building, up the pipe above its meter, or to a road light");
        return true;
    }
    const char* no = n.no ? n.no : straight * 1.01 > METRES ? "It is too short to reach" : Live(n.end);
    const bool up_high = High(*c) || pots::Of(n.end.id) || (Light(c->end[0].id) && Light(n.end.id));
    const std::string through = !no && up_high ? Through(wires::Hang(from, n.at, straight * TIGHT, 24), n.end.id, c->end[0].id) : "";
    if (!through.empty()) no = through.c_str();
    Card("Service cable", work::Share() > 0 ? Says("Connecting it, %.0f%%", work::Share() * 100) : no ? no : n.what, no ? nullptr : Light(n.end.id) ? "Hold to pull it up the pole and connect it" : up_high && IsUser(n.end.id) ? "Hold to pull it up the pipe and connect it" : "Hold to connect it here", up);
    if (no || !work::Takes(0xC0000 + n.end.id * 4 + (uint32_t)n.end.plug, 1.6, h->work_held != 0)) return true;
    c->end[1] = n.end;
    c->line.reel = false;
    c->metres = High(*c) ? straight * TIGHT : std::max((double)c->line.Len(), straight * 1.01);
    Lie(*c, nullptr);
    goods::UseUp(); work::Changed();
    ml->Toast("The cable is connected");
    return true;
}
static bool Other(const Cable& c, uint32_t light) {                // one looks rather along another cable of that road light
    const auto off = [&](const Cable& k) { V to; const End& e = k.end[k.end[0].id == light]; if (!Where(e, &to)) return 9.; to.y = me[1] + .55; return work::Off(&to.x); };
    return std::any_of(all.begin(), all.end(), [&](const Cable& k) { return k.id != c.id && k.Up() && (k.end[0].id == light || k.end[1].id == light) && off(k) < off(c); });
}
bool Empty(bool held) {
    for (size_t i = 0; i < all.size(); i++) for (const End& e : all[i].end) {
        V p;
        const bool pot = pots::Of(e.id) != nullptr, user = IsUser(e.id);
        if (!e.id || !Where(e, &p) || Reached(e, p) > (pot ? ARM : user ? MAST : PLUG) || Aside(e, p) > .4 || (Light(e.id) && Other(all[i], e.id))) continue;
        const char* no = Live(e);
        const bool waits = Waits(all[i].end[0].id) || Waits(all[i].end[1].id);
        if (!no && waits) for (const End& other : all[i].end) if (!no) no = Live(other);      // nobody asks the one that is not there
        Card("Service cable", work::Share() > 0 ? Says("%.0f%%", work::Share() * 100) : no ? no : Says("%.0f m of it", all[i].Up() ? all[i].metres : (double)all[i].line.Len()), no ? nullptr : "Hold to take it off", nullptr, waits ? "What it goes to belongs to a mod that is not here" : Light(e.id) && Taken({ e.id, 1 }) ? "Look along the cable you mean" : nullptr);
        if (no || !work::Takes(0xD0000 + e.id * 4 + (uint32_t)e.plug, 1.6, held)) return true;
        const bool whole = all[i].Up();
        all.erase(all.begin() + (ptrdiff_t)i);
        if (whole && !goods::TakeUp({ goods::CABLE, 0 })) { const double low[3] = { me[0] + ahead[0] * .6, me[1] - .9, me[2] + ahead[1] * .6 }; goods::Put({ goods::CABLE, 0 }, low, yaw); }
        work::Changed();
        return true;
    }
    return false;
}
}
