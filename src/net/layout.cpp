#include "layout.h"
#include "hookups.h"
#include "lamps.h"
#include "plant.h"
#include "../line/pole.h"
#include "station.h"
#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <set>
#include <tuple>
#include <utility>

namespace layout {
constexpr double PI = 3.14159265358979;
static std::string Say(const char* f, ...) { char b[200]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); return b; }
static std::string Num(double v, double limit) { return Say(std::fabs(v - limit) < 1 || v < 10 ? "%.1f" : "%.0f", v); }      // so that it never says 80 where 80 is allowed
static const char* Name(Kind k) { return k == HOUSE ? "house" : k == WORKSHOP ? "workshop" : k == LAMP ? "road light" : "power hookup"; }

// ---- where things are tied
Sizes Measure(At at) {
    Sizes s;
    s.whole = true;
    const auto get = [&](const char* what, const char* name) { const base::Point& p = at(what, name); s.whole &= p.there; return V{ p.at[0], p.at[1], p.at[2] }; };
    // a pole's figures are those of one that lies along z, its crossarm up. Stood up, its +x looks to the other side
    const V butt = get("pole", "butt"), groove = get("insulator", "groove");
    const auto up = [&](const char* name) { const V p = get("pole", name); return V{ butt.x - p.x, p.z - butt.z - pole::RIGHT_DEPTH, p.y - butt.y }; };
    static const char* const PINS[] = { "insulator_1", "insulator_2", "insulator_3" };
    static const char* const POSTS[] = { "high_1", "high_2", "high_3" };
    static const char* const PLUG[] = { "plug_1", "plug_2", "plug_3" };
    for (int i = 0; i < 3; i++) {
        s.pin[i] = up(PINS[i]); s.pin[i].y += groove.y;
        s.post[i] = get("supply", POSTS[i]);
        s.plug[i] = get("generator", PLUG[i]);
    }
    const V bracket = up("transformer"), back = get("transformer", "pole"), service = up("service");
    s.hung = { bracket.x - back.x, bracket.y - back.y, bracket.z - back.z };
    s.low = { service.x - s.hung.x, service.y - s.hung.y, service.z - s.hung.z };
    for (const char* part : { "tower_base", "tower_middle", "tower_top" }) s.tall += get(part, "head").z - get(part, "foot").z;
    for (int i = 0; i < 3; i++) {                                  // the crossarm lies along z; stood up, that is across the line
        static const char* const ARM[] = { "pin_1", "pin_2", "pin_3" };
        const V p = get("tower_arm", ARM[i]);
        s.arm[i] = { p.z, p.y + s.tall, -p.x };
    }
    static const char* const YARD[] = { "hv_source", "hv_switch", "hv_breaker", "hv_transformer", "hv_frame", "hv_bus" };
    static const char* const ENDS[2][3] = { { "a_1", "a_2", "a_3" }, { "b_1", "b_2", "b_3" } };
    for (int k = SOURCE; k <= BUS; k++) for (int b = 0; b < (Two((Kind)k) ? 2 : 1); b++) for (int i = 0; i < 3; i++) s.side[k - SOURCE][b][i] = get(YARD[k - SOURCE], ENDS[b][i]);
    s.mast[0] = get("house", "service"); s.mast[1] = get("workshop", "service"); s.lamp = get("road_light", "service");
    return s;
}
const Thing* Plan::Of(uint32_t id) const { for (const Thing& t : things) if (t.id == id) return &t; return nullptr; }
V Out(const Thing& t, const V& l) {
    const double s = std::sin(t.yaw), c = std::cos(t.yaw);
    return { t.at.x + l.x * c + l.z * s, t.at.y + l.y, t.at.z - l.x * s + l.z * c };
}
void Stand(const Sizes& s, Thing* t) {
    if (t->kind == CONTROL) return;
    if (t->kind == PLANT) { for (int i = 0; i < 3; i++) t->tie[i] = Out(*t, { (i - 1) * .9, 7.65, 1.5 }); return; }
    if (Hooks(t->kind)) {                                          // Planner has the middle of what hangs on a wall half its depth out from it
        const hookups::Hookup& h = *hookups::Of(t->kind); float w, l, high; looks::Sizes(h.look, &w, &l, &high);
        for (V& v : t->tie) v = Out(*t, { h.mast[0][0], hookups::Top(h, t->mast), hookups::FROM_WALL + .1 - l / 4 });
        return;
    }
    if (t->kind >= SOURCE && t->kind <= BUS) { for (int i = 0; i < 3; i++) { t->tie[i] = Out(*t, s.side[t->kind - SOURCE][0][i]); if (Two(t->kind)) t->back[i] = Out(*t, s.side[t->kind - SOURCE][1][i]); } return; }
    for (int i = 0; i < 3; i++) t->tie[i] = Out(*t, t->kind == POLE ? s.pin[i] : t->kind == SUPPLY ? s.post[i] : t->kind == GENERATOR ? s.plug[i] : t->kind == TOWER ? s.arm[i] : t->kind == TRANSFORMER ? s.low : t->kind == LAMP ? s.lamp : s.mast[t->kind == WORKSHOP]);
}
const V* Tie(const Thing& t, const Thing& to) {
    if (!Two(t.kind)) return t.tie;
    if (t.kind == STEPDOWN) return Carries(to.kind) ? t.back : t.tie;
    return (to.at.x - t.at.x) * std::sin(t.yaw) + (to.at.z - t.at.z) * std::cos(t.yaw) < 0 ? t.tie : t.back;      // side a is behind it
}
V Middle(const Thing& t, const Thing& to) { const V* p = Tie(t, to); return { (p[0].x + p[1].x + p[2].x) / 3, (p[0].y + p[1].y + p[2].y) / 3, (p[0].z + p[1].z + p[2].z) / 3 }; }
const Thing* Holds(const Plan& p, const Thing& t) {
    const Thing* best = nullptr;
    double within = 1.2;                                           // it hangs half a metre from the pole's middle
    for (const Thing& o : p.things) if (o.kind == POLE) if (const double d = std::min(rope::Flat(o.at, t.at), rope::Flat(o.drawn, t.drawn)); d < within) { within = d; best = &o; }
    return best;
}
const Thing* On(const Plan& p, const Thing& pole) { for (const Thing& t : p.things) if (t.kind == TRANSFORMER) if (const Thing* on = Holds(p, t); on && on->id == pole.id) return &t; return nullptr; }
const Thing* Pole(const Plan& p, double x, double z, double within) {
    const Thing* best = nullptr;
    for (const Thing& t : p.things) if (t.kind == POLE) if (const double d = std::min(std::hypot(t.at.x - x, t.at.z - z), std::hypot(t.drawn.x - x, t.drawn.z - z)); d < within) { within = d; best = &t; }
    return best;
}

