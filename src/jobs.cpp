#include "jobs.h"
#include "../third_party/economy/economy.h"
#include "cables.h"
#include "company.h"
#include "fit.h"
#include "host.h"
#include "line/pole.h"
#include "mains.h"
#include "poles.h"
#include "pots.h"
#include "setdown.h"
#include "tags.h"
#include "wires.h"
#include "work.h"
#include "net/joined.h"
#include "net/layout.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <iterator>

using namespace host;
namespace jobs {
constexpr double DEEP = 1.9, POLE_MASS[3] = { 0, .175, 0 };        // m a pole stands in the ground
constexpr float KG = 450, DAMP = .35f;                             // as lp_pole.toml has them
using layout::SPAN, layout::SLACK;
static std::vector<Laying> laying;
static std::vector<Place> places;
static double said[] = { -1, -1, -1, -1, -1 };                      // what Economy was told last
static unsigned since = 0;                                         // when the last piece came right

struct Sort { const char *type, *item; };                          // item null: it joins two others
static const Sort SORTS[] = { { "power.pole", "lp_pole" }, { "power.supply", "lp_supply" }, { "power.house", "lp_house" }, { "power.workshop", "lp_workshop" },
    { "power.generator", "lp_generator" }, { "power.transformer", "lp_transformer" }, { "power.line", nullptr }, { "power.cable", nullptr } };
static const Sort* Of(const std::string& type) { for (const Sort& s : SORTS) if (type == s.type) return &s; return nullptr; }

void Open(std::vector<Laying> was, std::vector<Place> of) { laying = std::move(was); places = std::move(of); since = 0; }
const std::vector<Laying>& Keep() { return laying; }
const std::vector<Place>& Places() { return places; }

// ---- the whole site is looked at first: either all of it can stand there, or nothing is put down
int Lay(uintptr_t s, const char* contract, const EconomyPiece* pieces, int count, char* why, int n) {
    const auto no = [&](const EconomyPiece* p, const char* what) { snprintf(why, (size_t)n, "piece %d: %s", p ? p->id : 0, what); return 0; };
    if (!site || s != site || ticks < 300) { snprintf(why, (size_t)n, "the map has only just opened"); return 0; }
    std::vector<Laying> more;
    const auto by = [&](int id) -> const EconomyPiece* { for (int i = 0; i < count; i++) if (id && pieces[i].id == id) return &pieces[i]; return nullptr; };
    const auto is = [](const EconomyPiece* p, std::initializer_list<const char*> types) { return p && std::any_of(types.begin(), types.end(), [&](const char* t) { return !strcmp(p->type, t); }); };
    for (int i = 0; i < count; i++) {
        const EconomyPiece& p = pieces[i];
        const Sort* sort = Of(p.type);
        if (!sort) return no(&p, "there is no such type");
        const EconomyPiece *a = by(p.ends[0]), *b = by(p.ends[1]);
        const double apart = a && b ? std::hypot(a->at[0] - b->at[0], a->at[2] - b->at[2]) : 0;
        if (is(&p, { "power.line" })) {
            if (!is(a, { "power.pole", "power.supply" }) || !is(b, { "power.pole", "power.supply" }) || a == b) return no(&p, "a line goes from a pole or a supply to another, by their ids in ends");
            if (apart < 5 || apart > SPAN) return no(&p, "its two ends have to be 5 to 80 m apart");
            if ((a->damaged || b->damaged) && !p.damaged) return no(&p, "a line on a damaged pole is damaged too");
        } else if (is(&p, { "power.cable" })) {
            const char* const GIVES[] = { "power.transformer", "power.generator" };
            if (!is(a, { GIVES[0], GIVES[1] }) || !is(b, { "power.house", "power.workshop" })) return no(&p, "a cable goes from a transformer or a generator to a house or a workshop, in that order");
        } else if (is(&p, { "power.transformer" }) && p.ends[0]) {
            if (!is(a, { "power.pole" }) || a->damaged) return no(&p, "the first of its ends has to be the pole it hangs on, and that has to stand");
        } else if (!std::isfinite(game::Ground(site, p.at[0], p.at[2]))) return no(&p, "there is no ground");
        Laying l;
        l.contract = contract; l.type = p.type; l.id = p.id; l.damaged = p.damaged; l.yaw = p.yaw;
        memcpy(l.ends, p.ends, sizeof l.ends); memcpy(l.at, p.at, sizeof l.at);
        for (int k = 0; k < p.note_count; k++) if (!strcmp(p.notes[k * 2], "on")) l.off = !strcmp(p.notes[k * 2 + 1], "no");
        more.push_back(l);
    }
    places.clear();                                                // only one contract is under way on a map
    for (const Laying& l : more) {
        if (l.type == "power.pole") places.push_back({ l.at[0], l.at[2] });
        const EconomyPiece *a = by(l.ends[0]), *b = by(l.ends[1]);
        if (l.type == "power.line" && a && b) places.push_back({ a->at[0], a->at[2], b->at[0], b->at[2], true });
    }
    for (Laying& l : more) {
        const Sort* sort = Of(l.type);
        if (!sort->item) continue;
        const bool pole = l.type == "power.pole", up = pole && !l.damaged, hangs = l.type == "power.transformer" && l.ends[0];
        if (hangs) for (const Laying& p : more) if (p.id == l.ends[0]) { l.at[0] = p.at[0] + std::sin(p.yaw) * 1.5; l.at[2] = p.at[2] + std::cos(p.yaw) * 1.5; l.yaw = p.yaw; }
        double at[3] = { l.at[0], 0, l.at[2] }, high = -1e9;
        double lies = up ? l.yaw : pole ? l.yaw + 1.2 : l.yaw;     // one that came down lies across the line
        for (double e : { pole ? -5. : -.5, 0., pole ? 6. : .5 }) if (const double y = game::Ground(site, at[0] + std::sin(lies) * e, at[2] + std::cos(lies) * e); std::isfinite(y)) high = std::max(high, y);
        if (pole && l.damaged) { at[0] += std::sin(lies) * 5.6; at[2] += std::cos(lies) * 5.6; }
        at[1] = high + (up || hangs ? 3 : .08);                    // what is set right in the air is awake then
        if (!game::Make(site, sort->item, at, lies, &l.m)) { ml->Log(MOD, "contract %s: %s %d could not be put on the map", contract, l.type.c_str(), l.id); l.done = true; continue; }
        company::Paid(l.m);
    }
    ml->Log(MOD, "contract %s: %d pieces go on the map", contract, (int)more.size());
    laying.insert(laying.end(), more.begin(), more.end());
    for (size_t i = 0; i < std::size(METRICS); i++) { said[i] = -1; company::Measure(METRICS[i], -1); }      // nobody can count before all of it stands there
    since = ticks;
    work::Changed();
    return 1;
}

// ---- set right, one after the other
static const Laying* Piece(const Laying& of, int id) { for (const Laying& l : laying) if (l.contract == of.contract && l.id == id) return &l; return nullptr; }
static bool Stands(Laying& l, const tags::Thing& t) {
    poles::Pole* p = poles::Of(t.id);
    if (!p) return false;
    if (p->state.firm) { fit::Set(t.id, fit::TIGHT); return true; }
    if (game::Held(t.m)) return false;                             // it grips by itself then
    const double x = std::sin(l.yaw), z = std::cos(l.yaw), g = game::Ground(site, l.at[0], l.at[2]);
    const Point& butt = host::At("pole", "butt");
    setdown::Place to{ { 0, 0, 0 }, { { -z, 0, x }, { x, 0, z }, { 0, 1, 0 } } };      // a pole lies along its z: that is its up. Its crossarm is on its y
    // the depth counts from the ground round about. On a slope that lies lower than the ground right at the pole
    const double deep = pole::At({ { l.at[0], g - DEEP, l.at[2] }, { 0, 1, 0 } }, [](double a, double b) { return (double)game::Ground(site, a, b); }).deep;
    const double low[3] = { l.at[0], g - DEEP + std::clamp(deep - DEEP, -1.2, 0.), l.at[2] };
    for (int k = 0; k < 3; k++) to.at[k] = low[k] - to.axis[0][k] * butt.at[0] - to.axis[1][k] * butt.at[1] - to.axis[2][k] * butt.at[2];
    setdown::Put(t.m, POLE_MASS, KG, DAMP, to);
    return false;
}
static bool Line(const Laying& l, const Laying& a, const Laying& b) {
    const auto stands = [](const Laying& k) { return !k.damaged; };
    if ((stands(a) && !wires::Ready(a.tag)) || (stands(b) && !wires::Ready(b.tag))) return false;
    wires::V p[3], q[3], from{}, to{};
    if (!l.damaged) {
        if (!wires::Pins(a.tag, p, &from) || !wires::Pins(b.tag, q, &to)) return false;
        wires::Add(a.tag, b.tag, rope::Far(from, to) * SLACK);
        return true;
    }
    // down: it hangs on yet where a pole stands, and lies on the ground to the other. Between two that stand it came off at the second
    const bool first = stands(a);
    const Laying &on = first ? a : b, &off = first ? b : a;
    if (stands(on) && !wires::Pins(on.tag, p, &from)) return false;
    const double apart = std::hypot(a.at[0] - b.at[0], a.at[2] - b.at[2]);
    wires::Fallen(on.tag, off.tag, stands(on), { on.at[0], from.y, on.at[2] }, { off.at[0], 0, off.at[2] }, std::hypot(apart, .5) * SLACK);
    return true;
}
static bool Right(Laying& l) {                                     // true: it is as it should be
    const Sort* sort = Of(l.type);
    if (!sort) return true;
    if (!sort->item) {
        const Laying *a = Piece(l, l.ends[0]), *b = Piece(l, l.ends[1]);
        if (!a || !b) return true;
        if (!a->done || !b->done) return false;
        return l.type == "power.line" ? Line(l, *a, *b) : cables::Add(a->tag, b->tag);
    }
    const tags::Thing* t = l.tag ? tags::Of(l.tag) : tags::OfMachine(l.m);
    if (!t) return false;
    if (!l.tag) { l.tag = t->id; work::Changed(); }
    if (l.type == "power.pole") return l.damaged || Stands(l, *t);
    if (l.type == "power.transformer" && l.ends[0]) {
        const Laying* p = Piece(l, l.ends[0]);
        if (!p) return true;
        if (!p->done) return false;
        const bool lead = std::any_of(laying.begin(), laying.end(), [&](const Laying& k) { return k.contract == l.contract && k.type == "power.line" && !k.damaged && (k.ends[0] == l.ends[0] || k.ends[1] == l.ends[0]); });
        if (!pots::Of(t->id) && !pots::Set(t->id, p->tag, lead ? 1 : -1)) return false;
    }
    if (l.type == "power.transformer" && l.damaged) mains::Ruin(t->id);
    else if (l.type != "power.house" && l.type != "power.workshop") mains::Switch(t->id, !l.off);
    return true;
}
static void Measure() {
    int broken = 0;                                                // of what the contract brought. What else is down on this map is not its business
    if (!places.empty()) {
        std::vector<joined::Post> posts;
        std::vector<joined::Link> links;
        const auto post = [&](uint32_t id) { wires::V p[3], m{}; if (std::none_of(posts.begin(), posts.end(), [&](const joined::Post& k) { return k.id == id; }) && wires::Ready(id) && wires::Pins(id, p, &m)) posts.push_back({ id, m.x, m.z }); };
        for (const poles::Pole& p : poles::All()) post(p.id);
        for (const wires::Span& s : wires::All()) if (s.Up()) { post(s.end[0]); post(s.end[1]); links.push_back({ s.end[0], s.end[1] }); }
        for (const Place& p : places) broken += !(p.line ? joined::Runs(posts, links, p.x, p.z, p.x2, p.z2) : joined::Stands(posts, p.x, p.z));
    }
    const mains::Counts& c = mains::Now();
    const double have[] = { (double)c.poles, c.line_m, (double)c.transformers, (double)c.powered, (double)broken };
    static_assert(std::size(have) == std::size(METRICS) && std::size(said) == std::size(METRICS));
    const bool fresh = ticks < 400;
    for (size_t i = 0; i < std::size(METRICS); i++) if (fresh || std::fabs(have[i] - said[i]) > .05) { said[i] = have[i]; company::Measure(METRICS[i], have[i]); }
}
void Tick() {
    if (!laying.empty()) {
        for (Laying& l : laying) if (!l.done && Right(l)) { l.done = true; since = ticks; work::Changed(); }
        const bool all = std::all_of(laying.begin(), laying.end(), [](const Laying& l) { return l.done; });
        if (!since) since = ticks;
        if (all || ticks - since > 1800) {
            for (const Laying& l : laying) if (!l.done) ml->Log(MOD, "contract %s: %s %d did not come right", l.contract.c_str(), l.type.c_str(), l.id);
            if (all) ml->Log(MOD, "contract %s: its site is set up", laying.back().contract.c_str());
            laying.clear();
            work::Changed();
        }
    }
    if (ticks > 200 && ticks % 30 == 7 && laying.empty()) Measure();
}
}
