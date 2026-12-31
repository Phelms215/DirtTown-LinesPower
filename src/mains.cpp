#include "mains.h"
#include "api.h"
#include "bucket.h"
#include "cables.h"
#include "company.h"
#include "net/grid.h"
#include "net/layout.h"
#include "net/station.h"
#include "poles.h"
#include "pots.h"
#include "tags.h"
#include "towers.h"
#include "wires.h"
#include "work.h"
#include <algorithm>
#include <cctype>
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
static int lit[2] = { -1, -1 }, meter = -1, panel = -1, lever = -1, breaker = -1, blade = -1;

const Counts& Now() { return counts; }
bool Live(uint32_t id) { return net.Live(id) || (!(id & station::BACK) && net.Live(id | station::BACK)); }      // of one with two sides: either
bool Has(uint32_t id) { return net.Has(id); }
std::string Why(uint32_t id) { return net.Why(id); }
static const User* UserOf(const std::string& item) { for (const User& u : USERS) if (item == u.item) return &u; return nullptr; }
static bool Generator(const std::string& item) { return item == "lp_generator" || item == "lp_generator_trailer"; }
bool Ours(const std::string& item, Own* out) {
    if (const User* u = UserOf(item)) *out = { u->title };
    else if (item == "lp_supply") *out = { "Grid supply", true, true };
    else if (Generator(item)) *out = { "Generator", true, false };
    else if (const station::Piece* p = station::Of(item); p && p->role == station::SOURCE) *out = { p->title, true, true };
    else return false;
    return true;
}
static std::optional<bool> Usual(uint32_t id) {                    // how its switch comes. None: it has none
    if (const guests::Thing* g = api::Guests().Of(id)) return g->kind == guests::CLAMP ? std::nullopt : std::optional(g->kind == guests::BUILDING);
    const tags::Thing* t = tags::Of(id);
    Own own;
    if (const station::Piece* p = t ? station::Of(t->item) : nullptr; p && p->role == station::OPENS) return false;
    if (!t || (t->item != "lp_transformer" && !Ours(t->item, &own))) return std::nullopt;
    return UserOf(t->item) != nullptr;
}
bool On(uint32_t id) { return switches.On(id, Usual(id).value_or(false)); }

void Open(const base::Data& d) {
    net = {}; switches.Open(d); had.clear(); counts = {};
    for (int i = 0; i < 2; i++) lit[i] = Model(USERS[i].lit);
    meter = Model("lp_meter.mesh"); panel = Model("lp_panel.mesh"); lever = Model("lp_breaker.mesh"); breaker = Model("lp_panel_breaker.mesh"); blade = Model("lp_hv_blade.mesh");
}
void Save(base::Data* d) { switches.Save(d, [](uint32_t id) { return api::Guests().Of(id) && !api::Kept(id) ? std::nullopt : Usual(id); }); }

