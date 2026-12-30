#include "mains.h"
#include "bucket.h"
#include "cables.h"
#include "company.h"
#include "fit.h"
#include "game/hold.h"
#include "net/layout.h"
#include "poles.h"
#include "pots.h"
#include "tags.h"
#include "wires.h"
#include "work.h"
#include <algorithm>
#include <cmath>
#include <cstring>

using namespace host;
using rope::V;
namespace mains {
constexpr unsigned STEP = 30;                                      // ticks
struct User { const char *item, *title, *lit, *curve; double kw, amps; };
static const User USERS[] = { { "lp_house", "House", "lp_house_lit.mesh", grid::HOUSE_TAKES.curve, grid::HOUSE_TAKES.kw, grid::HOUSE_TAKES.amps }, { "lp_workshop", "Workshop", "lp_workshop_lit.mesh", grid::WORKSHOP_TAKES.curve, grid::WORKSHOP_TAKES.kw, grid::WORKSHOP_TAKES.amps } };
static grid::Grid net;
static std::string was_built;
static Counts counts;
static int lit[2] = { -1, -1 }, meter = -1, panel = -1, lever = -1, breaker = -1;

void Open(const std::map<uint32_t, grid::Switch>& was) {
    net = {}; net.switches = was; was_built.clear(); counts = {};
    for (int i = 0; i < 2; i++) lit[i] = Model(USERS[i].lit);
    meter = Model("lp_meter.mesh"); panel = Model("lp_panel.mesh"); lever = Model("lp_breaker.mesh"); breaker = Model("lp_panel_breaker.mesh");
}
const std::map<uint32_t, grid::Switch>& Keep() { return net.switches; }
const Counts& Now() { return counts; }
bool Live(uint32_t id) { return net.Live(id); }
const grid::Switch& Of(uint32_t id) { return net.Of(id); }
double Use(uint32_t id) { return net.Use(id); }
double Volts(uint32_t id) { return net.Volts(id); }
double Kw(uint32_t id) { return net.Kw(id); }
static double Hour() { return std::fmod(17.5 + ticks / 18000., 24); }      // five minutes are an hour
static const User* UserOf(const std::string& item) { for (const User& u : USERS) if (item == u.item) return &u; return nullptr; }
static bool Generator(const std::string& item) { return item == "lp_generator" || item == "lp_generator_trailer"; }

static std::string Soil(double x, double z) {                      // what a wire lies on there
    static const char* const NAMES[] = { "clay", "topsoil", "duff", "wet_concrete", "concrete", "dirt", "moraine", "sand", "snow", "gravel", "asphalt", "ice", "rock", "quartz" };
    game::Layer l[4];
    float base;
    if (!game::Cell(site, x, z, l, &base)) return "dirt";
    int top = -1;
    for (const game::Layer& k : l) if (k.thick > .005f) top = k.material;
    for (const char* n : NAMES) if (top >= 0 && game::Material(site, n) == top) return n;
    return "dirt";
}
static void Build() {
    grid::Map m;
    std::string text;
    const auto add = [&](auto... n) { ((text += std::to_string(n) + " "), ...); };
    for (const poles::Pole& p : poles::All()) { m.poles.push_back(p.id); add(p.id); }
    for (const tags::Thing& t : tags::All()) {
        if (t.item == "lp_supply") m.sources.push_back({ t.id, grid::SUPPLY_KVA, true });
        else if (Generator(t.item)) m.sources.push_back({ t.id, grid::GENERATOR_KVA, false });
        else if (const User* u = UserOf(t.item)) m.users.push_back({ t.id, u->kw, u->curve, u->amps });
        else continue;
        add(t.id);
    }
    for (const wires::Span& s : wires::All()) {
        grid::Wire w{ s.id, s.end[0], s.end[1], s.metres, s.Up(), "", 0 };
        if (!w.up) {
            if (!s.tied[s.first] || s.shape.empty()) continue;     // tied nowhere: there is nothing on it
            w.a = s.end[s.first]; w.b = 0;
            w.soil = Soil(s.shape.back().x, s.shape.back().z);
        }
        m.wires.push_back(w);
        add(s.id, w.a, w.b, (int)w.metres, (int)w.up); text += w.soil + " ";
    }
    for (const pots::Pot& p : pots::All()) if (p.On()) { m.pots.push_back({ p.id, p.joined ? p.pole : 0, p.wire }); add(p.id, m.pots.back().pole, p.wire); }
    for (const cables::Cable& c : cables::All()) if (grid::Cable k{ c.id, 0, 0, c.metres }; cables::Building(c, &k.from, &k.to)) { m.cables.push_back(k); add(c.id, k.from, k.to); }
    if (text == was_built) return;
    was_built = text;
    net.Set(m);
}
static void Tell(const grid::News& n) {
    const tags::Thing* t = tags::Of(n.id);
    if (!t) return;
    const User* u = UserOf(t->item);
    std::string s;
    if (n.kind == "trip") s = u ? Says("The %s's main breaker tripped at %.0f A", t->item == "lp_house" ? "house" : "workshop", n.amps) : Generator(t->item) ? "The generator tripped: too much hangs on it" : Says("The supply's breaker tripped at %.0f A", n.amps);
    else if (n.kind == "fuse") s = "The transformer's fuse blew";
    else if (n.kind == "hot") s = Says("The transformer is overloaded: %.0f%% of what it can give", n.amps);
    else if (n.kind == "burnt") s = "The transformer has burnt out";
    else if (n.kind == "on" && u) s = Says("The %s has power", t->item == "lp_house" ? "house" : "workshop");
    else return;
    SayNear(t->at, s, 400);
    ml->Log(MOD, "power: %s", s.c_str());
}
void Flip(uint32_t id) { if (const char* no = net.Flip(id)) ml->Toast(no); }
void Renew(uint32_t id) { net.Renew(id); }

// ---- a live wire on the ground
static void Danger() {
    static unsigned said = 0, hit = 0;
    for (const wires::Span& s : wires::All()) {
        if (s.Up() || s.shape.size() < 2) continue;
        double near_ = 99;
        V at{};
        for (const V& v : s.shape) if (std::fabs(v.y - (me[1] - .9)) < 2.5) if (const double d = rope::Flat(v, wires::Of(me)); d < near_) { near_ = d; at = v; }
        if (near_ > 25) continue;
        const double volts = net.Underfoot(s.id, near_);
        if (volts < 50) continue;
        if (ticks - said > 240) { said = ticks; ml->Toast("The wire on the ground is live! Keep away, and switch the supply off"); }
        if (near_ < 1.6 && foot && !bucket::Aboard() && ticks - hit > 90) {
            hit = ticks;
            const double x = me[0] - at.x, z = me[2] - at.z, l = std::max(.1, std::hypot(x, z)), to[2] = { at.x + x / l * 3.5, at.z + z / l * 3.5 }, g = game::Ground(site, to[0], to[1]);
            if (const double feet[3] = { to[0], g + .05, to[1] }; std::isfinite(g) && std::fabs(g - (me[1] - .95)) < 1) game::SetPlayer(site, feet, yaw);
            ml->Toast("You got a shock. What you carried lies on the ground");
        }
    }
}
void Tick() {
    if (ticks % STEP == 0 && ticks > 90) {
        Build();
        for (const grid::News& n : net.Step(STEP / 60., Hour())) if (ticks > 400 || (n.kind != "on" && n.kind != "dark")) Tell(n);
        Counts c;
        for (const poles::Pole& p : poles::All()) c.poles += p.state.firm;
        for (const wires::Span& s : wires::All()) if (s.Up()) c.line_m += s.metres;
        for (const pots::Pot& p : pots::All()) c.transformers += p.On();
        for (const tags::Thing& t : tags::All()) if (UserOf(t.item)) if (const double k = net.Kw(t.id); k > 0) { c.powered++; c.kw += k; }
        counts = c;
    }
    if (ticks % 6 == 0) Danger();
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
        for (const tags::Thing& t : tags::All()) {
            if (t.item != "lp_supply" || wires::Between(p.id, t.id) || !wires::Pins(t.id, high, &from) || rope::Far(from, mid) > layout::LEADS) continue;
            const double d = rope::Far(from, mid);
            const char* no = !wires::Ready(p.id) ? "This pole has to stand firm and have its three insulators first" : net.On(t.id) ? "Its breaker is on. Switch it off first" : nullptr;
            Card("Grid supply", work::Share() > 0 ? Says("Tying its wires on, %.0f%%", work::Share() * 100) : no ? no : Says("It stands %.0f m from this pole", d), no ? nullptr : "Hold to pull up its three wires and tie them on");
            if (!no && work::Takes(0xE0000 + t.id, 5, held)) { wires::Add(t.id, p.id, d * layout::SLACK); ml->Toast("The line hangs on the supply now"); }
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
        const bool on = net.On(t.id);
        if (t.item == "lp_supply" && AtHand(t, what, "breaker", 2)) {
            const bool tied = std::any_of(wires::All().begin(), wires::All().end(), [&](const wires::Span& s) { return s.Up() && (s.end[0] == t.id || s.end[1] == t.id); });
            Card("Grid supply", on ? Says("Its breaker is on, it gives %.1f kW", net.Kw(t.id)) : "Its breaker is off", on ? "Switch it off" : "Switch it on", nullptr, tied ? nullptr : "It is not tied to a line yet: do that from a bucket, at the pole beside it");
        } else if (Generator(t.item) && (AtHand(t, what, "start", 1.7, .5) || AtHand(t, what, "breaker", 1.7, .5)))
            Card("Generator", on ? Says("It runs and gives %.1f of 60 kW", net.Kw(t.id)) : "It stands still", on ? "Stop it" : "Start it");
        else if (const User* u = UserOf(t.item); u && (AtHand(t, what, "panel", 2) || AtHand(t, what, "meter", 2, .5))) {
            const std::string why = net.Why(t.id);
            Card(u->title, why.empty() ? Says("%.1f kW at %.0f V", net.Kw(t.id), net.Volts(t.id)) : why, on ? "Switch its main breaker off" : "Switch its main breaker on");
        } else continue;
        if (pressed) Flip(t.id);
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
        if ((t.item == "lp_supply" || Generator(t.item)) && far_ < 120 && World(t.m, host::At(what, "breaker"), p, &b)) game::Draw(site, lever, At(p, b, net.On(t.id) ? 0 : off));
        const User* u = UserOf(t.item);
        if (!u) continue;
        if (net.Kw(t.id) > 0 && machine::Body(t.m, "thing", &b)) game::Draw(site, lit[u - USERS], At(b.at, b));
        if (far_ > 120) continue;
        if (World(t.m, host::At(what, "meter"), p, &b)) game::Draw(site, meter, At(p, b));
        if (!World(t.m, host::At(what, "panel"), p, &b)) continue;
        game::Draw(site, panel, At(p, b));
        if (far_ > 25) continue;
        bool main = true;
        for (const Point& r : Row("panel", "breakers")) {
            double q[3];
            for (int k = 0; k < 3; k++) q[k] = p[k] + b.left[k] * r.at[0] + b.up[k] * r.at[1] + b.forward[k] * r.at[2];
            game::Draw(site, breaker, At(q, b, main && !net.On(t.id) ? off : 0));
            main = false;
        }
    }
}
}
