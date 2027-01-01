#include "plan.h"
#include "api.h"
#include "cables.h"
#include "host.h"
#include "jobs.h"
#include "line/pole.h"
#include "loads.h"
#include "meters.h"
#include "net/hookups.h"
#include "net/layout.h"
#include "plants.h"
#include "poles.h"
#include "pots.h"
#include "tags.h"
#include "towers.h"
#include "wires.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <tuple>
#include <windows.h>

using namespace host;
using rope::V;
namespace plan {
static_assert(layout::PLANNED == (int)PLAN_PLANNED && layout::BUILT == (int)PLAN_BUILT && layout::DAMAGED == (int)PLAN_DAMAGED && layout::REEL == cables::METRES);
constexpr unsigned LOOKS = 60, AFTER = 400;                        // ticks from look to look at what stands there; and before the first, for everything to be in its place again
constexpr const char *SECTION = "power", *TYPES = "power.", *MARK = "power.stands";      // the last: our note on a piece

struct Sort { layout::Kind kind; const char *type, *title, *about; float w, l, h, step; const char* model; };
static const Sort SORTS[] = {
    { layout::SUPPLY, "power.supply", "Grid supply", "Where a line gets its power. Stand it within 25 m of the first pole.", 2.7f, 1.9f, 2.8f, 10, "supply" },
    { layout::POLE, "power.pole", "Wood pole, 12 m", "Carries the wire. Drag a row of them and the line hangs between. The long side of its box is the crossarm.", 2.5f, .4f, 10.2f, (float)layout::STEP, "pole" },
    { layout::TOWER, "power.tower", "Steel tower, 19 m", "Goes up in four sections. A section that a crane brings close to its place here goes on by itself.", 9.6f, 2.6f, 19.3f, 100, "tower" },
    { layout::HIGHLINE, "power.hvline", "High-voltage line", "Three wires from tower to tower, 120 m at most, and between the pieces of a substation, 40 m at most.", .044f, 0, 0, 0, nullptr },
    { layout::SOURCE, "power.hv_source", "Off-map power source", "Where the power comes from. Begins a substation, or a line of towers. It stands within 40 m of the first tower.", 4.3f, 1.7f, 4.0f, 10, "hv_source" },
    { layout::OPENER, "power.hv_switch", "Disconnect switch", "Opens so far that one sees it. Goes before a breaker.", 4.0f, 1.9f, 3.7f, 10, "hv_switch" },
    { layout::BREAKER, "power.hv_breaker", "Circuit breaker", "Switches the high-voltage line on and off. One side to the source, the other to the transformer.", 4.1f, 2.0f, 3.3f, 10, "hv_breaker" },
    { layout::STEPDOWN, "power.hv_transformer", "Substation transformer", "Turns the power of the towers into what the wood poles carry. Its arrow looks to the street.", 3.6f, 2.6f, 4.0f, 10, "hv_transformer" },
    { layout::FRAME, "power.hv_frame", "Dead-end frame", "Where the line from the towers comes down.", 9.9f, 2.5f, 9.6f, 10, "hv_frame" },
    { layout::BUS, "power.hv_bus", "Bus stand", "Three tubes, 6 m long. Carries the power on between two pieces.", 3.8f, 6.0f, 3.7f, 10, "hv_bus" },
    { layout::CONTROL, "power.hv_house", "Control house", "Its board says what the substation still wants, and switches the breaker.", 2.9f, 5.6f, 2.9f, 10, "hv_house" },
    { layout::LINE, "power.line", "Power line", "Three wires from pole to pole, 80 m at most. The first pole goes to a grid supply or a substation transformer.", .032f, 0, 0, 0, nullptr },
    { layout::TRANSFORMER, "power.transformer", "Transformer, 25 kVA", "Hangs on a pole and gives power to the buildings near it. Click on the pole.", .6f, .66f, 1.4f, (float)layout::STEP, "transformer" },
    { layout::CABLE, "power.cable", "Service cable", "From a transformer or a generator to the power hookup of a building or to a road light, and from one road light to the next. A reel has 60 m.", .04f, 0, 0, 0, nullptr },
    { layout::HOUSE, "power.house", "House, 8 x 6 m", "Wants power. The cable goes to the mast on its side.", 8, 6, 4.8f, 20, "house" },
    { layout::WORKSHOP, "power.workshop", "Workshop, 14 x 9 m", "Wants power. The cable goes to the mast on its side.", 14, 9, 5.4f, 24, "workshop" },
    { layout::GENERATOR, "power.generator", "Generator, 60 kVA", "Power where there is no line. It has plugs for three cables.", 1.1f, 2.6f, 1.7f, 10, "generator" },
    { layout::LAMP, "power.road_light", "Road light, 7 m", "Has its own pole, for a road without a power line. Drag a row of them along the road and the cable hangs between. One of them goes to a transformer or a generator.", 1.1f, 1.1f, 6.9f, (float)layout::LAMP_STEP, "road_light" },
};
static const std::vector<Sort>& Sorts() {                          // with the hookups. Those have no models: they look as hookups.cpp says
    static const std::vector<Sort> all = [] {
        std::vector<Sort> v(std::begin(SORTS), std::end(SORTS));
        for (const hookups::Hookup& h : hookups::All()) { Sort s{ h.kind, h.type, h.title, h.about, 0, 0, 0, 10, nullptr }; looks::Sizes(h.look, &s.w, &s.l, &s.h); if (layout::Hooks(h.kind)) s.l /= 2; v.push_back(s); }
        return v;
    }();
    return all;
}
static const Sort* Of(const char* type) { for (const Sort& s : Sorts()) if (!strcmp(s.type, type)) return &s; return nullptr; }
static const Sort& Of(layout::Kind k) { for (const Sort& s : Sorts()) if (s.kind == k) return s; return SORTS[0]; }
using layout::Joins;

static layout::Sizes sizes;
static layout::Plan drawn;                                         // the plan, as it was when `seen`
static grid::Grid net;                                             // who has power in it
static unsigned seen = 0, seen_at = 0;
static bool fresh = false, worked = false;                         // drawn is what Planner has; net goes with it
static double Ground(double x, double z) { return planner->Ground(x, z); }
static double Yaw(const float ahead_[3]) { return std::atan2(ahead_[0], ahead_[2]); }

// ---- the plan, with what is built where it really stands
static std::string Note(uint32_t id) { char s[96] = ""; planner->Note(id, MARK, s, sizeof s); return s; }
static std::vector<PlanPiece> Pieces() {
    std::vector<PlanPiece> v((size_t)std::max(0, planner->Pieces(TYPES, nullptr, 0)));
    v.resize((size_t)std::clamp(planner->Pieces(TYPES, v.data(), (int)v.size()), 0, (int)v.size()));
    return v;
}
static bool Really(uint32_t tag, layout::Thing* t) {               // where that one is, and where its wires and cables are tied
    const tags::Thing* g = tags::Of(tag);
    machine::Part b;
    double p[3];
    if (layout::Hooks(t->kind)) {
        const mounts::Mount* m = meters::Of(tag);
        if (!m) return false;
        t->at = mounts::Planned(m->sort, m->on); t->yaw = m->on.yaw; t->mast = m->top;
        t->tie[0] = t->tie[1] = t->tie[2] = m->Tie();
        return true;
    }
    if (!g) return false;
    if (t->kind == layout::PLANT) {
        const plant::Set* s = plants::With(tag);
        if (!s || !s->Whole() || !wires::Pins(s->id[plant::FRAME], t->tie)) return false;
        t->at = s->at; t->yaw = s->yaw;
        return true;
    }
    if (t->kind == layout::TOWER) {
        const towers::Tower* o = towers::Of(tag);
        if (!o) return false;
        t->at = wires::Of(o->foot); t->yaw = o->yaw;
        layout::Stand(sizes, t);
        return true;
    }
    if (t->kind == layout::POLE) {
        const poles::Pole* o = poles::Of(tag);
        if (!o || !wires::Pins(tag, t->tie)) return false;
        const double y = Ground(o->at[0], o->at[2]);
        t->at = { o->at[0], std::isfinite(y) ? y : o->at[1] + pole::RIGHT_DEPTH, o->at[2] }; t->yaw = std::atan2(o->front[0], o->front[2]);
        return true;
    }
    if (!machine::Body(g->m, g->item == "lp_generator_trailer" ? "frame" : "thing", &b)) return false;
    t->at = wires::Of(b.at); t->yaw = Yaw(b.forward);
    if (t->kind == layout::CONTROL) return true;
    if (t->kind == layout::SUPPLY || layout::High(t->kind)) return wires::Pins(tag, t->tie) && (!layout::Two(t->kind) || wires::Pins(tag, t->back, nullptr, 1));
    if (t->kind == layout::TRANSFORMER) {
        const pots::Pot* o = pots::Of(tag);
        if (!o || !pots::Low(*o, p)) return false;
        t->tie[0] = t->tie[1] = t->tie[2] = wires::Of(p);
        return true;
    }
    for (int i = 0; i < 3; i++) {
        if (!World(g->m, host::At(g->item.c_str() + 3, t->kind == layout::GENERATOR ? Says("plug_%d", i + 1).c_str() : "service"), p)) return false;
        t->tie[i] = wires::Of(p);
    }
    return true;
}
static void Read() {
    if (fresh && seen == planner->Changes() && ticks - seen_at < 120) return;
    seen = planner->Changes(); seen_at = ticks; fresh = true; worked = false;
    drawn = {};
    std::map<uint32_t, uint32_t> tag;
    for (const PlanPiece& p : Pieces()) {
        const Sort* s = Of(p.type);
        if (!s) continue;
        const layout::State state = (layout::State)p.state;
        if (Joins(s->kind)) { if (p.ends[0] && p.ends[1]) drawn.runs.push_back({ p.id, s->kind, state, p.ends[0], p.ends[1], 0 }); continue; }
        layout::Thing t;
        if (layout::Hooks(s->kind)) t.mast = planner->Option(&p, "mast");
        t.id = p.id; t.kind = s->kind; t.state = state; t.at = t.drawn = wires::Of(p.at); t.yaw = p.yaw;
        if (state == layout::BUILT && site) if (const uint32_t k = layout::Read(Note(p.id)).tag) {
            layout::Thing real = t;
            if (Really(k, &real)) { drawn.things.push_back(real); tag[p.id] = k; continue; }
        }
        layout::Stand(sizes, &t);
        drawn.things.push_back(t);
    }
    if (tag.empty()) return;
    for (layout::Run& r : drawn.runs) if (r.state == layout::BUILT && tag.count(r.a) && tag.count(r.b)) {
        const auto end = [&](uint32_t t) { const plant::Set* s = plants::With(t); return s && s->id[plant::FRAME] ? s->id[plant::FRAME] : t; };      // the line is tied to a factory's frame
        const uint32_t a = end(tag[r.a]), b = end(tag[r.b]);
        if (r.kind != layout::CABLE) { for (const wires::Span& s : wires::All()) if (s.Up() && ((s.end[0] == a && s.end[1] == b) || (s.end[0] == b && s.end[1] == a))) r.metres = s.metres; }
        else for (const cables::Cable& c : cables::All()) if (uint32_t from, to; cables::Building(c, &from, &to) && ((from == a && to == b) || (from == b && to == a))) r.metres = c.metres;
    }
    // what other mods brought, where it is joined to one of these
    std::map<uint32_t, uint32_t> piece;
    for (const auto& [id, t] : tag) piece[t] = id;
    for (const guests::Thing& o : api::Guests().All()) {
        if (o.kind == guests::LINE) { for (const wires::Span& s : wires::All()) for (int e = 0; e < 2; e++) if (s.Up() && s.end[e] == o.id && piece.count(s.end[1 - e])) drawn.guests.push_back(piece[s.end[1 - e]]); }
        else if (o.kind == guests::BUILDING) for (const cables::Cable& c : cables::All()) if (uint32_t from, to; cables::Building(c, &from, &to) && to == o.id && piece.count(from)) drawn.guests.push_back(piece[from]);
        if (o.kind == guests::LOW) for (const cables::Cable& c : cables::All()) for (int e = 0; e < 2; e++) if (c.Up() && c.end[e].id == o.id && piece.count(c.end[1 - e].id)) drawn.guests.push_back(piece[c.end[1 - e].id]);
    }
}
static std::string Missing(uint32_t id) {                          // for it to have power. "": nothing
    if (!worked) { net = layout::Net(drawn); worked = true; }
    const layout::Thing* t = drawn.Of(id);
    const std::string why = net.Why(t ? layout::Meter(*t) : id);
    return t && t->kind == layout::LAMP && why == grid::NO_CABLE && std::any_of(drawn.runs.begin(), drawn.runs.end(), [&](const layout::Run& r) { return r.a == id || r.b == id; }) ? "No cable goes from this row to a transformer or a generator" : why;
}

// ---- what Planner asks
static int No(char* why, int n, const std::string& what) { if (why && n > 0) snprintf(why, (size_t)n, "%s", what.c_str()); return 0; }
static int PlacePole(PlanPiece* p, char* why, int n) {
    Read();
    return layout::Pole(drawn, p->at[0], p->at[2], layout::APART) ? No(why, n, "There is a pole already. To go on from it, draw a line") : 1;
}
static int PlaceTower(PlanPiece* p, char* why, int n) {
    Read();
    for (const layout::Thing& t : drawn.things) if (t.kind == layout::TOWER && std::hypot(t.at.x - p->at[0], t.at.z - p->at[2]) < 6) return No(why, n, "There is a tower already. To go on from it, draw a high-voltage line");
    return 1;
}
static int PlaceLamp(PlanPiece* p, char* why, int n) {
    Read();
    for (const layout::Thing& t : drawn.things) if (t.kind == layout::LAMP && std::hypot(t.at.x - p->at[0], t.at.z - p->at[2]) < layout::LAMP_APART) return No(why, n, "There is a road light already. To go on from it, draw a service cable");
    return 1;
}
static int PlaceTransformer(PlanPiece* p, char* why, int n) {
    Read();
    const layout::Thing* on = layout::Pole(drawn, p->at[0], p->at[2], 4);
    if (!on) return No(why, n, "It hangs on a pole. Click on one");
    if (layout::On(drawn, *on)) return No(why, n, "That pole has a transformer already");
    const V at = layout::Out(*on, sizes.hung);
    p->at[0] = at.x; p->at[1] = at.y; p->at[2] = at.z; p->yaw = (float)on->yaw;
    return 1;
}
static int Join(const char* type, const PlanPiece* from, const PlanPiece* to, char* why, int n) {
    Read();
    const Sort* s = Of(type);
    const layout::Thing *a = from ? drawn.Of(from->id) : nullptr, *b = drawn.Of(to->id);
    if (!s || (from && !a)) return No(why, n, "It cannot begin there");
    if (!b) return No(why, n, s->kind == layout::HIGHLINE ? "A high-voltage line goes from tower to tower, or to a piece of a substation" : s->kind == layout::LINE ? "A power line goes from pole to pole, to a grid supply or to a factory's hookup" : "A cable goes from a transformer or a generator to the power hookup of a building, or to a road light");
    const std::string no = layout::May(drawn, s->kind, a, *b);
    return no.empty() ? 1 : No(why, n, no);
}
static bool Ends(const PlanPiece* p, const layout::Thing** a, const layout::Thing** b, double* metres) {
    Read();
    *a = drawn.Of(p->ends[0]); *b = drawn.Of(p->ends[1]); *metres = 0;
    for (const layout::Run& r : drawn.runs) if (p->id && r.id == p->id) *metres = r.metres;
    return *a && *b;
}
static int Path(const PlanPiece* p, int strand, PlanPoint* out, int most) {
    const layout::Thing *a, *b;
    double metres;
    if (!Ends(p, &a, &b, &metres)) return 0;
    const std::vector<V> v = layout::Strand(*a, *b, metres, strand, std::clamp((int)(rope::Flat(a->at, b->at) / 3), 6, 26), Ground);
    const int n = std::min((int)v.size(), most);
    for (int i = 0; i < n; i++) out[i] = { v[(size_t)i].x, v[(size_t)i].y, v[(size_t)i].z };
    return n;
}
struct Lines {                                                     // the facts about a piece, one after the other
    PlanFact* out;
    int most, n = 0;
    void Add(const char* title, const std::string& text) { if (n < most) { snprintf(out[n].title, sizeof out[n].title, "%s", title); snprintf(out[n].text, sizeof out[n].text, "%s", text.c_str()); n++; } }
};
static int RunFacts(const PlanPiece* p, PlanFact* out, int most) {
    const layout::Thing *a, *b;
    double metres;
    Lines l{ out, most };
    const Sort* s = Of(p->type);
    if (!s || !Ends(p, &a, &b, &metres)) return 0;
    const layout::Hung h = layout::Look(*a, *b, metres, Ground);
    l.Add(s->kind != layout::CABLE ? "Wire" : "Cable", Says(s->kind != layout::CABLE ? "%.0f m" : "%.0f of 60 m", h.metres));
    if (h.low > 1e8) { if (s->kind == layout::CABLE) l.Add("It lies", "on the ground"); return l.n; }
    l.Add("Sag", Says("%.1f m", h.sag));
    l.Add("Lowest", h.low < .1 ? "on the ground" : Says("%.1f m over the ground", h.low));
    return l.n;
}
static int Facts(const PlanPiece* p, PlanFact* out, int most) {
    Read();
    Lines l{ out, most };
    const layout::Thing* t = drawn.Of(p->id);
    if (!t) return 0;
    double off = 0;
    switch (t->kind) {
    case layout::POLE:
        l.Add("Hole", Says("%.1f m deep", pole::RIGHT_DEPTH));
        l.Add("Crossarm", !layout::Askew(drawn, *t, &off) ? "no line yet" : std::fabs(off) < 5 ? "square to the line" : Says("turn it %.0f deg %s", std::fabs(off), off > 0 ? "left" : "right"));
        if (layout::On(drawn, *t)) l.Add("Carries", "a transformer");
        break;
    case layout::TOWER:
        l.Add("Goes up in", "4 sections, with a crane");
        l.Add("Crossarm", !layout::Askew(drawn, *t, &off) ? "no line yet" : std::fabs(off) < 5 ? "square to the line" : Says("turn it %.0f deg %s", std::fabs(off), off > 0 ? "left" : "right"));
        break;
    case layout::STEPDOWN: { const std::string no = Missing(t->id); l.Add("Weight", "2.9 t"); l.Add("Power", no.empty() ? "yes" : no); break; }
    case layout::SOURCE: case layout::OPENER: case layout::BREAKER: case layout::FRAME: case layout::BUS: case layout::CONTROL: break;
    case layout::SUPPLY: case layout::GENERATOR: break;            // these have it of themselves
    default: {
        const std::string no = Missing(t->id);
        l.Add("Power", no.empty() ? "yes" : no);
        if (const hookups::Hookup* h = hookups::Of(t->kind)) l.Add("Goes with", h->box);
    }
    }
    return l.n;
}
static int HookupFaces(const PlanPiece* p, PlanFace* out, int most) {
    const hookups::Hookup* h = hookups::Of(p->type);
    if (!h) return 0;
    const int n = looks::Faces(hookups::Look(*h, planner->Option(p, "mast")), out, most);
    if (!layout::Hooks(h->kind)) return n;
    float w, l, high;                                              // Planner has the middle of a thing on a wall half its depth out from it
    looks::Sizes(h->look, &w, &l, &high);
    for (int i = 0; i < n; i++) for (PlanPoint& q : out[i].p) q.z -= l / 4;
    return n;
}
static int Needs(const PlanPiece* p, PlanNeed* out, int most) {
    Read();
    const Sort* s = Of(p->type);
    int n = 0;
    if (!s) return 0;
    const layout::Run r{ p->id, s->kind, layout::PLANNED, p->ends[0], p->ends[1], 0 };
    for (const layout::Need& k : layout::Needs(drawn, s->kind, &r)) if (n < most) { snprintf(out[n].item, sizeof out[n].item, "%s", k.item); out[n++].amount = k.amount; }
    return n;
}
static void Check() {
    fresh = false;                                                 // the ground may have been dug since
    Read();
    for (const layout::Warning& w : layout::Check(drawn, Ground)) planner->Warn(w.id, w.text.c_str());
}
// Planner has a street light of its own. Ours is what one buys for it
constexpr const char* STREET = "site.streetlight";
static int StreetNeeds(const PlanPiece*, PlanNeed* out, int most) { if (most < 1) return 0; out[0] = {}; snprintf(out[0].item, sizeof out[0].item, "lp_road_light"); out[0].amount = 1; return 1; }
static void TellStreet() {
    std::vector<PlanKind> kinds((size_t)std::max(0, planner->Kinds(nullptr, 0)));
    kinds.resize((size_t)std::clamp(planner->Kinds(kinds.data(), (int)kinds.size()), 0, (int)kinds.size()));
    for (PlanKind& k : kinds) if (!strcmp(k.type, STREET)) { k.needs = StreetNeeds; if (!planner->Tell(&k)) ml->Log(MOD, "Planner did not take what a street light needs"); return; }
}
static void Tell() {
    TellStreet();
    sizes = layout::Measure(host::At);
    if (!sizes.whole) { ml->Log(MOD, "nothing for Planner: lines_power_models/figures.toml is not whole. Unpack the mod again"); return; }
    const PlanSection section = { SECTION, "Power", layout::COLOR, Check };
    planner->Section(&section);
    const bool menu = planner->version >= 4;                       // it has a menu with tabs
    if (menu) for (const auto& [path, title, order] : { std::tuple{ "power", "Power", 40 }, { "power/supports", "Supports", 1 }, { "power/equipment", "Equipment", 2 }, { "power/lines", "Wire", 3 }, { "power/accessories", "Accessories", 4 }, { "power/service", "Breakers & meters", 5 }, { "exterior/hookups", "Hookups", 9 } }) planner->Tab(path, title, order);
    for (const Sort& s : Sorts()) {
        const hookups::Hookup* hookup = hookups::Of(s.kind);
        if (hookup && !menu) continue;                             // an older Planner has no walls to hang them on
        const std::string model = folder + "lines_power_models/lp_plan_" + (s.model ? s.model : ""), bars = model + ".mesh", solid = model + "_solid.mesh";
        PlanKind k = {};
        k.type = s.type; k.title = s.title; k.about = s.about; k.section = SECTION; k.flags = PLAN_FREE;
        const bool finished = s.kind == layout::HOUSE || s.kind == layout::WORKSHOP;      // not to be had any more: only for plans and maps that have one
        if (finished) k.flags |= PLAN_HIDDEN;
        k.w = s.w; k.l = s.l; k.h = s.h; k.step = s.step; k.needs = Needs;
        if (Joins(s.kind)) { k.shape = PLAN_LINE; k.join = Join; k.path = Path; k.facts = RunFacts; }
        else { k.shape = PLAN_THING; k.facts = Facts; if (!hookup) { k.model = bars.c_str(); k.solid = solid.c_str(); } }
        if (s.kind == layout::POLE) { k.link = "power.line"; k.place = PlacePole; }
        if (s.kind == layout::TOWER) { k.link = "power.hvline"; k.place = PlaceTower; }
        if (s.kind == layout::LAMP) { k.link = "power.cable"; k.place = PlaceLamp; }
        if (s.kind == layout::TRANSFORMER) k.place = PlaceTransformer;
        static const PlanOption MAST = { "mast", "Pipe up to", "m", 1, 9, .2, hookups::MAST };
        std::string about = s.about;
        if (hookup) { about += std::string(" Goes with: ") + hookup->box + "."; k.about = about.c_str(); }
        if (layout::Hooks(s.kind)) { k.flags |= PLAN_ON_WALL; k.options = &MAST; k.option_count = 1; }
        if (!planner->Tell(&k)) ml->Log(MOD, "Planner did not take %s: its own lines in this log say why", s.type);
        if (!menu || finished) continue;
        if (hookup) { PlanForm f = {}; f.size = sizeof f; f.type = s.type; f.color = 0x9AA4AC; f.faces = HookupFaces; planner->Form(&f); planner->Under(s.type, "power/service, exterior/hookups"); continue; }
        const char* under = "power/equipment";
        switch (s.kind) {
        case layout::POLE: case layout::TOWER: case layout::FRAME: case layout::BUS: under = "power/supports"; break;
        case layout::LINE: case layout::HIGHLINE: case layout::CABLE: under = "power/lines"; break;
        case layout::TRANSFORMER: under = "power/equipment, power/accessories"; break;      // it hangs on a pole
        default: break;
        }
        planner->Under(s.type, under);
    }
}

// ---- what stands on the map
struct Rest { V at{}; bool stands = false; };                      // of what is set down: where it came to rest
static std::map<uint32_t, Rest> rests;
static bool looked = false;
static bool Rests(const tags::Thing& t, const char* body, double* yaw_) {      // upright on the ground, on no hook and no truck, and no longer moving
    machine::Part b;
    Rest& r = rests[t.id];
    if (!machine::Body(t.m, body, &b)) return r.stands = false;
    const V now = wires::Of(b.at);
    const double g = game::Ground(site, now.x, now.z), moved = rope::Far(now, r.at);
    *yaw_ = Yaw(b.forward);
    if (b.up[1] < .97f || !std::isfinite(g) || std::fabs(now.y - g) > (t.item == "lp_house" || t.item == "lp_workshop" ? 1.2 : .8) || loads::PullOn(t.m) > 500) { r = { now, false }; return false; }
    if (moved < .05) r.stands = true;
    else if (!r.stands || moved > 1.5) r = { now, false };         // a push does not make it another one
    return r.stands;
}
static std::vector<layout::Real> Standing() {
    static const struct { const char *item, *body; layout::Kind kind; } SET[] = { { "lp_supply", "thing", layout::SUPPLY }, { "lp_house", "thing", layout::HOUSE }, { "lp_workshop", "thing", layout::WORKSHOP },
        { "lp_generator", "thing", layout::GENERATOR }, { "lp_generator_trailer", "frame", layout::GENERATOR },
        { "lp_hv_source", "thing", layout::SOURCE }, { "lp_hv_switch", "thing", layout::OPENER }, { "lp_hv_breaker", "thing", layout::BREAKER }, { "lp_hv_transformer", "thing", layout::STEPDOWN }, { "lp_hv_frame", "thing", layout::FRAME }, { "lp_hv_bus", "thing", layout::BUS }, { "lp_hv_house", "thing", layout::CONTROL }, { "lp_road_light", "thing", layout::LAMP } };
    std::vector<layout::Real> v;
    for (const towers::Tower& t : towers::All()) if (t.up == tower::PARTS) v.push_back({ t.id, layout::TOWER, wires::Of(t.foot), t.yaw, false });
    for (const poles::Pole& p : poles::All()) if (p.state.firm) {
        const double g = game::Ground(site, p.at[0], p.at[2]);
        v.push_back({ p.id, layout::POLE, { p.at[0], std::isfinite(g) ? g : p.at[1] + pole::RIGHT_DEPTH, p.at[2] }, std::atan2(p.front[0], p.front[2]), false });
    }
    for (const pots::Pot& p : pots::All()) if (const tags::Thing* t = tags::Of(p.id); t && p.On()) if (machine::Part b; machine::Body(t->m, "thing", &b)) v.push_back({ p.id, layout::TRANSFORMER, wires::Of(b.at), Yaw(b.forward), false });
    std::erase_if(rests, [](const auto& r) { return !tags::Of(r.first); });
    for (const tags::Thing& t : tags::All()) for (const auto& s : SET) if (double yaw_ = 0; t.item == s.item && Rests(t, s.body, &yaw_)) v.push_back({ t.id, s.kind, rests[t.id].at, yaw_, !strcmp(s.body, "frame") });
    for (const mounts::Mount& m : meters::All()) if (m.up) v.push_back({ m.id, mounts::KindOf(m.sort), mounts::Planned(m.sort, m.on), m.on.yaw, false });
    for (const plant::Set& s : plants::All()) if (s.Whole()) v.push_back({ s.id[plant::SWITCHGEAR], layout::PLANT, s.at, s.yaw, false });
    return v;
}
static std::vector<layout::Strung> Hanging() {
    std::vector<layout::Strung> v;
    const auto whose = [](uint32_t id) { const plant::Set* s = plants::With(id); return s && s->Whole() ? s->id[plant::SWITCHGEAR] : id; };
    for (const wires::Span& s : wires::All()) if (s.Up()) v.push_back({ wires::Strong(s.end[0]) && wires::Strong(s.end[1]) ? layout::HIGHLINE : layout::LINE, whose(s.end[0]), whose(s.end[1]) });
    for (const cables::Cable& c : cables::All()) if (uint32_t from, to; cables::Building(c, &from, &to)) v.push_back({ layout::CABLE, from, to });
    return v;
}
static uint32_t Add(const layout::Piece& p, const PlanPiece* like = nullptr) {      // like: on the drawing of that one
    PlanPiece q = {};
    if (like) q = *like;
    snprintf(q.type, sizeof q.type, "%s", Of(p.kind).type);
    q.id = 0; q.state = (int)p.state; q.at[0] = p.at.x; q.at[1] = p.at.y; q.at[2] = p.at.z; q.yaw = (float)p.yaw; q.ends[0] = p.ends[0]; q.ends[1] = p.ends[1];
    const uint32_t id = planner->Add(&q);
    if (id) planner->SetNote(id, MARK, p.note.c_str());
    return id;
}
static void Do(const layout::Step& s) {
    const layout::Piece& p = s.piece;
    switch (s.what) {
    case layout::Step::TURN: planner->SetState(p.id, (int)p.state); break;
    case layout::Step::NOTE: planner->SetNote(p.id, MARK, p.note.c_str()); break;
    case layout::Step::REMOVE: planner->Remove(p.id); break;
    case layout::Step::ADD: Add(p); break;
    case layout::Step::MOVE: {
        if (planner->version >= 2) { planner->Move(p.id, p.at.x, p.at.y, p.at.z, (float)p.yaw); planner->SetState(p.id, (int)p.state); planner->SetNote(p.id, MARK, p.note.c_str()); break; }
        // an older Planner cannot: a new piece takes its place, and the planned lines that hung on it
        PlanPiece was;
        const uint32_t id = planner->Piece(p.id, &was) ? Add(p, &was) : 0;
        if (!id) break;
        for (const PlanPiece& l : Pieces()) if (const Sort* k = Of(l.type); k && (l.ends[0] == p.id || l.ends[1] == p.id)) {
            layout::Piece n;
            n.kind = k->kind; n.state = (layout::State)l.state; n.note = Note(l.id);
            for (int e = 0; e < 2; e++) n.ends[e] = l.ends[e] == p.id ? id : l.ends[e];
            Add(n, &l);
        }
        planner->Remove(p.id);
    }
    }
}
static void Streets(const std::vector<layout::Real>& things) {     // is there a light where one is drawn. What the player marked as built by hand stays
    std::vector<PlanPiece> v((size_t)std::max(0, planner->Pieces(STREET, nullptr, 0)));
    v.resize((size_t)std::clamp(planner->Pieces(STREET, v.data(), (int)v.size()), 0, (int)v.size()));
    for (const PlanPiece& p : v) {
        const bool is = std::any_of(things.begin(), things.end(), [&](const layout::Real& r) { return r.kind == layout::LAMP && std::hypot(r.at.x - p.at[0], r.at.z - p.at[2]) < 1.5; });
        if (is && p.state != PLAN_BUILT) { planner->SetState(p.id, PLAN_BUILT); planner->SetNote(p.id, MARK, "light"); }
        else if (!is && p.state == PLAN_BUILT && !Note(p.id).empty()) { planner->SetState(p.id, PLAN_PLANNED); planner->SetNote(p.id, MARK, ""); }
    }
}
static std::map<uint32_t, uint32_t> pieces_of;                     // by the numbers of what stands there
uint32_t Of(uint32_t tag) { const auto i = pieces_of.find(tag); return i == pieces_of.end() ? 0 : i->second; }
static void Follow() {
    static std::vector<layout::Real> stood;
    static std::vector<layout::Strung> hung;
    static unsigned left = 0;                                      // Planner's count when we were done
    static bool added = false;
    std::vector<layout::Real> things = Standing();
    std::vector<layout::Strung> runs = Hanging();
    if (!looked) { looked = true; stood.clear(); hung.clear(); left = planner->Changes() - 1; return; }      // whether something moves shows the second time
    Streets(things);
    const bool add = planner->IsOpen() != 0;                       // what nobody planned comes on it once somebody looks at the plan
    const auto same = [](const layout::Real& a, const layout::Real& b) { return a.tag == b.tag && a.kind == b.kind && rope::Flat(a.at, b.at) < .05; };
    const auto alike = [](const layout::Strung& a, const layout::Strung& b) { return a.kind == b.kind && a.a == b.a && a.b == b.b; };
    if (left == planner->Changes() && added >= add && std::equal(things.begin(), things.end(), stood.begin(), stood.end(), same) && std::equal(runs.begin(), runs.end(), hung.begin(), hung.end(), alike)) return;
    for (int n = 0; n < 6; n++) {
        std::vector<layout::Piece> pieces;
        for (const PlanPiece& p : Pieces()) if (const Sort* s = Of(p.type)) pieces.push_back({ p.id, s->kind, (layout::State)p.state, wires::Of(p.at), p.yaw, { p.ends[0], p.ends[1] }, Note(p.id) });
        const std::vector<layout::Step> steps = layout::Match(things, runs, pieces, add);
        if (steps.empty()) break;
        for (const layout::Step& s : steps) Do(s);
    }
    pieces_of.clear();
    for (const PlanPiece& p : Pieces()) if (p.state == PLAN_BUILT && !p.ends[0]) if (const uint32_t tag = layout::Read(Note(p.id)).tag) pieces_of[tag] = p.id;
    stood = std::move(things); hung = std::move(runs); left = planner->Changes(); added = add;
}
void Tick() {
    static bool told = false;
    if (!planner && ticks % 300 == 0) planner = PlannerBind();     // it may have come after us
    if (!planner) return;
    if (!told) { told = true; Tell(); }
    if (ticks < AFTER || ticks % LOOKS != 23 || !sizes.whole || !*planner->Map() || !jobs::Keep().empty()) return;      // a contract's site is still being set up
    Follow();
}
const char* TypeOf(const char* item) {
    static const std::string head = "lp_";
    if (!strncmp(item, "lp_tower_", 9)) return "power.tower";
    if (plant::Of(item) >= 0) return "power.hookup.factory";
    for (const Sort& s : SORTS) if (s.model && item == head + s.model) return s.type;
    return "";
}
bool Street(double x, double z, double within, double at[3], double* turned) {
    if (!Planned(STREET, x, z, within, at, turned)) return false;
    *turned -= 1.5707963;                                          // Planner draws its arm ahead, ours goes out to the left
    return true;
}
bool Planned(const char* type, double x, double z, double within, double at[3], double* turned) {
    if (!planner || !*type) return false;
    bool found = false;
    std::vector<PlanPiece> all((size_t)std::max(0, planner->Pieces(type, nullptr, 0)));
    all.resize((size_t)std::clamp(planner->Pieces(type, all.data(), (int)all.size()), 0, (int)all.size()));
    for (const PlanPiece& p : all) if (!strcmp(p.type, type) && p.state != PLAN_BUILT) if (const double d = std::hypot(p.at[0] - x, p.at[2] - z); d < within) {
        within = d; found = true; *turned = p.yaw;
        for (int k = 0; k < 3; k++) at[k] = p.at[k];
    }
    return found;
}
std::vector<Wanted> Wants(layout::Kind k) {
    std::vector<Wanted> v;
    if (!planner || !*planner->Map()) return v;
    for (const PlanPiece& p : Pieces()) if (const Sort* s = Of(p.type); s && s->kind == k && p.state != PLAN_BUILT) v.push_back({ p.id, { p.at[0], p.at[1], p.at[2] }, p.yaw, 0 });
    return v;
}
std::vector<Wanted> Hookups(layout::Kind k) {
    std::vector<Wanted> v;
    if (!planner || planner->version < 4 || !*planner->Map()) return v;
    for (const PlanPiece& p : Pieces()) if (const Sort* s = Of(p.type); s && s->kind == k && p.state != PLAN_BUILT) v.push_back({ p.id, { p.at[0], p.at[1], p.at[2] }, p.yaw, planner->Option(&p, "mast") });
    return v;
}
// Planner's walls, by the flags of their kinds. The Builder mod says when it has built one. Without that mod nobody does, and a drawn wall has to do
static std::vector<Side> walls;
static unsigned walls_seen = 0;
static bool walls_read = false;
const std::vector<Side>& Walls() {
    if (!planner || planner->version < 4 || !*planner->Map()) { walls.clear(); walls_read = false; return walls; }
    if (walls_read && walls_seen == planner->Changes()) return walls;
    walls.clear(); walls_read = true; walls_seen = planner->Changes();
    std::vector<PlanKind> kinds((size_t)std::max(0, planner->Kinds(nullptr, 0)));
    kinds.resize((size_t)std::clamp(planner->Kinds(kinds.data(), (int)kinds.size()), 0, (int)kinds.size()));
    std::map<std::string, int> flags;
    for (const PlanKind& k : kinds) flags[k.type] = k.flags;
    std::vector<PlanPiece> all((size_t)std::max(0, planner->Pieces("", nullptr, 0)));
    all.resize((size_t)std::clamp(planner->Pieces("", all.data(), (int)all.size()), 0, (int)all.size()));
    const bool builds = GetModuleHandleA("dirttown_builder.dll") != nullptr;
    for (const PlanPiece& p : all) {
        const std::string type = p.type;
        double from[3], to[3], size[3];
        if (!(flags[type] & PLAN_UPRIGHT) || type.ends_with(".inside") || type.ends_with(".railing") || type.find("fence") != std::string::npos || !planner->Line(p.id, from, to) || !planner->Size(&p, size)) continue;
        Side s;
        s.wall.id = p.id; s.wall.a = wires::Of(from); s.wall.b = wires::Of(to); s.wall.thick = size[0]; s.wall.high = size[2];
        s.there = p.state == PLAN_BUILT || !builds || (type != "building.wall" && type != "building.wall.block");      // Builder builds these two. A foundation wall is poured
        const double l = std::max(.01, rope::Flat(s.wall.a, s.wall.b)), ux = (to[0] - from[0]) / l, uz = (to[2] - from[2]) / l;
        std::vector<PlanPiece> holes((size_t)std::max(0, planner->Openings(p.id, nullptr, 0)));
        holes.resize((size_t)std::clamp(planner->Openings(p.id, holes.data(), (int)holes.size()), 0, (int)holes.size()));
        for (const PlanPiece& o : holes) if (planner->Size(&o, size)) { const double x = (o.at[0] - from[0]) * ux + (o.at[2] - from[2]) * uz, y = o.at[1] - from[1]; s.wall.holes.push_back({ x - size[0] / 2, x + size[0] / 2, y, y + size[2] }); }
        for (const PlanPiece& o : all) if ((flags[o.type] & PLAN_ON_SIDE) && o.state == PLAN_BUILT && planner->Size(&o, size)) {      // brick or siding that is up already
            const double dx = o.at[0] - from[0], dz = o.at[2] - from[2], along = dx * ux + dz * uz, side = dx * uz - dz * ux, out = std::fabs(side) - s.wall.thick / 2 + size[1] / 2;
            if (along > 0 && along < l && std::fabs(o.at[1] - from[1]) < .3 && out > 0 && out < .4) s.wall.skin[side < 0] = std::max(s.wall.skin[side < 0], out);
        }
        walls.push_back(std::move(s));
    }
    return walls;
}
void Close() { walls.clear(); walls_read = false; pieces_of.clear(); drawn = {}; net = {}; rests.clear(); fresh = worked = looked = false; }
}