static void Build() {
    grid::Map m;
    for (const poles::Pole& p : poles::All()) m.poles.push_back(p.id);
    for (const towers::Tower& t : towers::All()) if (towers::Arm(t.id)) m.poles.push_back(t.id);
    for (const tags::Thing& t : tags::All()) {
        if (t.item == "lp_supply") m.sources.push_back({ t.id, true, On(t.id), "The supply" });
        else if (Generator(t.item)) m.sources.push_back({ t.id, false, On(t.id) });
        else if (UserOf(t.item)) m.users.push_back({ t.id, On(t.id) });
        else if (const station::Piece* p = station::Of(t.item)) {
            if (p->role == station::SOURCE) m.sources.push_back({ t.id, true, On(t.id), p->said });
            else if (p->role == station::STEP) m.steps.push_back({ t.id, t.id, t.id | station::BACK });
            else if (p->two) m.links.push_back({ t.id, t.id | station::BACK, p->role == station::JOINT || On(t.id), p->said });
            else if (p->role == station::JOINT) m.poles.push_back(t.id);
        }
    }
    for (const guests::Thing& g : api::Guests().All()) {
        if (!g.here) continue;
        if (g.Source()) m.sources.push_back({ g.id, g.kind == guests::LINE, On(g.id), g.title });
        else if (g.kind == guests::BUILDING) m.users.push_back({ g.id, On(g.id) });
    }
    for (const wires::Span& s : wires::All()) if (s.Up()) m.wires.push_back({ s.At(0), s.At(1) });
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
    for (const tags::Thing& t : tags::All()) if (const station::Piece* p = station::Of(t.item); p && p->role == station::STEP && net.Why(t.id).empty()) {
        have.insert(t.id);
        if (had.count(t.id) || ticks < 400) continue;
        SayNear(t.at, "The substation gives power to the street's line", 400);
        ml->Log(MOD, "power: a substation transformer is live");
    }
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
static std::string Lower(std::string s) { if (!s.empty()) s[0] = (char)std::tolower((unsigned char)s[0]); return s; }
// Whatever wires can be tied to with a bucket: a pole, a tower, a supply, or a side of a piece of a substation
struct Post { uint32_t id = 0; int side = 0; std::string title; V mid{}; bool brings = false, street = true, box = false; };      // brings: wire for one stretch comes with it. box: a supply, that is no place to stand up at
static std::vector<Post> Posts(double within) {
    std::vector<Post> v;
    V p[3];
    const auto add = [&](Post o) { if (wires::Pins(o.id, p, &o.mid, o.side) && std::hypot(o.mid.x - me[0], o.mid.z - me[2]) < within) v.push_back(std::move(o)); };
    for (const poles::Pole& k : poles::All()) add({ k.id, 0, "pole", {}, false, true });
    for (const towers::Tower& k : towers::All()) if (towers::Arm(k.id)) add({ k.id, 0, "steel tower", {}, false, false });
    for (const tags::Thing& t : tags::All()) {
        if (t.item == "lp_supply") add({ t.id, 0, "Grid supply", {}, true, true, true });
        else if (const station::Piece* k = station::Of(t.item); k && k->role != station::HOUSE) for (int s = 0; s < (k->two ? 2 : 1); s++) add({ t.id, s, k->title, {}, true, k->role == station::STEP && s == 1 });
    }
    for (const guests::Thing& g : api::Guests().All()) if (g.here && g.kind == guests::LINE) add({ g.id, 0, g.title, {}, true, true, true });
    return v;
}
static bool Tied(const Post& a) { return std::any_of(wires::All().begin(), wires::All().end(), [&](const wires::Span& s) { return (s.end[0] == a.id && s.side[0] == a.side) || (s.end[1] == a.id && s.side[1] == a.side); }); }
static bool Leads(bool held) {                                     // up beside one, the wires of that one or of the next are pulled over and tied on
    if (!bucket::Aboard()) return false;
    const std::vector<Post> all = Posts(60);
    const Post *from = nullptr, *to = nullptr;
    double best = 9;
    for (const Post& a : all) {
        V pin[3];
        if (a.box || rope::Flat(a.mid, { me[0], 0, me[2] }) > 9 || !wires::Pins(a.id, pin, nullptr, a.side)) continue;
        double near_ = work::Far(&a.mid.x);
        if (!a.street) for (const V& q : pin) near_ = std::min(near_, work::Far(&q.x));
        if (near_ > 3) continue;
        for (const Post& b : all) {
            const double reach = !a.street ? layout::HIGH_LEADS : layout::LEADS;
            if (a.id == b.id || a.street != b.street || !(a.brings || b.brings) || rope::Far(a.mid, b.mid) > reach || wires::Between(a.id, b.id)) continue;
            if (wires::SideTo(a.id, b.id) != a.side || wires::SideTo(b.id, a.id) != b.side) continue;
            const double off = work::Off(&b.mid.x) + near_ * .1;   // the one one looks at
            if (!b.box && off > 1.1) continue;
            if (off < best) { best = off; from = &a; to = &b; }
        }
    }
    if (!from) return false;
    const auto live = [](const Post& p) { return net.Live(wires::Place(p.id, p.side)); };
    const double d = rope::Far(from->mid, to->mid);
    std::string no;
    if (from->street && poles::Of(from->id)) no = !wires::Ready(from->id) ? "This pole has to stand firm and have its three insulators first" : (to->box && On(to->id)) ? "Its breaker is on. Switch it off first" : live(*from) ? "The line on this pole is live. Switch its supply off first" : live(*to) ? "The wires over there are live. Switch them off first" : "";
    else no = !wires::Ready(from->id) || !wires::Ready(to->id) ? "One of the two does not stand upright" : live(*from) ? "The wires here are live. Switch the off-map power source off first" : live(*to) ? "The wires over there are live. Switch them off first" : "";
    const std::string title = to->box ? to->title : "To the " + Lower(to->title);
    Card(title.c_str(), work::Share() > 0 ? Says("Tying its wires on, %.0f%%", work::Share() * 100) : !no.empty() ? no : Says("It stands %.0f m from this %s", d, Lower(from->title).c_str()), no.empty() ? "Hold to pull its three wires over and tie them on" : nullptr);
    if (no.empty() && work::Takes(0xE0000 + to->id * 2 + (uint32_t)to->side, 5, held)) { wires::Add(to->id, from->id, d * layout::SLACK); ml->Toast(to->box ? "The line hangs on the supply now" : "The three wires are tied on"); }
    return true;
}
// The board on a control house: what the substation round it still wants, and the switch of its breaker
static bool Board(const tags::Thing& t, bool pressed) {
    if (!AtHand(t, "hv_house", "board", 2.2)) return false;
    const tags::Thing *step = nullptr, *opens = nullptr;
    double near_ = 80, near2 = 80;
    for (const tags::Thing& o : tags::All()) if (const station::Piece* p = station::Of(o.item)) {
        const double d = std::hypot(o.at[0] - t.at[0], o.at[2] - t.at[2]);
        if (p->role == station::STEP && d < near_) { near_ = d; step = &o; }
        if (o.item == "lp_hv_breaker" && d < near2) { near2 = d; opens = &o; }
    }
    const std::string why = step ? net.Why(step->id) : "There is no substation transformer near here";
    const bool on = opens && On(opens->id);
    const Post low{ step ? step->id : 0, 1, "" };
    Card("Control house", !why.empty() ? why : Tied(low) ? "The substation gives power to the street's line" : "The transformer is live. No line goes from it to the street's poles yet", !opens ? nullptr : on ? "Open the circuit breaker" : "Shut the circuit breaker");
    if (opens && pressed) Switch(opens->id, !on);
    return true;
}
static void SendAway(const tags::Thing& t, const User* u) {        // a finished building one has no use for. Nothing else moves it
    const uintptr_t m = t.m;
    const uint32_t id = t.id, tag = company::Tag(m);               // gone with the building
    const size_t i = tags::Place(m);
    if (i == (size_t)-1) return;
    if (!game::SendBack(site, i)) { ml->Toast("The game does not let it go just now"); return; }
    Goes(id);
    company::Refund(tag, u->item, (std::string(u->title) + " sent back").c_str());
    ml->Toast((std::string(u->title) + " sent back").c_str());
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
        } else if (const station::Piece* p = station::Of(t.item)) {
            if (p->role == station::HOUSE) { if (Board(t, pressed)) return true; continue; }
            if ((p->role != station::SOURCE && p->role != station::OPENS) || !AtHand(t, what, "breaker", 2)) continue;
            const Post a{ t.id, 0, "" }, b{ t.id, 1, "" };
            if (p->role == station::SOURCE) Card(p->title, on ? "It is switched on" : "It is switched off", on ? "Switch it off" : "Switch it on", nullptr, Tied(a) ? nullptr : "Nothing is tied to it yet. Its wires go to a tower or to a piece of the substation, up in a bucket");
            else Card(p->title, on ? "It is shut: the power goes through" : "It is open: no power goes through", on ? "Open it" : "Shut it", nullptr, Tied(a) && Tied(b) ? nullptr : "It has to be joined on both sides, up in a bucket");
        } else if (Generator(t.item) && (AtHand(t, what, "start", 1.7, .5) || AtHand(t, what, "breaker", 1.7, .5)))
            Card("Generator", on ? "It runs" : "It stands still", on ? "Stop it" : "Start it");
        else if (const User* u = UserOf(t.item); u && (AtHand(t, what, "panel", 2) || AtHand(t, what, "meter", 2, .5))) {
            const bool tied = std::any_of(cables::All().begin(), cables::All().end(), [&](const cables::Cable& c) { return c.end[0].id == t.id || c.end[1].id == t.id; });
            if (!tied && company::AtHome() && (smooth_held || work::Share() > 0)) {
                if (work::Takes(0xD0000000 + t.id, 3, smooth_held)) { SendAway(t, u); return true; }
                if (work::Share() > 0) { Card(u->title, Says("It goes back, %.0f%%", work::Share() * 100)); return true; }
            }
            const std::string why = net.Why(t.id);
            Card(u->title, why.empty() ? "It has power" : why, on ? "Switch its main breaker off" : "Switch its main breaker on", !tied && company::AtHome() ? "Hold to send the building back" : nullptr, tied ? "To send the building back, take its cable off first" : nullptr);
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
        if (const station::Piece* k = station::Of(t.item)) {
            if ((k->role == station::SOURCE || k->role == station::OPENS) && far_ < 120 && World(t.m, host::At(what, "breaker"), p, &b)) game::Draw(site, lever, At(p, b, On(t.id) ? 0 : off));
            if (t.item == "lp_hv_switch") for (const char* n : { "blade_1", "blade_2", "blade_3" }) if (World(t.m, host::At(what, n), p, &b)) {
                const double up = On(t.id) ? 0 : Number(what, "open_deg", 78) * base::PI / 180;
                Pose q = At(p, b);
                for (int i = 0; i < 3; i++) { q.y[i] = (float)(b.up[i] * std::cos(up) + b.forward[i] * std::sin(up)); q.z[i] = (float)(b.forward[i] * std::cos(up) - b.up[i] * std::sin(up)); }
                game::Draw(site, blade, q);
            }
            continue;
        }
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
