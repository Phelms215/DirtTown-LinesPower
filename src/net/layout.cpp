#include "layout.h"
#include "../line/pole.h"
#include "grid.h"
#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <set>
#include <tuple>

namespace layout {
constexpr double PI = 3.14159265358979;
static std::string Say(const char* f, ...) { char b[200]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); return b; }
static std::string Num(double v, double limit) { return Say(std::fabs(v - limit) < 1 || v < 10 ? "%.1f" : "%.0f", v); }      // so that it never says 80 where 80 is allowed
static const char* Name(Kind k) { return k == HOUSE ? "house" : "workshop"; }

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
    s.mast[0] = get("house", "service"); s.mast[1] = get("workshop", "service");
    return s;
}
const Thing* Plan::Of(uint32_t id) const { for (const Thing& t : things) if (t.id == id) return &t; return nullptr; }
V Out(const Thing& t, const V& l) {
    const double s = std::sin(t.yaw), c = std::cos(t.yaw);
    return { t.at.x + l.x * c + l.z * s, t.at.y + l.y, t.at.z - l.x * s + l.z * c };
}
void Stand(const Sizes& s, Thing* t) {
    for (int i = 0; i < 3; i++) t->tie[i] = Out(*t, t->kind == POLE ? s.pin[i] : t->kind == SUPPLY ? s.post[i] : t->kind == GENERATOR ? s.plug[i] : t->kind == TRANSFORMER ? s.low : s.mast[t->kind == WORKSHOP]);
}
V Middle(const Thing& t) { return { (t.tie[0].x + t.tie[1].x + t.tie[2].x) / 3, (t.tie[0].y + t.tie[1].y + t.tie[2].y) / 3, (t.tie[0].z + t.tie[1].z + t.tie[2].z) / 3 }; }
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
int Strands(const Thing& a, const Thing& b) { return Carries(a.kind) && Carries(b.kind) ? 3 : 1; }
static double Sag(double flat, double spare) { return std::sqrt(3 * std::max(flat, .5) * std::max(spare, 0.) / 8); }
static double Spare(const Thing& a, const Thing& b, double metres) { return metres - (Strands(a, b) == 3 ? rope::Far(a.tie[1], b.tie[1]) : rope::Far(a.tie[0], b.tie[0])); }      // the same for all three strands
static bool Lies(const Thing& a, const Thing& b) { return a.kind == GENERATOR || b.kind == GENERATOR; }
static std::pair<V, V> Ends(const Thing& a, const Thing& b, int n) {
    if (Strands(a, b) == 1) return { a.tie[0], b.tie[0] };
    const bool flip = (a.tie[2].x - a.tie[0].x) * (b.tie[2].x - b.tie[0].x) + (a.tie[2].z - a.tie[0].z) * (b.tie[2].z - b.tie[0].z) < 0;      // its first wire goes to the third place of the other
    return { a.tie[n], b.tie[flip ? 2 - n : n] };
}
static V Point(const std::pair<V, V>& e, double sag, double t) { const auto& [a, b] = e; return { a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t - 4 * sag * t * (1 - t), a.z + (b.z - a.z) * t }; }
double Metres(const Thing& a, const Thing& b) {
    if (Strands(a, b) == 3) return rope::Far(Middle(a), Middle(b)) * SLACK;
    const double far_ = rope::Far(a.tie[0], b.tie[0]);
    return Lies(a, b) ? std::max(rope::Flat(a.tie[0], b.tie[0]) / rope::PAID, far_ * 1.01) : far_ * TIGHT;
}
double Apart(const Thing& a, const Thing& b) { return a.kind == SUPPLY || b.kind == SUPPLY ? rope::Far(Middle(a), Middle(b)) : rope::Flat(a.at, b.at); }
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
    if (kind == LINE) {
        if (!Carries(to.kind)) return "A power line goes from pole to pole, or to a grid supply";
        if (!from) return "";
        if (from->kind == SUPPLY && to.kind == SUPPLY) return "A line goes from a supply to a pole";
        for (const Run& r : p.runs) if (r.kind == LINE && ((r.a == from->id && r.b == to.id) || (r.a == to.id && r.b == from->id))) return "There is a line between these two already";
        const double d = Apart(*from, to);
        if (from->kind == SUPPLY || to.kind == SUPPLY) return d > LEADS ? Say("That is %s m. The supply's wires reach %.0f m", Num(d, LEADS).c_str(), LEADS) : "";
        return d > SPAN ? Say("That is %s m. The most is %.0f m. Put a pole between them", Num(d, SPAN).c_str(), SPAN) : d < SHORT ? Say("That is %s m. The least is %.0f m", Num(d, SHORT).c_str(), SHORT) : "";
    }
    if (!Gives(to.kind) && !Uses(to.kind)) return "A cable goes from a transformer or a generator to a house or a workshop";
    if (from && Uses(from->kind) && Uses(to.kind)) return "It goes from a building to a transformer or a generator";
    if (from && Gives(from->kind) && Gives(to.kind)) return "It goes to a house or a workshop";
    if (Uses(to.kind) && Cables(p, to.id)) return Say("This %s has a cable already", Name(to.kind));
    if (to.kind == GENERATOR && Cables(p, to.id) >= PLUGS) return "All three plugs of this generator are taken";
    if (from) if (const double d = Reach(*from, to); d > REEL) return Say("That takes %s m. A reel has %.0f m", Num(d, REEL).c_str(), REEL);
    return "";
}
bool Askew(const Plan& p, const Thing& t, double* off) {
    std::vector<pole::Other> to;
    for (const Run& r : p.runs) if (r.kind == LINE && (r.a == t.id || r.b == t.id)) if (const Thing* o = p.Of(r.a == t.id ? r.b : r.a)) if (const double x = o->at.x - t.at.x, z = o->at.z - t.at.z; std::hypot(x, z) > .1) to.push_back({ x, z });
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
    case SUPPLY: return { { "lp_supply", 1 } };
    case TRANSFORMER: return { { "lp_transformer", 1 } };
    case GENERATOR: return { { "lp_generator", 1 } };
    case HOUSE: return { { "lp_house", 1 } };
    case WORKSHOP: return { { "lp_workshop", 1 } };
    case CABLE: return { { "lp_cables", .5 } };                    // a pack has two reels, and each cable takes a whole one, however short it is
    default: break;
    }
    const Thing *a = run ? p.Of(run->a) : nullptr, *b = run ? p.Of(run->b) : nullptr;
    if (!a || !b || a->kind == SUPPLY || b->kind == SUPPLY) return {};      // a supply brings its own wire
    return { { "lp_big_reel", Metres(*a, *b) / 1000 } };
}