// ---- wires. They hang as src/wires.cpp and src/cables.cpp draw them
static bool Bears(Kind k) { return Carries(k) || High(k); }
static bool Leads(const Thing& a, const Thing& b) { const auto own = [](Kind k) { return k == SUPPLY || k == PLANT || (k >= SOURCE && k <= BUS); }; return own(a.kind) || own(b.kind); }      // wires that come with one of the two
static const char* Whose(const Thing& a, const Thing& b) { const auto is = [&](Kind k) { return a.kind == k || b.kind == k; }; return is(PLANT) ? "factory" : is(STEPDOWN) ? "transformer" : "supply"; }
int Strands(const Thing& a, const Thing& b) { return Bears(a.kind) && Bears(b.kind) ? 3 : 1; }
static double Sag(double flat, double spare) { return std::sqrt(3 * std::max(flat, .5) * std::max(spare, 0.) / 8); }
static double Spare(const Thing& a, const Thing& b, double metres) { return metres - (Strands(a, b) == 3 ? rope::Far(Tie(a, b)[1], Tie(b, a)[1]) : rope::Far(a.tie[0], b.tie[0])); }      // the same for all three strands
static bool Lies(const Thing& a, const Thing& b) { return a.kind == GENERATOR || b.kind == GENERATOR; }
static std::pair<V, V> Ends(const Thing& a, const Thing& b, int n) {
    if (Strands(a, b) == 1) return { a.tie[0], b.tie[0] };
    const V *p = Tie(a, b), *q = Tie(b, a);
    const bool flip = (p[2].x - p[0].x) * (q[2].x - q[0].x) + (p[2].z - p[0].z) * (q[2].z - q[0].z) < 0;      // its first wire goes to the third place of the other
    return { p[n], q[flip ? 2 - n : n] };
}
static V Point(const std::pair<V, V>& e, double sag, double t) { const auto& [a, b] = e; return { a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t - 4 * sag * t * (1 - t), a.z + (b.z - a.z) * t }; }
double Metres(const Thing& a, const Thing& b) {
    if (Strands(a, b) == 3) return rope::Far(Middle(a, b), Middle(b, a)) * SLACK;
    const double far_ = rope::Far(a.tie[0], b.tie[0]);
    return Lies(a, b) ? std::max(rope::Flat(a.tie[0], b.tie[0]) / rope::PAID, far_ * 1.01) : far_ * TIGHT;
}
double Apart(const Thing& a, const Thing& b) { return Leads(a, b) ? rope::Far(Middle(a, b), Middle(b, a)) : rope::Flat(a.at, b.at); }
std::vector<V> Strand(const Thing& a, const Thing& b, double metres, int n, int parts, const rope::Ground& g) {
    std::vector<V> v;
    if (n < 0 || n >= Strands(a, b)) return v;
    if (metres <= 0) metres = Metres(a, b);
    const auto ground = [&](double x, double z) { const double y = g(x, z); return std::isfinite(y) ? y : std::min(a.at.y, b.at.y); };
    const auto e = Ends(a, b, n);
    if (Lies(a, b)) {                                              // it lies the way one walks with it, straight across
        rope::Line l;
        l.Start(a.id, e.first);
        l.most = (int)metres + 2;
        const int steps = std::max(1, (int)std::ceil(metres));
        for (int i = 1; i <= steps; i++) l.Carry(e.first.x + (e.second.x - e.first.x) * i / steps, e.first.z + (e.second.z - e.first.z) * i / steps);
        l.reel = false;
        l.holds = { { 0, rope::TIED, a.id, e.first }, { l.Len(), rope::TIED, b.id, e.second } };
        return l.Shape(ground);
    }
    const double sag = Sag(rope::Flat(e.first, e.second), Spare(a, b, metres));
    for (int i = 0; i <= parts; i++) { V p = Point(e, sag, (double)i / parts); p.y = std::max(p.y, ground(p.x, p.z) + rope::LIES); v.push_back(p); }
    return v;
}
Hung Look(const Thing& a, const Thing& b, double metres, const rope::Ground& g) {
    Hung h;
    h.metres = metres > 0 ? metres : Metres(a, b);
    if (Lies(a, b)) return h;
    const int parts = std::clamp((int)h.metres, 8, 80);
    for (int n = 0; n < Strands(a, b); n++) {
        const auto e = Ends(a, b, n);
        const double sag = Sag(rope::Flat(e.first, e.second), Spare(a, b, h.metres));
        h.sag = std::max(h.sag, sag);
        for (int i = 0; i <= parts; i++) { const V p = Point(e, sag, (double)i / parts); if (const double y = g(p.x, p.z); std::isfinite(y)) h.low = std::min(h.low, p.y - y); }
    }
    return h;
}
static double Reach(const Thing& a, const Thing& b) { return std::max(Metres(a, b), rope::Far(a.tie[0], b.tie[0]) * 1.01); }      // of the reel, as the one who carries it is told
static int Cables(const Plan& p, uint32_t id) { return (int)std::count_if(p.runs.begin(), p.runs.end(), [&](const Run& r) { return r.kind == CABLE && (r.a == id || r.b == id); }); }
std::string May(const Plan& p, Kind kind, const Thing* from, const Thing& to) {
    if (kind == LINE || kind == HIGHLINE) {
        if (kind == LINE && !Carries(to.kind) && to.kind != STEPDOWN) return High(to.kind) ? "That is for high-voltage lines. The street's wires begin at a substation transformer" : "A power line goes from pole to pole, to a grid supply or to a factory's hookup";
        if (kind == HIGHLINE && !High(to.kind)) return "A high-voltage line goes from tower to tower, or to a piece of a substation";
        if (!from) return "";
        const auto feeds = [](Kind k) { return k == SUPPLY || k == STEPDOWN; };
        if (from->kind == PLANT && to.kind == PLANT) return "A factory's hookup gets its line from a pole";
        if (kind == LINE && feeds(from->kind) && feeds(to.kind)) return "A line goes from a supply to a pole";
        for (const Run& r : p.runs) if (r.kind == kind && ((r.a == from->id && r.b == to.id) || (r.a == to.id && r.b == from->id))) return "There is a line between these two already";
        const double d = Apart(*from, to);
        if (kind == HIGHLINE) {
            if (Leads(*from, to)) return d > HIGH_LEADS ? Say("That is %s m. These wires reach %.0f m", Num(d, HIGH_LEADS).c_str(), HIGH_LEADS) : "";
            return d > HIGH_SPAN ? Say("That is %s m. The most is %.0f m. Put a tower between them", Num(d, HIGH_SPAN).c_str(), HIGH_SPAN) : d < HIGH_SHORT ? Say("That is %s m. The least is %.0f m", Num(d, HIGH_SHORT).c_str(), HIGH_SHORT) : "";
        }
        if (Leads(*from, to)) return d > LEADS ? Say("That is %s m. The %s's wires reach %.0f m%s", Num(d, LEADS).c_str(), Whose(*from, to), LEADS, from->kind == PLANT || to.kind == PLANT ? ". Put a pole nearer to it" : "") : "";
        return d > SPAN ? Say("That is %s m. The most is %.0f m. Put a pole between them", Num(d, SPAN).c_str(), SPAN) : d < SHORT ? Say("That is %s m. The least is %.0f m", Num(d, SHORT).c_str(), SHORT) : "";
    }
    if (!Gives(to.kind) && !Uses(to.kind)) return to.kind == PLANT ? "A factory is too big for a service cable. Draw a power line to it" : "A cable goes from a transformer or a generator to the power hookup of a building, or to a road light";
    if (from && from->kind == LAMP && to.kind == LAMP) for (const Run& r : p.runs) if (r.kind == CABLE && ((r.a == from->id && r.b == to.id) || (r.a == to.id && r.b == from->id))) return "There is a cable between these two already";
    for (const Thing* t : { from, &to }) if (t && t->kind == LAMP && Cables(p, t->id) >= LAMP_CABLES) return "This road light has three cables already";
    if (from && Uses(from->kind) && Uses(to.kind) && !(from->kind == LAMP && to.kind == LAMP)) return from->kind == LAMP ? "It goes to a transformer, a generator or the next road light" : "It goes from a building to a transformer or a generator";
    if (from && Gives(from->kind) && Gives(to.kind)) return "It goes to the power hookup of a building or to a road light";
    if (Uses(to.kind) && to.kind != LAMP && Cables(p, to.id)) return Say("This %s has a cable already", Name(to.kind));
    if (to.kind == GENERATOR && Cables(p, to.id) >= PLUGS) return "All three plugs of this generator are taken";
    if (from) if (const double d = Reach(*from, to); d > REEL) return Say("That takes %s m. A reel has %.0f m", Num(d, REEL).c_str(), REEL);
    return "";
}
bool Askew(const Plan& p, const Thing& t, double* off) {
    std::vector<pole::Other> to;
    for (const Run& r : p.runs) if ((r.kind == LINE || r.kind == HIGHLINE) && (r.a == t.id || r.b == t.id)) if (const Thing* o = p.Of(r.a == t.id ? r.b : r.a)) if (const double x = o->at.x - t.at.x, z = o->at.z - t.at.z; std::hypot(x, z) > .1) to.push_back({ x, z });
    if (to.size() == 2) {                                          // however sharp the corner is
        const double a = std::hypot(to[0].x, to[0].z), b = std::hypot(to[1].x, to[1].z), x = to[0].x / a - to[1].x / b, z = to[0].z / a - to[1].z / b;
        if (std::hypot(x, z) < .2) return false;                   // both go the same way
        *off = std::remainder(std::atan2(x, z) - t.yaw, PI) * 180 / PI;
        return true;
    }
    const double front[3] = { std::sin(t.yaw), 0, std::cos(t.yaw) };
    return pole::Askew(front, to, off);
}
std::vector<Need> Needs(const Plan& p, Kind kind, const Run* run) {
    switch (kind) {
    case POLE: return { { "lp_pole", 1 }, { "lp_insulators", 3. / 24 } };      // a pack has two boxes of twelve
    case TOWER: return { { "lp_tower_base", 1 }, { "lp_tower_middle", 1 }, { "lp_tower_top", 1 }, { "lp_tower_arm", 1 } };
    case SUPPLY: return { { "lp_supply", 1 } };
    case TRANSFORMER: return { { "lp_transformer", 1 } };
    case GENERATOR: return { { "lp_generator", 1 } };
    case HOUSE: return { { "lp_house", 1 } };
    case HOOKUP_HOUSE: case HOOKUP_SHOP: case HOOKUP_WAREHOUSE: return { { hookups::Of(kind)->item, 1 } };
    case PLANT: { std::vector<Need> v; for (const plant::Piece& k : plant::PIECES) v.push_back({ k.item, 1 }); return v; }
    case WORKSHOP: return { { "lp_workshop", 1 } };
    case SOURCE: return { { "lp_hv_source", 1 } };
    case OPENER: return { { "lp_hv_switch", 1 } };
    case BREAKER: return { { "lp_hv_breaker", 1 } };
    case STEPDOWN: return { { "lp_hv_transformer", 1 } };
    case FRAME: return { { "lp_hv_frame", 1 } };
    case BUS: return { { "lp_hv_bus", 1 } };
    case CONTROL: return { { "lp_hv_house", 1 } };
    case LAMP: return { { "lp_road_light", 1 } };
    case CABLE: return { { "lp_cables", .5 } };                    // a pack has two reels, and each cable takes a whole one, however short it is
    default: break;
    }
    const Thing *a = run ? p.Of(run->a) : nullptr, *b = run ? p.Of(run->b) : nullptr;
    if (!a || !b || Leads(*a, *b)) return {};                      // these bring their own wire
    return { { kind == HIGHLINE ? "lp_hv_reel" : "lp_big_reel", Metres(*a, *b) / 1000 } };
}

