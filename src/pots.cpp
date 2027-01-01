#include "pots.h"
#include "bucket.h"
#include "fit.h"
#include "game/chain.h"
#include "game/hold.h"
#include "loads.h"
#include "mains.h"
#include "poles.h"
#include "setdown.h"
#include "tags.h"
#include "wires.h"
#include "work.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <map>

using namespace host;
namespace pots {
constexpr float KG = 250, DAMP = .35f;                             // as lp_transformer.toml has them
constexpr double MASS[3] = { 0, .47, 0 };
constexpr double AWAY = .35, HIGH = .30, TURNED = 25;               // m and degrees it may be off its bracket and still take a bolt
constexpr double ARM = 2.8;                                        // m one reaches with the drill
constexpr int GLIDE = 30;                                          // ticks in which a bolt draws it up to the pole
constexpr unsigned SETTLES = 300;                                  // ticks after which a map that opened has everything where it was
static std::vector<Pot> all;
static int bolt = -1;
struct Way { game::Lying from, to; int n = 0; };
static std::map<uint32_t, Way> ways;                               // those that are being drawn up just now

const std::vector<Pot>& All() { return all; }
const Pot* On(uint32_t pole) { for (const Pot& p : all) if (p.pole == pole) return &p; return nullptr; }
const Pot* Of(uint32_t id) { for (const Pot& p : all) if (p.id == id) return &p; return nullptr; }
void Open(const std::vector<Pot>& was) { all = was; ways.clear(); bolt = Model("lp_bolt.mesh"); }

// ---- where it is, and where it should be
using setdown::Place;                                              // of its model: left, up, away from the pole
static bool Bracket(const poles::Pole& p, Place* to) {             // on this pole
    double a[3];
    const Point& mine = host::At("transformer", "pole");
    if (!World(p.m, host::At("pole", "transformer"), a) || !mine.there) return false;
    const double *z = p.front, *y = p.up;
    for (int k = 0; k < 3; k++) { to->axis[2][k] = z[k]; to->axis[1][k] = y[k]; to->axis[0][k] = y[(k + 1) % 3] * z[(k + 2) % 3] - y[(k + 2) % 3] * z[(k + 1) % 3]; }
    for (int k = 0; k < 3; k++) to->at[k] = a[k] - to->axis[0][k] * mine.at[0] - to->axis[1][k] * mine.at[1] - to->axis[2][k] * mine.at[2];
    return true;
}
struct Fit { bool known = false, ahead = false; double off[3] = {}, out = 9, high = 9, turned = 180; };      // off: from where it should be; ahead: on the bracket's side of the pole
static Fit Fits(uintptr_t m, const poles::Pole& p) {
    Fit f;
    machine::Part b;
    Place to;
    if (!machine::Body(m, "thing", &b) || !Bracket(p, &to)) return f;
    double side = 0, ahead_ = 0, z = 0, x = 0;
    for (int k = 0; k < 3; k++) {
        f.off[k] = b.at[k] - to.at[k];
        side += f.off[k] * to.axis[0][k]; ahead_ += f.off[k] * to.axis[2][k];
        z += b.forward[k] * to.axis[2][k]; x += b.forward[k] * to.axis[0][k];
    }
    f.known = true; f.high = f.off[1]; f.out = std::hypot(f.off[0], f.off[2]); f.turned = std::fabs(std::atan2(x, z)) * 180 / base::PI;
    f.ahead = ahead_ > -.25;
    return f;
}
static bool InPlace(const Fit& f) { return f.known && f.ahead && f.out < AWAY && std::fabs(f.high) < HIGH && f.turned < TURNED; }
static bool Mass(uintptr_t m, double at[3]) { machine::Part b; if (!machine::Body(m, "thing", &b)) return false; machine::Place(b, MASS, at); return true; }
static bool Chained(uintptr_t m) { double e[3]; game::Chain c; return World(m, host::At("transformer", "eye"), e) && game::ChainAt(site, e, .3, &c); }

static bool Goal(uintptr_t m, const poles::Pole& p, Way* w) {
    Place to;
    w->n = 0;
    return Bracket(p, &to) && setdown::Goal(m, MASS, KG, DAMP, to, &w->from, &w->to);
}
static bool Glide(uint32_t id, uintptr_t m) {                      // true: it is there, and held
    const auto i = ways.find(id);
    double mid[3];
    if (i == ways.end() || !Mass(m, mid)) return false;
    Way& w = i->second;
    const double k = std::min(1., (double)++w.n / GLIDE), s = k * k * (3 - 2 * k);
    game::Lying l;
    float n = 0;
    for (int a = 0; a < 3; a++) l.at[a] = w.from.at[a] + (w.to.at[a] - w.from.at[a]) * s;
    for (int a = 0; a < 4; a++) { l.turned[a] = (float)(w.from.turned[a] + (w.to.turned[a] - w.from.turned[a]) * s); n += l.turned[a] * l.turned[a]; }
    for (float& a : l.turned) a /= std::sqrt(n);
    if (!game::Lay(site, m, mid, KG, DAMP, l)) { ways.erase(i); return false; }
    if (w.n < GLIDE) return true;
    ways.erase(i);
    return game::Hold(site, m, l.at, KG, DAMP);
}

bool Set(uint32_t id, uint32_t pole, int wire) {                   // it hangs there, wired, as if a crew had done it
    const tags::Thing* t = tags::Of(id);
    const poles::Pole* p = poles::Of(pole);
    Way w;
    if (!t || !p || !p->state.firm || On(pole) || Of(id) || !Goal(t->m, *p, &w) || !game::Lay(site, t->m, w.from.at, KG, DAMP, w.to) || !game::Hold(site, t->m, w.to.at, KG, DAMP)) return false;
    Pot n;
    n.id = id; n.pole = pole; n.bolt[0] = n.bolt[1] = true; n.joined = wire >= 0; n.wire = std::clamp(wire, 0, 2);
    all.push_back(n);
    return true;
}

static void Falls(size_t i, const char* why) {
    const Pot p = all[i];
    all.erase(all.begin() + (ptrdiff_t)i);
    ways.erase(p.id);
    if (const tags::Thing* t = tags::Of(p.id)) { game::LetGo(t->m); if (why) SayNear(t->at, why, 80); }
}
void Tick() {
    for (size_t i = all.size(); i-- > 0;) {
        const Pot& p = all[i];
        const tags::Thing* t = tags::Of(p.id);
        const poles::Pole* on = poles::Of(p.pole);
        if (!t || !on) { if (ticks > SETTLES) Falls(i, "The transformer came down with its pole"); continue; }
        if (!on->state.firm && ticks > SETTLES) { Falls(i, "The transformer came down with its pole"); continue; }
        if (ticks > SETTLES && !p.On() && ticks % 15 == 0 && !Chained(t->m)) { Falls(i, "One bolt does not hold it"); continue; }
        if (!on->state.firm) continue;                             // its pole may be about to be put up again: where the bracket is now says nothing
        const Fit f = Fits(t->m, *on);
        if (game::Held(t->m)) {
            if (!f.known || (f.out < .3 && std::fabs(f.high) < .3)) continue;
            game::LetGo(t->m);                                     // it hangs in the air somewhere else
        }
        if (Glide(p.id, t->m)) continue;
        double mid[3];
        Way w;
        if (f.known && f.out < .05 && std::fabs(f.high) < .05 && f.turned < 4) { if (Mass(t->m, mid)) game::Hold(site, t->m, mid, KG, DAMP); }
        else if (f.known && ((f.out < 1.5 && std::fabs(f.high) < 1.5) || ticks <= SETTLES) && Goal(t->m, *on, &w)) {
            if (f.out > 1.5 || std::fabs(f.high) > 1.5) w.n = GLIDE;      // from far off at once, not through everything on the way
            ways[p.id] = w;
        }
        else if (ticks > SETTLES) Falls(i, nullptr);
    }
    if (ticks < SETTLES / 4) return;
    // One that hangs just before its bracket is eased in front of it, as somebody with a hand on it would
    static uint32_t told = 0;
    bool any = false;
    for (const tags::Thing& t : tags::All()) {
        if (t.item != "lp_transformer" || Of(t.id)) continue;
        const poles::Pole* p = poles::Near(t.at[0], t.at[2], 1.6);
        if (!p || !p->state.firm || On(p->id)) continue;
        const Fit f = Fits(t.m, *p);
        Place to;
        if (!f.known || !f.ahead || f.out > 1 || std::fabs(f.high) > 1 || f.turned > 70 || !Chained(t.m) || !Bracket(*p, &to)) continue;
        loads::Guide(t.m, to.at, std::atan2(to.axis[0][0], to.axis[0][2]));
        if (InPlace(f)) { any = true; if (told != t.id) SayNear(t.at, "The transformer sits before its bracket. Bolt it on"); told = t.id; }
    }
    if (!any && ticks % 60 == 0) told = 0;
}

// ---- by hand
static bool Wired(uint32_t pole) { return std::any_of(wires::All().begin(), wires::All().end(), [&](const wires::Span& s) { return s.Up() && (s.end[0] == pole || s.end[1] == pole); }); }
struct Spot { uintptr_t m = 0; uint32_t id = 0; const poles::Pole* pole = nullptr; int what = -1; double at[3] = {}, off = 9; };      // what: 0 and 1 its bolts, 2 its lead
static Spot Find() {
    Spot s;
    for (const tags::Thing& t : tags::All()) {
        if (t.item != "lp_transformer" || std::hypot(t.at[0] - me[0], t.at[1] - me[1], t.at[2] - me[2]) > 6) continue;
        const Pot* h = Of(t.id);
        const poles::Pole* p = h ? poles::Of(h->pole) : poles::Near(t.at[0], t.at[2], 1.6);
        if (!p || !p->state.firm || (!h && (On(p->id) || !InPlace(Fits(t.m, *p)) || !Chained(t.m)))) continue;
        for (int i = 0; i < 3; i++) {
            double at[3];
            if (i == 2 && !(h && h->On() && !h->joined && Wired(p->id))) continue;
            if (!World(i == 2 ? t.m : p->m, i == 2 ? host::At("transformer", "high_1") : host::At("pole", i ? "transformer_bolt_2" : "transformer_bolt_1"), at) || work::Far(at) > ARM) continue;
            const double a = work::Off(at) + (i < 2 && h && h->bolt[i] ? .35 : 0);      // what is still to do comes first
            if (a > 1.3 || a >= s.off) continue;
            s = { t.m, t.id, p, i, { at[0], at[1], at[2] }, a };
        }
    }
    return s;
}
std::string Where(const double by[3], double within) {              // how one that is on its way up here still has to move
    for (const tags::Thing& t : tags::All()) {
        if (t.item != "lp_transformer" || Of(t.id) || std::hypot(t.at[0] - by[0], t.at[2] - by[2]) > within) continue;
        const poles::Pole* p = poles::Near(t.at[0], t.at[2], 3);
        if (!p || !p->state.firm || !Chained(t.m)) continue;
        const Fit f = Fits(t.m, *p);
        if (!f.known || std::fabs(f.high) > 6) continue;
        if (On(p->id)) return "There is a transformer on this pole already";
        if (f.high < -HIGH) return Says("The transformer hangs %.1f m too low", -f.high);
        if (f.high > HIGH) return Says("The transformer hangs %.1f m too high", f.high);
        if (!f.ahead) return "The transformer is on the wrong side: its bracket is where the crossarm is bolted on";
        if (f.out > AWAY) return Says("The transformer is %.1f m away from its bracket", f.out);
        if (f.turned > TURNED) return Says("The transformer's back has to face the pole. Turn it %.0f degrees", f.turned);
        return "The transformer is in its place: bolt it on";
    }
    return "";
}
static const char* const BOLTS[2] = { "transformer_bolt_1", "transformer_bolt_2" };
bool Seat(uint32_t pole, double eye[3], double bolt_at[2][3]) {
    const poles::Pole* p = poles::Of(pole);
    Place to;
    if (!p || !Bracket(*p, &to)) return false;
    const Point& e = host::At("transformer", "eye");
    for (int k = 0; k < 3; k++) eye[k] = to.at[k] + to.axis[0][k] * e.at[0] + to.axis[1][k] * e.at[1] + to.axis[2][k] * e.at[2];
    return World(p->m, host::At("pole", BOLTS[0]), bolt_at[0]) && World(p->m, host::At("pole", BOLTS[1]), bolt_at[1]);
}
bool Could(uint32_t id, uint32_t pole) {
    const tags::Thing* t = tags::Of(id);
    const poles::Pole* p = poles::Of(pole);
    const Pot *h = Of(id), *on = On(pole);
    return t && p && p->state.firm && (!on || on->id == id) && (h ? h->pole == pole : InPlace(Fits(t->m, *p))) && Chained(t->m);
}
bool Bolt(uint32_t id, uint32_t pole, int i) {
    if (i < 0 || i > 1 || !Could(id, pole)) return false;
    const auto mine = std::find_if(all.begin(), all.end(), [&](const Pot& p) { return p.id == id; });
    if (mine != all.end()) { mine->bolt[i] = true; return true; }
    Pot p; p.id = id; p.pole = pole; p.bolt[i] = true;
    all.push_back(p);
    return true;
}
bool Lead(uint32_t pole, bool clamp) {
    const auto mine = std::find_if(all.begin(), all.end(), [&](const Pot& p) { return p.pole == pole; });
    const tags::Thing* t = mine == all.end() ? nullptr : tags::Of(mine->id);
    rope::V pin[3];
    double at[3];
    if (!t || !mine->On() || mine->joined || !Wired(pole) || mains::Live(pole) || !wires::Pins(pole, pin) || !World(t->m, host::At("transformer", "high_1"), at)) return false;
    if (!clamp) return true;
    mine->wire = 0;
    for (int i = 1; i < 3; i++) if (rope::Far(wires::Of(at), pin[i]) < rope::Far(wires::Of(at), pin[mine->wire])) mine->wire = i;
    return mine->joined = true;
}
static bool Hanging() {
    const std::string how = Where(me, 5);
    if (how.empty()) return false;
    const bool there = how.find("in its place") != how.npos;
    Card("Transformer", there ? "It is in its place. Bring the bucket closer to its bolts" : how, nullptr, nullptr, there ? nullptr : "The crane moves it: from its cab, or with the remote control from up here");
    return true;
}
void Tells() {                                                     // to whoever sits in a crane's cab
    for (const trucks::Truck& t : trucks::All()) if (t.rig->crane && machine::Occupied(t.m)) if (const std::string how = Where(t.at, 16); !how.empty()) Card("Transformer", how);
}
bool Loosens() { const Spot s = Find(); const Pot* p = Of(s.id); return s.what >= 0 && s.what < 2 && p && p->bolt[s.what] && Chained(s.m) && !(p->joined && mains::Live(p->pole)); }
bool Drill(HandHeld* h, double* off) {
    const Spot s = Find();
    if (off) *off = s.what < 0 ? 9 : s.off;
    if (!h) return s.what >= 0;
    if (s.what < 0) return Hanging();
    const auto mine = std::find_if(all.begin(), all.end(), [&](const Pot& p) { return p.id == s.id; });
    const double done = work::Share();
    if (s.what == 2) {
        rope::V pin[3];
        if (!wires::Pins(s.pole->id, pin)) return false;
        int w = 0;
        for (int i = 1; i < 3; i++) if (work::Off(&pin[i].x) < work::Off(&pin[w].x)) w = i;
        if (mains::Live(s.pole->id)) { Card("Transformer", "The wire is live", nullptr, nullptr, "Switch the supply off before you put the lead on it"); return true; }
        Card("Transformer", done > 0 ? Says("Clamping its lead to the wire, %.0f%%", done * 100) : "It is bolted on", "Hold to clamp its lead to the wire", nullptr, "Look at the wire it should go to");
        if (work::Takes(0xA0000 + s.id * 4 + 2, 1.6, h->work_held != 0)) { mine->joined = true; mine->wire = w; ml->Toast("The lead is on. Its fuse is still open"); }
        return true;
    }
    const bool tight = mine != all.end() && mine->bolt[s.what];
    if (tight) {
        const bool held = Chained(s.m), live = mine->joined && mains::Live(s.pole->id);
        Card("Transformer", done > 0 ? Says("Loosening it, %.0f%%", done * 100) : "This bolt is tight", nullptr, held && !live ? "Hold to loosen it" : nullptr, live ? "The line is live" : held ? nullptr : "Chain it to a crane's hook before you take it down");
        if (held && !live && work::Takes(0xA0000 + s.id * 4 + (uint32_t)s.what + 0x8000, 1.4, h->smooth_held != 0)) {
            mine->bolt[s.what] = false; mine->joined = false;
            if (!mine->bolt[0] && !mine->bolt[1]) { Falls((size_t)(mine - all.begin()), nullptr); ml->Toast("It hangs from the hook again"); }
        }
        return true;
    }
    if (h->work_held) fit::Bore(h, s.at);
    Card("Transformer", done > 0 ? Says("Tightening the bolt, %.0f%%", done * 100) : mine == all.end() ? "It sits at its bracket" : "One bolt is in", "Hold to bolt it on", nullptr, "It takes both bolts. Until then the hook holds it");
    if (!work::Takes(0xA0000 + s.id * 4 + (uint32_t)s.what, 1.8, h->work_held != 0)) return true;
    if (mine == all.end()) { Pot p; p.id = s.id; p.pole = s.pole->id; p.bolt[s.what] = true; all.push_back(p); }
    else mine->bolt[s.what] = true;
    if (const Pot* p = Of(s.id); p && p->On()) ml->Toast("The transformer is on. Take the hook off");
    return true;
}
bool Empty(bool pressed) {
    for (const Pot& p : all) {
        const tags::Thing* t = tags::Of(p.id);
        double at[3];
        if (!t || !p.On() || !World(t->m, host::At("transformer", "fuse"), at) || work::Far(at) > 2.4 || work::Off(at) > .55) continue;
        if (mains::Ruined(p.id)) { Card("Transformer", "It is burned out. Take it down and hang a new one", nullptr, nullptr); return true; }
        const bool on = mains::On(p.id);
        Card("Transformer", !on ? "Its fuse is open" : mains::Live(p.id) ? "Its fuse is shut, and it gives power" : mains::Why(p.id), on ? "Open the fuse" : "Shut the fuse");
        if (pressed) mains::Switch(p.id, !on);
        return true;
    }
    return false;
}
bool Low(const Pot& p, double at[3]) { const poles::Pole* on = poles::Of(p.pole); return on && p.On() && World(on->m, host::At("pole", "service"), at); }

void Draw() {
    for (const Pot& p : all) {
        const tags::Thing* t = tags::Of(p.id);
        const poles::Pole* on = poles::Of(p.pole);
        if (!t || !on || std::hypot(t->at[0] - me[0], t->at[2] - me[2]) > 300) continue;
        for (int i = 0; i < 2; i++) {
            double at[3];
            machine::Part b;
            if (!p.bolt[i] || !World(on->m, host::At("pole", i ? "transformer_bolt_2" : "transformer_bolt_1"), at, &b)) continue;
            Pose q{};
            for (int k = 0; k < 3; k++) { q.x[k] = -b.left[k]; q.y[k] = b.forward[k]; q.z[k] = b.up[k]; q.at[k] = at[k] + b.up[k] * .02; }
            q.at[3] = q.at[2];
            game::Draw(site, bolt, q);
        }
        double a[3];
        rope::V pin[3];
        if (p.joined && World(t->m, host::At("transformer", "high_1"), a) && wires::Pins(p.pole, pin)) {
            const rope::V from = wires::Of(a);
            wires::Strand(wires::WIRE, wires::Hang(from, pin[p.wire], rope::Far(from, pin[p.wire]) * 1.04, 8));
        }
        double s[3];
        if (p.On() && Low(p, s)) for (const char* low : { "low_1", "low_2", "low_3" }) if (World(t->m, host::At("transformer", low), a)) {
            const rope::V from = wires::Of(a), to = wires::Of(s);
            wires::Strand(wires::CABLE, wires::Hang(from, to, rope::Far(from, to) * 1.03, 6));
        }
    }
}
}