// ---- what is wrong
struct Lines {                                                     // which poles and supplies hang together
    std::map<uint32_t, uint32_t> up;
    uint32_t Of(uint32_t id) { uint32_t i = id; while (up.count(i) && up[i] != i) i = up[i]; return i; }
    explicit Lines(const Plan& p) {
        for (const Thing& t : p.things) if (Carries(t.kind)) up[t.id] = t.id;
        for (const Run& r : p.runs) if (r.kind == LINE && up.count(r.a) && up.count(r.b)) up[Of(r.a)] = Of(r.b);
    }
};
static const Thing* Giver(const Plan& p, const Run& r) { const Thing *a = p.Of(r.a), *b = p.Of(r.b); return a && Gives(a->kind) ? a : b && Gives(b->kind) ? b : nullptr; }
static const Thing* User(const Plan& p, const Run& r) { const Thing *a = p.Of(r.a), *b = p.Of(r.b); return a && Uses(a->kind) ? a : b && Uses(b->kind) ? b : nullptr; }
Loads Work(const Plan& p) {
    grid::Grid g;
    grid::Map m;
    Loads out;
    Lines lines(p);
    std::map<uint32_t, bool> fed;                                  // by line
    uint32_t next = 1;
    int pots = 0;
    for (const Thing& t : p.things) next = std::max(next, t.id + 1);
    for (const Run& r : p.runs) next = std::max(next, r.id + 1);
    for (const Thing& t : p.things) {
        if (t.kind == POLE) { m.poles.push_back(t.id); fed.insert({ lines.Of(t.id), false }); }
        else if (t.kind == SUPPLY) { m.sources.push_back({ t.id, grid::SUPPLY_KVA, true }); fed[lines.Of(t.id)] = true; }
        else if (t.kind == GENERATOR) m.sources.push_back({ t.id, grid::GENERATOR_KVA, false });
        else if (t.kind == HOUSE) m.users.push_back({ t.id, grid::HOUSE_TAKES.kw, grid::HOUSE_TAKES.curve, grid::HOUSE_TAKES.amps });
        else if (t.kind == WORKSHOP) m.users.push_back({ t.id, grid::WORKSHOP_TAKES.kw, grid::WORKSHOP_TAKES.curve, grid::WORKSHOP_TAKES.amps });
        else {
            const Thing* on = Holds(p, t);
            m.pots.push_back({ t.id, on ? on->id : 0, t.wire >= 0 ? t.wire : pots % 3 });      // a crew takes the three wires in turn
            pots++;
        }
        if (t.kind == SUPPLY || Gives(t.kind)) g.switches[t.id].on = true;
    }
    for (const Run& r : p.runs) {
        const Thing *a = p.Of(r.a), *b = p.Of(r.b);
        if (!a || !b) continue;
        const double metres = r.metres > 0 ? r.metres : Metres(*a, *b);
        if (r.kind == LINE) { grid::Wire w; w.id = r.id; w.a = r.a; w.b = r.b; w.metres = metres; m.wires.push_back(w); }
        else if (const Thing *from = Giver(p, r), *to = User(p, r); from && to) m.cables.push_back({ r.id, from->id, to->id, metres });
    }
    for (const Guest& o : p.guests) {
        const Thing* on = p.Of(o.on);
        if (!on) continue;
        if (on->kind == POLE) {
            grid::Wire w;
            w.id = next++; w.a = next++; w.b = on->id; w.metres = o.metres;
            m.sources.push_back({ w.a, o.kw > 0 ? o.kw : grid::SUPPLY_KVA, true });      // 0: just now, no wind perhaps
            g.switches[w.a].on = true;
            m.wires.push_back(w); fed[lines.Of(on->id)] = true;
        } else if (Gives(on->kind)) { const uint32_t to = next++; m.users.push_back({ to, o.kw, "flat", o.amps }); m.cables.push_back({ next++, on->id, to, o.metres }); }
    }
    for (const auto& [line, has] : fed) if (!has) {
        grid::Wire w;
        w.id = next++; w.a = next++; w.b = line; w.metres = 1;
        m.sources.push_back({ w.a, grid::SUPPLY_KVA, true }); g.switches[w.a].on = true;
        m.wires.push_back(w);
    }
    g.Set(m);
    for (int hour = 12; hour <= 18; hour++) {                      // at every other hour both a house and a workshop take less than at one of these
        g.Step(0, hour);
        for (const grid::User& u : m.users) if (p.Of(u.id)) { Load& l = out[u.id]; const double v = g.Volts(u.id); l.kw = std::max(l.kw, g.Kw(u.id)); l.volts = hour == 12 ? v : std::min(l.volts, v); }
        for (const grid::Pot& t : m.pots) {
            double kw = 0;
            for (const grid::Cable& c : m.cables) if (c.from == t.id) kw += g.Kw(c.to);
            Load& l = out[t.id];
            l.kw = std::max(l.kw, kw); l.use = std::max(l.use, g.Use(t.id));
        }
        for (const grid::Source& s : m.sources) if (p.Of(s.id)) { Load& l = out[s.id]; l.kw = std::max(l.kw, g.Kw(s.id)); l.use = std::max(l.use, g.Kw(s.id) / s.kva); }
    }
    for (const Thing& t : p.things) if (t.kind == SUPPLY || t.kind == GENERATOR) out[t.id].fed = true; else if (const Thing* on = t.kind == TRANSFORMER ? Holds(p, t) : nullptr) out[t.id].fed = fed[lines.Of(on->id)];
    for (const Run& r : p.runs) if (r.kind == CABLE) if (const Thing *from = Giver(p, r), *to = User(p, r); from && to) out[to->id].fed |= out[from->id].fed;
    return out;
}
std::vector<Warning> Check(const Plan& p, const Loads& loads, const rope::Ground& g) {
    std::vector<Warning> out;
    const auto warn = [&](uint32_t id, std::string text) { out.push_back({ id, std::move(text) }); };
    const auto load = [&](uint32_t id) { const auto i = loads.find(id); return i == loads.end() ? Load{} : i->second; };
    struct Line { uint32_t open = 0, thing = 0; bool supply = false, runs = false, pot = false; };      // open: a stretch that is not built yet
    std::map<uint32_t, Line> all;
    Lines lines(p);
    for (const Thing& t : p.things) {
        if (Carries(t.kind)) { Line& l = all[lines.Of(t.id)]; l.supply |= t.kind == SUPPLY; if (t.state != BUILT) l.thing = t.id; }
        else if (t.kind == TRANSFORMER) if (const Thing* on = Holds(p, t)) all[lines.Of(on->id)].pot = true;
    }
    for (const Guest& o : p.guests) if (const Thing* on = p.Of(o.on); on && on->kind == POLE) all[lines.Of(on->id)].supply = true;
    // each stretch
    for (const Run& r : p.runs) {
        const Thing *a = p.Of(r.a), *b = p.Of(r.b);
        if (!a || !b) continue;
        if (r.kind == LINE) { Line& l = all[lines.Of(r.a)]; l.runs = true; if (r.state != BUILT) l.open = r.id; }
        if (r.state == BUILT) continue;
        const Hung h = Look(*a, *b, r.metres, g);
        const bool leads = a->kind == SUPPLY || b->kind == SUPPLY;
        if (r.kind == LINE) {
            const double d = Apart(*a, *b);
            if (leads && d > LEADS) warn(r.id, Say("Too far from the supply: %s m. Its wires reach %.0f m", Num(d, LEADS).c_str(), LEADS));
            if (!leads && d > SPAN) warn(r.id, Say("Span too long: %s m. The most is %.0f m", Num(d, SPAN).c_str(), SPAN));
            if (!leads && d < SHORT) warn(r.id, Say("Span too short: %s m. The least is %.0f m", Num(d, SHORT).c_str(), SHORT));
        } else if (const double d = Reach(*a, *b); d > REEL) warn(r.id, Say("Cable too long: %s m. A reel has %.0f m", Num(d, REEL).c_str(), REEL));
        const double least = r.kind == CABLE ? CABLE_LOW : leads ? LEADS_LOW : WIRE_LOW;
        const char* what = r.kind == CABLE ? "Cable" : "Wire";
        if (h.low < .1) warn(r.id, Say("%s on the ground here. Keep it %.1f m up", what, least));
        else if (h.low < least) warn(r.id, Say("%s too low: %.1f m over the ground. Keep it %.1f m up", what, std::min(h.low, least - .1), least));
    }
    // each line as a whole
    for (const auto& [id, l] : all) {
        if (l.runs && (l.open || l.thing)) {
            const uint32_t at = l.open ? l.open : l.thing;
            if (!l.supply) warn(at, "This line has no grid supply");
            else if (!l.pot) warn(at, "This line feeds nothing: no transformer hangs on it");
        } else if (!l.runs && l.thing) warn(l.thing, l.supply ? "No line goes from this supply" : "No line goes to this pole");
    }
    // each thing, and what is joined to it
    for (const Thing& t : p.things) {
        bool open = t.state != BUILT;                              // something about it is still to be built
        int cables = 0;
        for (const Run& r : p.runs) if (r.kind == CABLE && (r.a == t.id || r.b == t.id)) {
            const Thing* o = p.Of(r.a == t.id ? r.b : r.a);
            cables++; open |= r.state != BUILT || (o && o->state != BUILT);
        }
        for (const Guest& o : p.guests) cables += o.on == t.id;
        const Load l = load(t.id);
        if (t.kind == POLE) {
            double off = 0;
            if (t.state != BUILT && Askew(p, t, &off) && std::fabs(off) > pole::ASKEW) warn(t.id, Say("Turn this pole %.0f degrees to the %s, so its crossarm is square to the line", std::fabs(off), off > 0 ? "left" : "right"));
        } else if (t.kind == TRANSFORMER) {
            const Thing* on = Holds(p, t);
            if (!on) { if (t.state != BUILT) warn(t.id, "This transformer hangs on no pole"); }
            else if (t.state != BUILT && on->state == BUILT && !all[lines.Of(on->id)].runs) warn(t.id, "No line goes to this transformer's pole");
            if (t.state != BUILT && !cables) warn(t.id, "No cable goes from this transformer");
            if (open && l.use > 1) warn(t.id, Say("Too much on this transformer: %s kW. The most is %.0f", Num(l.kw, grid::POT_KVA).c_str(), grid::POT_KVA));
        } else if (t.kind == SUPPLY || t.kind == GENERATOR) {
            const bool gen = t.kind == GENERATOR;
            const double most = gen ? grid::GENERATOR_KVA : grid::SUPPLY_KVA;
            if (gen && t.state != BUILT && !cables) warn(t.id, "No cable goes from this generator");
            if ((open || (!gen && (all[lines.Of(t.id)].open || all[lines.Of(t.id)].thing))) && l.use > 1) warn(t.id, Say("Too much on this %s: %s kW. The most is %.0f", gen ? "generator" : "supply", Num(l.kw, most).c_str(), most));
        } else {
            if (t.state != BUILT && !cables) warn(t.id, Say("No cable goes to this %s", Name(t.kind)));
            if (open && l.fed && l.volts < VOLTS_LOW) warn(t.id, Say("Only %.0f V at this %s. It takes %.0f at least", l.volts, Name(t.kind), VOLTS_LOW));
        }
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
static double Within(Kind k) { return k == POLE ? 2 : k == TRANSFORMER ? 3.2 : Uses(k) ? 5 : 2.5; }      // m beside its plan, and it is still the one that was planned there. A transformer goes as far off as its pole, and that may be turned round
constexpr double MOVED = 1.5, STIRS = .3;                          // m from where it stood: it is another one, or was set down anew; m that do not matter
std::vector<Step> Match(const std::vector<Real>& things, const std::vector<Strung>& runs, const std::vector<Piece>& pieces, bool add) {
    std::vector<Step> out;
    struct Now { const Piece* p; Mark m; const Real* is = nullptr; State state = PLANNED; bool gone = false; };
    std::vector<Now> all, lines;
    std::set<const Real*> taken;
    for (const Piece& p : pieces) { Now n{ &p, Read(p.note) }; n.state = p.state; (p.kind == LINE || p.kind == CABLE ? lines : all).push_back(n); }
    const auto flat = [](const V& a, double x, double z) { return std::hypot(a.x - x, a.z - z); };
    const auto does = [&](Step::Do what, Piece p) { out.push_back({ what, std::move(p) }); };
    const auto turn = [&](Now& n, State to) { if (n.state == to) return; n.state = to; Piece p = *n.p; p.state = to; does(Step::TURN, p); };
    const auto note = [&](const Now& n, const std::string& text) { if (n.p->note == text) return; Piece p = *n.p; p.note = text; does(Step::NOTE, p); };

    // Those that bear a mark first. A copy bears it too: what is built goes before what is planned, what was planned before what was found, the older before the newer
    std::vector<Now*> marked;
    for (Now& n : all) if (n.m.tag) marked.push_back(&n);
    std::sort(marked.begin(), marked.end(), [](const Now* a, const Now* b) { return std::tuple(a->p->state == PLANNED, a->m.found, a->p->id) < std::tuple(b->p->state == PLANNED, b->m.found, b->p->id); });
    for (Now* n : marked) for (const Real& r : things)
        if (r.tag == n->m.tag && r.kind == n->p->kind && !taken.count(&r) && flat(r.at, n->m.x, n->m.z) < MOVED && (n->p->state != PLANNED || flat(r.at, n->p->at.x, n->p->at.z) < Within(r.kind))) { n->is = &r; taken.insert(&r); break; }
    // then whatever is nearest to its place
    struct Pair { double d; Now* n; const Real* r; };
    std::vector<Pair> pairs;
    for (Now& n : all) if (!n.is) for (const Real& r : things) if (r.kind == n.p->kind && !taken.count(&r)) if (const double d = flat(r.at, n.p->at.x, n.p->at.z); d < Within(r.kind)) pairs.push_back({ d, &n, &r });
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
            if (n.p->state == BUILT) turn(n, n.m.trailer ? PLANNED : DAMAGED);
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