// ---- what is wrong
static uint32_t Place(const Thing& t, Kind run) { return t.kind == STEPDOWN && run == LINE ? t.id | station::BACK : t.id; }      // in the grid. All switches are shut in a plan, so only a transformer has two
static grid::Lines Together(const Plan& p) {
    grid::Lines l;
    for (const Thing& t : p.things) { if (Bears(t.kind)) l.Add(t.id); if (t.kind == STEPDOWN) l.Add(t.id | station::BACK); }
    for (const Run& r : p.runs) { const Thing *a = p.Of(r.a), *b = p.Of(r.b); if (a && b && r.kind != CABLE) l.Join(Place(*a, r.kind), Place(*b, r.kind)); }
    return l;
}
constexpr uint32_t OWN_POT = 0x40000000, OWN_USER = 0x20000000;     // of a factory: its transformer, and what that feeds
uint32_t Meter(const Thing& t) { return t.kind == PLANT ? t.id | OWN_USER : t.id; }
grid::Grid Net(const Plan& p) {
    grid::Map m;
    std::vector<uint32_t> lights;                                  // road lights hand the power on
    std::vector<lamps::Pair> between;
    for (const Thing& t : p.things) if (t.kind == LAMP) lights.push_back(t.id);
    uint32_t next = 1;                                             // a number for what other mods brought: it has none on the plan
    for (const Thing& t : p.things) {
        next = std::max(next, t.id + 1);
        if (t.kind == POLE) m.poles.push_back(t.id);
        else if (t.kind == PLANT) { m.poles.push_back(t.id); m.pots.push_back({ t.id | OWN_POT, t.id, true }); m.users.push_back({ t.id | OWN_USER }); m.cables.push_back({ t.id | OWN_POT, t.id | OWN_USER }); }
        else if (t.kind == SUPPLY || t.kind == GENERATOR) m.sources.push_back({ t.id, t.kind == SUPPLY, true });
        else if (Uses(t.kind)) m.users.push_back({ t.id });
        else if (High(t.kind)) { if (t.kind == SOURCE) m.sources.push_back({ t.id, true, true }); else m.poles.push_back(t.id); if (t.kind == STEPDOWN) m.steps.push_back({ t.id, t.id, t.id | station::BACK }); }
        else if (t.kind == TRANSFORMER) { const Thing* on = Holds(p, t); m.pots.push_back({ t.id, on ? on->id : 0, true }); }
    }
    for (const Run& r : p.runs) {
        const Thing *a = p.Of(r.a), *b = p.Of(r.b);
        if (!a || !b) continue;
        if (r.kind != CABLE) m.wires.push_back({ Place(*a, r.kind), Place(*b, r.kind) });
        else if (a->kind == LAMP || b->kind == LAMP) between.push_back({ r.a, r.b });
        else if (Gives(a->kind) && Uses(b->kind)) m.cables.push_back({ r.a, r.b });
        else if (Uses(a->kind) && Gives(b->kind)) m.cables.push_back({ r.b, r.a });
    }
    for (const uint32_t id : p.guests) if (const Thing* on = p.Of(id); on && on->kind == POLE) { m.sources.push_back({ next, true, true }); m.wires.push_back({ next++, id }); }
        else if (on && on->kind == LAMP) { m.sources.push_back({ next, false, true }); between.push_back({ next++, id }); }
    for (const grid::Cable& c : lamps::Through(lights, between)) m.cables.push_back(c);
    grid::Grid g;
    g.Set(std::move(m));
    return g;
}
std::vector<Warning> Check(const Plan& p, const rope::Ground& g) {
    std::vector<Warning> out;
    const auto warn = [&](uint32_t id, std::string text) { out.push_back({ id, std::move(text) }); };
    struct Line { uint32_t open = 0, thing = 0; bool supply = false, runs = false, pot = false, high = false; };      // open: a stretch that is not built yet
    std::map<uint32_t, Line> all;
    grid::Lines lines = Together(p);
    for (const Thing& t : p.things) {
        if (High(t.kind)) {
            Line& l = all[lines.Of(t.id)];
            l.high = true; l.supply |= t.kind == SOURCE; l.pot |= t.kind == STEPDOWN;
            if (t.state != BUILT) l.thing = t.id;
            if (t.kind == STEPDOWN) all[lines.Of(t.id | station::BACK)].supply = true;
        } else if (Carries(t.kind)) { Line& l = all[lines.Of(t.id)]; l.supply |= t.kind == SUPPLY; l.pot |= t.kind == PLANT; if (t.state != BUILT) l.thing = t.id; }
        else if (t.kind == TRANSFORMER) if (const Thing* on = Holds(p, t)) all[lines.Of(on->id)].pot = true;
    }
    for (const uint32_t id : p.guests) if (const Thing* on = p.Of(id); on && on->kind == POLE) all[lines.Of(on->id)].supply = true;
    // each stretch
    for (const Run& r : p.runs) {
        const Thing *a = p.Of(r.a), *b = p.Of(r.b);
        if (!a || !b) continue;
        if (r.kind != CABLE) { Line& l = all[lines.Of(Place(*a, r.kind))]; l.runs = true; if (r.state != BUILT) l.open = r.id; }
        if (r.state == BUILT) continue;
        const Hung h = Look(*a, *b, r.metres, g);
        const bool leads = Leads(*a, *b), high = r.kind == HIGHLINE;
        if (high) {
            const double d = Apart(*a, *b), most = leads ? HIGH_LEADS : HIGH_SPAN;
            if (d > most) warn(r.id, Say("Span too long: %s m. The most is %.0f m", Num(d, most).c_str(), most));
            if (!leads && d < HIGH_SHORT) warn(r.id, Say("Span too short: %s m. The least is %.0f m", Num(d, HIGH_SHORT).c_str(), HIGH_SHORT));
        } else if (r.kind == LINE) {
            const double d = Apart(*a, *b);
            if (leads && d > LEADS) warn(r.id, Say("Too far from the %s: %s m. Its wires reach %.0f m", Whose(*a, *b), Num(d, LEADS).c_str(), LEADS));
            if (!leads && d > SPAN) warn(r.id, Say("Span too long: %s m. The most is %.0f m", Num(d, SPAN).c_str(), SPAN));
            if (!leads && d < SHORT) warn(r.id, Say("Span too short: %s m. The least is %.0f m", Num(d, SHORT).c_str(), SHORT));
        } else if (const double d = Reach(*a, *b); d > REEL) warn(r.id, Say("Cable too long: %s m. A reel has %.0f m", Num(d, REEL).c_str(), REEL));
        const double least = r.kind == CABLE ? CABLE_LOW : leads ? LEADS_LOW : high ? HIGH_LOW : WIRE_LOW;
        const char* what = r.kind == CABLE ? "Cable" : "Wire";
        if (h.low < .1) warn(r.id, Say("%s on the ground here. Keep it %.1f m up", what, least));
        else if (h.low < least) warn(r.id, Say("%s too low: %.1f m over the ground. Keep it %.1f m up", what, std::min(h.low, least - .1), least));
    }
    // each line as a whole
    for (const auto& [id, l] : all) {
        if (l.runs && (l.open || l.thing)) {
            const uint32_t at = l.open ? l.open : l.thing;
            if (!l.supply) warn(at, l.high ? "This line has no off-map power source" : "This line has no grid supply");
            else if (!l.pot) warn(at, l.high ? "This line feeds nothing: no substation transformer is joined to it" : "This line feeds nothing: no transformer hangs on it");
        } else if (!l.runs && l.thing) {
            const Thing* t = p.Of(l.thing & ~station::BACK);
            if (t && t->kind != STEPDOWN && !Two(t->kind)) warn(l.thing, t->kind == PLANT ? "No power line goes to this factory's hookup" : t->kind == TOWER ? "No line goes to this tower" : l.supply ? "No line goes from this supply" : l.high ? "No line goes to this one" : "No line goes to this pole");
        }
    }
    // each row of road lights
    std::vector<uint32_t> lights;
    std::vector<lamps::Pair> between;
    for (const Thing& t : p.things) if (t.kind == LAMP) lights.push_back(t.id);
    for (const Run& r : p.runs) if (r.kind == CABLE) between.push_back({ r.a, r.b });
    for (std::set<uint32_t> done; const uint32_t id : lights) if (!done.count(id)) {
        const std::vector<uint32_t> row = lamps::Row(id, lights, between);
        done.insert(row.begin(), row.end());
        const auto in = [&](uint32_t n) { return std::find(row.begin(), row.end(), n) != row.end(); };
        const bool fed = std::any_of(p.guests.begin(), p.guests.end(), in) || std::any_of(between.begin(), between.end(), [&](const lamps::Pair& c) { const Thing* o = p.Of(in(c.first) ? c.second : in(c.second) ? c.first : 0); return o && Gives(o->kind); });
        if (!fed && row.size() > 1) for (const uint32_t n : row) if (p.Of(n)->state != BUILT) { warn(n, Say("No cable goes from this row of %d road lights to a transformer or a generator", (int)row.size())); break; }
    }
    // each thing that is still to be built
    for (const Thing& t : p.things) {
        if (t.state == BUILT) continue;
        const bool cable = Cables(p, t.id) || std::count(p.guests.begin(), p.guests.end(), t.id);
        double off = 0;
        if (Two(t.kind)) {                                         // each of its sides
            bool on[2] = {};
            for (const Run& r : p.runs) if (r.kind != CABLE && (r.a == t.id || r.b == t.id)) if (const Thing* o = p.Of(r.a == t.id ? r.b : r.a)) on[Tie(t, *o) == t.back] = true;
            if (t.kind == STEPDOWN) { if (!on[0]) warn(t.id, "No high-voltage line goes to this transformer"); if (!on[1]) warn(t.id, "No line goes from this transformer to the street's poles"); }
            else if (!on[0] || !on[1]) warn(t.id, on[0] || on[1] ? "Only one of its two sides is joined to something" : "Nothing is joined to it");
        } else if (t.kind == POLE || t.kind == TOWER) {
            if (Askew(p, t, &off) && std::fabs(off) > pole::ASKEW) warn(t.id, Say("Turn this %s %.0f degrees to the %s, so its crossarm is square to the line", t.kind == TOWER ? "tower" : "pole", std::fabs(off), off > 0 ? "left" : "right"));
        } else if (t.kind == TRANSFORMER) {
            const Thing* on = Holds(p, t);
            if (!on) warn(t.id, "This transformer hangs on no pole");
            else if (on->state == BUILT && !all[lines.Of(on->id)].runs) warn(t.id, "No line goes to this transformer's pole");
            if (!cable) warn(t.id, "No cable goes from this transformer");
        } else if (t.kind == GENERATOR) { if (!cable) warn(t.id, "No cable goes from this generator"); }
        else if (Uses(t.kind) && !cable) warn(t.id, Say("No cable goes to this %s", Name(t.kind)));
    }
    return out;
}

