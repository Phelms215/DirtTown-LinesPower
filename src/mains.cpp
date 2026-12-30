#include "mains.h"
#include "api.h"
#include "bucket.h"
#include "cables.h"
#include "net/grid.h"
#include "net/layout.h"
#include "poles.h"
#include "pots.h"
#include "tags.h"
#include "wires.h"
#include "work.h"
#include <algorithm>
#include <cmath>
#include <optional>
#include <set>

using namespace host;
using rope::V;
namespace mains {
constexpr unsigned STEP = 30;                                      // ticks
struct User { const char *item, *title, *says, *lit; };
static const User USERS[] = { { "lp_house", "House", "The house has power", "lp_house_lit.mesh" }, { "lp_workshop", "Workshop", "The workshop has power", "lp_workshop_lit.mesh" } };
static grid::Grid net;
static grid::Switches switches;
static std::set<uint32_t> had;                                     // the buildings that had power when we last looked
static Counts counts;
static int lit[2] = { -1, -1 }, meter = -1, panel = -1, lever = -1, breaker = -1;

const Counts& Now() { return counts; }
bool Live(uint32_t id) { return net.Live(id); }
bool Has(uint32_t id) { return net.Has(id); }
std::string Why(uint32_t id) { return net.Why(id); }
static const User* UserOf(const std::string& item) { for (const User& u : USERS) if (item == u.item) return &u; return nullptr; }
static bool Generator(const std::string& item) { return item == "lp_generator" || item == "lp_generator_trailer"; }
bool Ours(const std::string& item, Own* out) {
    if (const User* u = UserOf(item)) *out = { u->title };
    else if (item == "lp_supply") *out = { "Grid supply", true, true };
    else if (Generator(item)) *out = { "Generator", true, false };
    else return false;
    return true;
}
static std::optional<bool> Usual(uint32_t id) {                    // how its switch comes. None: it has none
    if (const guests::Thing* g = api::Guests().Of(id)) return g->kind == guests::CLAMP ? std::nullopt : std::optional(g->kind == guests::BUILDING);
    const tags::Thing* t = tags::Of(id);
    Own own;
    if (!t || (t->item != "lp_transformer" && !Ours(t->item, &own))) return std::nullopt;
    return UserOf(t->item) != nullptr;
}
bool On(uint32_t id) { return switches.On(id, Usual(id).value_or(false)); }

void Open(const base::Data& d) {
    net = {}; switches.Open(d); had.clear(); counts = {};
    for (int i = 0; i < 2; i++) lit[i] = Model(USERS[i].lit);
    meter = Model("lp_meter.mesh"); panel = Model("lp_panel.mesh"); lever = Model("lp_breaker.mesh"); breaker = Model("lp_panel_breaker.mesh");
}
void Save(base::Data* d) { switches.Save(d, [](uint32_t id) { return api::Guests().Of(id) && !api::Kept(id) ? std::nullopt : Usual(id); }); }

static void Build() {
    grid::Map m;
    for (const poles::Pole& p : poles::All()) m.poles.push_back(p.id);
    for (const tags::Thing& t : tags::All()) {
        if (t.item == "lp_supply") m.sources.push_back({ t.id, true, On(t.id), "The supply" });
        else if (Generator(t.item)) m.sources.push_back({ t.id, false, On(t.id) });
        else if (UserOf(t.item)) m.users.push_back({ t.id, On(t.id) });
    }
    for (const guests::Thing& g : api::Guests().All()) {
        if (!g.here) continue;
        if (g.Source()) m.sources.push_back({ g.id, g.kind == guests::LINE, On(g.id), g.title });
        else if (g.kind == guests::BUILDING) m.users.push_back({ g.id, On(g.id) });
    }
    for (const wires::Span& s : wires::All()) if (s.Up()) m.wires.push_back({ s.end[0], s.end[1] });
    for (const pots::Pot& p : pots::All()) if (p.On()) m.pots.push_back({ p.id, p.joined ? p.pole : 0, On(p.id) });
    for (const cables::Cable& c : cables::All()) if (grid::Cable k; cables::Building(c, &k.from, &k.to)) m.cables.push_back(k);
    net.Set(std::move(m));
}
void Switch(uint32_t id, bool on) { switches.Put(id, on); Build(); }
void Goes(uint32_t id) { switches.Drop(id); }

void Tick() {
    if (ticks % STEP) return;
    Build();
    Counts c;
    std::set<uint32_t> have;
    const auto look_at = [&](uint32_t id, const double at[3], const std::string& says, bool quiet) {
        if (!net.Has(id)) return;
        have.insert(id); c.powered++;
        if (had.count(id) || ticks < 400) return;                  // on a map that was just opened it is no news
        if (!quiet) SayNear(at, says, 400);
        ml->Log(MOD, "power: %s", says.c_str());
    };
    for (const tags::Thing& t : tags::All()) if (const User* u = UserOf(t.item)) look_at(t.id, t.at, u->says, false);
    for (const guests::Thing& g : api::Guests().All()) if (g.kind == guests::BUILDING) look_at(g.id, g.at, g.title + ": it has power", g.no_card);
    had = std::move(have);
    for (const poles::Pole& p : poles::All()) c.poles += p.state.firm;
    for (const wires::Span& s : wires::All()) if (s.Up()) c.line_m += s.metres;
    for (const pots::Pot& p : pots::All()) c.transformers += p.On();
    counts = c;
}

// ---- by hand
static bool AtHand(const tags::Thing& t, const char* what, const char* name, double arm, double off = .8) {
    double p[3];
    return World(t.m, host::At(what, name), p) && work::Far(p) < arm && work::Off(p) < off;
}
static bool Leads(bool held) {                                     // up at the crossarm of the pole beside a supply
    if (!bucket::Aboard()) return false;
    for (const poles::Pole& p : poles::All()) {
        V pin[3], mid{}, high[3], from{};
        if (std::hypot(p.at[0] - me[0], p.at[2] - me[2]) > 6 || !wires::Pins(p.id, pin, &mid) || work::Far(&mid.x) > 3) continue;
        std::vector<std::pair<uint32_t, const char*>> supplies;
        for (const tags::Thing& t : tags::All()) if (t.item == "lp_supply") supplies.push_back({ t.id, "Grid supply" });
        for (const guests::Thing& g : api::Guests().All()) if (g.here && g.kind == guests::LINE) supplies.push_back({ g.id, g.title.c_str() });
        for (const auto& [id, title] : supplies) {
            if (wires::Between(p.id, id) || !wires::Pins(id, high, &from) || rope::Far(from, mid) > layout::LEADS) continue;
            const double d = rope::Far(from, mid);
            const char* no = !wires::Ready(p.id) ? "This pole has to stand firm and have its three insulators first" : On(id) ? "Its breaker is on. Switch it off first" : Live(p.id) ? "The line on this pole is live. Switch its supply off first" : nullptr;
            Card(title, work::Share() > 0 ? Says("Tying its wires on, %.0f%%", work::Share() * 100) : no ? no : Says("It stands %.0f m from this pole", d), no ? nullptr : "Hold to pull up its three wires and tie them on");
            if (!no && work::Takes(0xE0000 + id, 5, held)) { wires::Add(id, p.id, d * layout::SLACK); ml->Toast("The line hangs on the supply now"); }
            return true;
        }
    }
    return false;
}
bool Empty(bool pressed, bool held) {
    if (Leads(held)) return true;
    for (const tags::Thing& t : tags::All()) {
        if (std::hypot(t.at[0] - me[0], t.at[2] - me[2]) > 14) continue;
        const char* what = t.item.c_str() + 3;
        const bool on = On(t.id);
        if (t.item == "lp_supply" && AtHand(t, what, "breaker", 2)) {
            const bool tied = std::any_of(wires::All().begin(), wires::All().end(), [&](const wires::Span& s) { return s.Up() && (s.end[0] == t.id || s.end[1] == t.id); });
            const bool fell = !tied && std::any_of(wires::All().begin(), wires::All().end(), [&](const wires::Span& s) { return s.tied[s.first] && s.end[1 - s.first] == t.id; });
            Card("Grid supply", on ? "Its breaker is on" : "Its breaker is off", on ? "Switch it off" : "Switch it on", nullptr, tied ? nullptr : fell ? "Its wire came off. Take the loose end and tie it on here again" : "It is not tied to a line yet: do that from a bucket, at the pole beside it");
        } else if (Generator(t.item) && (AtHand(t, what, "start", 1.7, .5) || AtHand(t, what, "breaker", 1.7, .5)))
            Card("Generator", on ? "It runs" : "It stands still", on ? "Stop it" : "Start it");
        else if (const User* u = UserOf(t.item); u && (AtHand(t, what, "panel", 2) || AtHand(t, what, "meter", 2, .5))) {
            const std::string why = net.Why(t.id);
            Card(u->title, why.empty() ? "It has power" : why, on ? "Switch its main breaker off" : "Switch its main breaker on");
        } else continue;
        if (pressed) Switch(t.id, !on);
        return true;
    }
    for (const guests::Thing& g : api::Guests().All()) {
        const V h = g.Hand();
        if (!g.here || g.no_card || g.kind == guests::CLAMP || work::Far(&h.x) > 2 || work::Off(&h.x) > .5) continue;
        const bool on = On(g.id);
        const std::string why = g.Source() ? "" : net.Why(g.id);
        if (g.Source()) Card(g.title.c_str(), on ? "Its breaker is on" : "Its breaker is off", on ? "Switch it off" : "Switch it on");
        else Card(g.title.c_str(), why.empty() ? "It has power" : why, on ? "Switch its main breaker off" : "Switch its main breaker on");
        if (pressed) Switch(g.id, !on);
        return true;
    }
    return false;
}

// ---- drawn
static Pose At(const double p[3], const machine::Part& b, double turn = 0) {      // turned about its own z
    Pose q{};
    const float c = (float)std::cos(turn), s = (float)std::sin(turn);
    for (int k = 0; k < 3; k++) { q.x[k] = b.left[k] * c + b.up[k] * s; q.y[k] = b.up[k] * c - b.left[k] * s; q.z[k] = b.forward[k]; q.at[k] = p[k]; }
    q.at[3] = q.at[2];
    return q;
}
void Draw() {
    const double off = Number("panel", "off_deg", -110) * base::PI / 180;
    for (const tags::Thing& t : tags::All()) {
        const double far_ = std::hypot(t.at[0] - me[0], t.at[2] - me[2]);
        const char* what = t.item.c_str() + 3;
        double p[3];
        machine::Part b;
        if (far_ > 600) continue;
        if ((t.item == "lp_supply" || Generator(t.item)) && far_ < 120 && World(t.m, host::At(what, "breaker"), p, &b)) game::Draw(site, lever, At(p, b, On(t.id) ? 0 : off));
        const User* u = UserOf(t.item);
        if (!u) continue;
        if (net.Has(t.id) && machine::Body(t.m, "thing", &b)) game::Draw(site, lit[u - USERS], At(b.at, b));
        if (far_ > 120) continue;
        if (World(t.m, host::At(what, "meter"), p, &b)) game::Draw(site, meter, At(p, b));
        if (!World(t.m, host::At(what, "panel"), p, &b)) continue;
        game::Draw(site, panel, At(p, b));
        if (far_ > 25) continue;
        bool main = true;
        for (const Point& r : Row("panel", "breakers")) {
            double q[3];
            for (int k = 0; k < 3; k++) q[k] = p[k] + b.left[k] * r.at[0] + b.up[k] * r.at[1] + b.forward[k] * r.at[2];
            game::Draw(site, breaker, At(q, b, main && !On(t.id) ? off : 0));
            main = false;
        }
    }
}
}