// ---- what stands on the map by now
std::string Write(const Mark& m) { return m.tag ? Say("%u %.2f %.2f%s%s", m.tag, m.x, m.z, m.found ? " found" : "", m.trailer ? " trailer" : "") : ""; }
Mark Read(const std::string& note) {
    Mark m;
    const char* c = note.c_str();
    char *one, *two, *end;
    m.tag = (uint32_t)std::strtoul(c, &one, 10); m.x = std::strtod(one, &two); m.z = std::strtod(two, &end);
    if (one == c || two == one || end == two || !std::isfinite(m.x + m.z)) return {};
    m.found = note.find(" found") != std::string::npos; m.trailer = note.find(" trailer") != std::string::npos;
    return m;
}
static double Within(Kind k) { return k == POLE ? 2 : k == TOWER ? 3.5 : k == TRANSFORMER ? 3.2 : Hooks(k) ? .6 : k == LAMP ? 2 : Uses(k) ? 5 : 2.5; }      // m beside its plan, and it is still the one that was planned there. A transformer goes as far off as its pole, and that may be turned round
constexpr double MOVED = 1.5, STIRS = .3;                          // m from where it stood: it is another one, or was set down anew; m that do not matter
std::vector<Step> Match(const std::vector<Real>& things, const std::vector<Strung>& runs, const std::vector<Piece>& pieces, bool add) {
    std::vector<Step> out;
    struct Now { const Piece* p; Mark m; const Real* is = nullptr; State state = PLANNED; bool gone = false; };
    std::vector<Now> all, lines;
    std::set<const Real*> taken;
    for (const Piece& p : pieces) { Now n{ &p, Read(p.note) }; n.state = p.state; (Joins(p.kind) ? lines : all).push_back(n); }
    const auto flat = [](const V& a, double x, double z) { return std::hypot(a.x - x, a.z - z); };
    const auto level = [](const Real& r, const Piece& p) { return !Hooks(r.kind) || std::fabs(r.at.y - p.at.y) < Within(r.kind); };      // on a wall one can hang above another
    const auto does = [&](Step::Do what, Piece p) { out.push_back({ what, std::move(p) }); };
    const auto turn = [&](Now& n, State to) { if (n.state == to) return; n.state = to; Piece p = *n.p; p.state = to; does(Step::TURN, p); };
    const auto note = [&](const Now& n, const std::string& text) { if (n.p->note == text) return; Piece p = *n.p; p.note = text; does(Step::NOTE, p); };

    // Those that bear a mark first. A copy bears it too: what is built goes before what is planned, what was planned before what was found, the older before the newer
    std::vector<Now*> marked;
    for (Now& n : all) if (n.m.tag) marked.push_back(&n);
    std::sort(marked.begin(), marked.end(), [](const Now* a, const Now* b) { return std::tuple(a->p->state == PLANNED, a->m.found, a->p->id) < std::tuple(b->p->state == PLANNED, b->m.found, b->p->id); });
    for (Now* n : marked) for (const Real& r : things)
        if (r.tag == n->m.tag && r.kind == n->p->kind && !taken.count(&r) && flat(r.at, n->m.x, n->m.z) < MOVED && (n->p->state != PLANNED || (flat(r.at, n->p->at.x, n->p->at.z) < Within(r.kind) && level(r, *n->p)))) { n->is = &r; taken.insert(&r); break; }
    // then whatever is nearest to its place
    struct Pair { double d; Now* n; const Real* r; };
    std::vector<Pair> pairs;
    for (Now& n : all) if (!n.is) for (const Real& r : things) if (r.kind == n.p->kind && !taken.count(&r)) if (const double d = flat(r.at, n.p->at.x, n.p->at.z); d < Within(r.kind) && level(r, *n.p)) pairs.push_back({ d, &n, &r });
    std::stable_sort(pairs.begin(), pairs.end(), [](const Pair& a, const Pair& b) { return a.d < b.d; });
    for (const Pair& p : pairs) if (!p.n->is && taken.insert(p.r).second) p.n->is = p.r;

    for (Now& n : all) {
        const bool found = n.m.tag && n.m.found && n.p->state != PLANNED;      // a copy of a found one is the player's own
        if (n.is) {
            const Mark m{ n.is->tag, n.is->at.x, n.is->at.z, found, n.is->trailer };
            turn(n, BUILT);
            if (found && flat(n.is->at, n.p->at.x, n.p->at.z) > STIRS) { Piece p = *n.p; p.at = n.is->at; p.yaw = n.is->yaw; p.state = BUILT; p.note = Write(m); does(Step::MOVE, p); n.gone = true; }
            else if (n.m.tag != m.tag || n.m.found != m.found || n.m.trailer != m.trailer || flat(n.is->at, n.m.x, n.m.z) > STIRS) note(n, Write(m));
        } else if (n.m.tag) {
            // one that nobody planned goes with the thing, unless something planned hangs on it: then that has to be put right
            const bool wanted = std::any_of(lines.begin(), lines.end(), [&](const Now& l) { return !(l.m.tag && l.m.found) && (l.p->ends[0] == n.p->id || l.p->ends[1] == n.p->id); });
            if (found && !wanted) { does(Step::REMOVE, *n.p); n.gone = true; continue; }
            if (n.p->state == BUILT) turn(n, n.m.trailer || Hooks(n.p->kind) || n.p->kind == PLANT ? PLANNED : DAMAGED);      // a hookup was taken off again, and nothing of it is broken
            note(n, "");
        }
    }

    // lines and cables, by what their ends have become
    const auto of = [&](uint32_t id) -> const Now* { for (const Now& n : all) if (n.p->id == id) return &n; return nullptr; };
    std::set<const Strung*> hung;
    std::stable_sort(lines.begin(), lines.end(), [](const Now& a, const Now& b) { return (a.m.tag != 0) > (b.m.tag != 0); });
    for (Now& n : lines) {
        const Now *a = of(n.p->ends[0]), *b = of(n.p->ends[1]);
        if (!a || !b || a->gone || b->gone) continue;              // it goes along, or is looked at once its end is back
        const bool found = n.m.tag && n.m.found && n.p->state != PLANNED;
        const Strung* is = nullptr;
        if (a->is && b->is) for (const Strung& s : runs) if (s.kind == n.p->kind && !hung.count(&s) && ((s.a == a->is->tag && s.b == b->is->tag) || (s.a == b->is->tag && s.b == a->is->tag))) { is = &s; break; }
        if (is) { hung.insert(is); turn(n, BUILT); note(n, Write({ 1, 0, 0, found, false })); continue; }
        if (!n.m.tag) continue;
        if (found) { does(Step::REMOVE, *n.p); continue; }
        if (n.p->state == BUILT) turn(n, a->state == PLANNED || b->state == PLANNED ? PLANNED : DAMAGED);
        note(n, "");
    }
    if (!add) return out;
    for (const Real& r : things) if (!r.trailer && !taken.count(&r)) { Piece p; p.kind = r.kind; p.state = BUILT; p.at = r.at; p.yaw = r.yaw; p.note = Write({ r.tag, r.at.x, r.at.z, true, false }); does(Step::ADD, p); }
    const auto by = [&](uint32_t tag) { for (const Now& n : all) if (n.is && n.is->tag == tag && !n.gone) return n.p->id; return 0u; };
    for (const Strung& s : runs) if (!hung.count(&s)) if (const uint32_t a = by(s.a), b = by(s.b); a && b && a != b) { Piece p; p.kind = s.kind; p.state = BUILT; p.ends[0] = a; p.ends[1] = b; p.note = Write({ 1, 0, 0, true, false }); does(Step::ADD, p); }
    return out;
}
}
