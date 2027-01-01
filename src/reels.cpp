#include "reels.h"
#include "company.h"
#include "game/chain.h"
#include "line/steady.h"
#include "loads.h"
#include "setdown.h"
#include "tags.h"
#include "work.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <map>
#include <set>

using namespace host;
namespace reels {
constexpr double ONTO = .30, ALONG = 25;                           // m its middle may be off the shaft; degrees off the shaft's own line
static std::vector<Trailer> all;
static All were;
struct Bundle { uintptr_t m; double at[3]; };
static std::vector<uintptr_t> big;
static std::vector<Bundle> bundles;
static std::vector<uintptr_t> cradles;                             // the pole trailers
struct Laid { uintptr_t on; unsigned when; };
static std::map<uintptr_t, Laid> fresh;                            // bundles just laid on a trailer: do they come to lie right?
static std::set<uintptr_t> sits;                                   // bundles that lie on one, and have not been lifted clear of it since
static int full = -1, steel_full = -1, empty = -1, bar = -1;

std::vector<Trailer>& Trailers() { return all; }
Trailer* Of(uint32_t id) { for (Trailer& t : all) if (id && t.id == id) return &t; return nullptr; }
Trailer* Near(const double at[3], double within) {
    Trailer* best = nullptr;
    for (Trailer& t : all) if (const double d = std::hypot(t.mouth[0] - at[0], t.mouth[2] - at[2]); d < within) { within = d; best = &t; }
    return best;
}
void Open(const All& was) {
    all.clear(); big.clear(); bundles.clear(); cradles.clear(); sits.clear(); fresh.clear(); were = was;
    full = Model("lp_trailer_reel.mesh"); steel_full = Model("lp_trailer_reel_hv.mesh"); empty = Model("lp_trailer_reel_empty.mesh"); bar = Model("lp_trailer_bar.mesh");
}
All Metres() {
    All a = were;
    for (const Trailer& t : all) if (t.metres >= 0) a[t.id] = { t.metres, t.high }; else a.erase(t.id);
    return a;
}
static double Thick(double metres) {                               // the radius of the wire that is on it
    const double a = Number("wire_trailer", "wire_radius_empty", .42), b = Number("wire_trailer", "wire_radius_full", .862), most = Number("wire_trailer", "metres", 1000);
    return std::sqrt(a * a + (b * b - a * a) * std::clamp(metres / most, 0., 1.));
}
void Use(uint32_t id, double metres) {
    Trailer* t = Of(id);
    if (!t || t->metres < 0) return;
    t->turn = std::remainder(t->turn + metres / Thick(t->metres), 2 * base::PI);
    t->metres = std::clamp(t->metres - metres, 0., 1.05 * Number("wire_trailer", "metres", 1000));
}
static void Find() {
    std::vector<Trailer> now;
    for (const tags::Thing& g : tags::All()) if (g.item == "lp_wire_trailer") {
        Trailer t;
        if (const Trailer* was = Of(g.id)) t = *was;
        else if (const auto m = were.find(g.id); m != were.end()) { t.metres = m->second.metres; t.high = m->second.high; were.erase(m); }
        t.id = g.id; t.m = g.m;
        now.push_back(t);
    }
    all = std::move(now);
    big.clear(); bundles.clear(); cradles.clear();
    for (size_t i = 0; i < game::Machines(site); i++) {
        const uintptr_t m = game::Machine(site, i);
        if (!m) continue;
        if (machine::Is(m, "lp_big_reel") || machine::Is(m, "lp_hv_reel")) big.push_back(m);
        else if (machine::Is(m, "lp_pole_trailer")) cradles.push_back(m);
        else if (Bundle b{ m, {} }; machine::Is(m, "lp_pole_bundle") && game::Where(m, b.at)) bundles.push_back(b);
    }
}
// A bundle on a crane that is brought close over a pole trailer goes onto it by itself, tops to the back, and its chains come off
constexpr double BUNDLE_MID[3] = { 0, .5345, 0 };
static bool OnCradles(uintptr_t trailer, uintptr_t but) {          // something lies there already
    double seat[3], mid[3];
    machine::Part b;
    if (!World(trailer, host::At("pole_trailer", "bundle"), seat, &b)) return true;
    for (size_t i = 0; i < game::Machines(site); i++) {
        const uintptr_t m = game::Machine(site, i);
        machine::Part p;
        const bool pole = m && machine::Is(m, "lp_pole");
        if (!m || m == but || (!pole && !machine::Is(m, "lp_pole_bundle")) || !machine::Body(m, "thing", &p)) continue;
        machine::Place(p, BUNDLE_MID, mid);
        double off[3] = {};
        for (int k = 0; k < 3; k++) { const double d = mid[k] - seat[k]; off[0] += d * b.left[k]; off[1] += d * b.up[k]; off[2] += d * b.forward[k]; }
        if (std::fabs(off[0]) < .95 && off[1] > 0 && off[1] < 1.6 && std::fabs(off[2]) < 5) return true;
    }
    return false;
}
static void Loads() {
    for (const Bundle& one : bundles) for (const uintptr_t t : cradles) {
        double seat[3], mid[3], off[3] = {}, along = 0;
        machine::Part a, b;
        if (std::hypot(one.at[0] - me[0], one.at[2] - me[2]) > 150 || !machine::Body(one.m, "thing", &a) || !World(t, host::At("pole_trailer", "bundle"), seat, &b)) continue;
        machine::Place(a, BUNDLE_MID, mid);
        for (int k = 0; k < 3; k++) {
            const double d = mid[k] - (seat[k] + b.up[k] * BUNDLE_MID[1]);
            off[0] += d * b.left[k]; off[1] += d * b.up[k]; off[2] += d * b.forward[k]; along += (double)a.forward[k] * b.forward[k];
        }
        const steady::Cradle is = steady::Over(off, along);
        if (const auto f = fresh.find(one.m); f != fresh.end() && f->second.on == t && ticks >= f->second.when + 90) {
            fresh.erase(f);
            if (is != steady::LIES) SayNear(seat, "The poles do not lie right: something is in their way. Lift them off, make room behind the trailer and try again", 60);
        }
        if (is == steady::LIES) { sits.insert(one.m); break; }
        if (is == steady::CLEAR) continue;
        if (sits.count(one.m)) break;                              // it is just being lifted off
        std::vector<uint32_t> chains;
        loads::Chains(one.m, &chains);
        if (chains.empty() || is == steady::BESIDE) continue;
        if (is == steady::ACROSS) { if (ticks % 240 == 0) SayNear(seat, "Turn the poles so they lie along the trailer", 25); continue; }
        if (OnCradles(t, one.m)) { if (ticks % 240 == 0) SayNear(seat, "There are poles on this trailer already", 25); continue; }
        setdown::Place to{};
        for (int k = 0; k < 3; k++) { to.at[k] = seat[k] + b.up[k] * .01; to.axis[0][k] = -b.left[k]; to.axis[1][k] = b.up[k]; to.axis[2][k] = -b.forward[k]; }
        game::Lying from, lies;
        if (!setdown::Goal(one.m, BUNDLE_MID, 2740, .35f, to, &from, &lies) || !game::Lay(site, one.m, from.at, 2740, .35f, lies)) continue;
        loads::Open();                                             // whoever steadied it lets go
        for (const uint32_t c : chains) if (!game::ChainOff(site, c)) ml->Log(MOD, "a chain of the bundle did not come off");
        sits.insert(one.m); fresh[one.m] = { t, ticks };
        SayNear(seat, "The poles are on the trailer, and the chain is off", 60);
        work::Changed();
        return;
    }
    for (auto i = sits.begin(); i != sits.end();) {                // off again once it is well clear of every trailer, or gone
        bool there = false;
        for (const Bundle& one : bundles) if (one.m == *i) for (const uintptr_t t : cradles) {
            double seat[3], mid[3], off[3] = {};
            machine::Part a, b;
            if (!machine::Body(one.m, "thing", &a) || !World(t, host::At("pole_trailer", "bundle"), seat, &b)) continue;
            machine::Place(a, BUNDLE_MID, mid);
            for (int k = 0; k < 3; k++) { const double d = mid[k] - (seat[k] + b.up[k] * BUNDLE_MID[1]); off[0] += d * b.left[k]; off[1] += d * b.up[k]; off[2] += d * b.forward[k]; }
            if (steady::Over(off, 1) != steady::CLEAR) there = true;
        }
        if (there) ++i; else i = sits.erase(i);
    }
}
static size_t Place(uintptr_t m) { return tags::Place(m); }
static void Guides() {                                             // the last metre: its bar finds the brackets, and one person can work the crane alone
    for (const uintptr_t r : big) for (const Trailer& t : all) {
        double p[3], q[3], e[3];
        machine::Part a, b;
        game::Chain c;
        const Point top{ "thing", { 0, 2.02, 0 }, true };
        if (t.metres >= 0 || !World(r, host::At("big_reel", "shaft"), p, &a) || !World(t.m, host::At("wire_trailer", "shaft"), q, &b)) continue;
        if (std::hypot(p[0] - q[0], p[2] - q[2]) > .8 || p[1] < q[1] - .1 || p[1] > q[1] + 1.4 || !World(r, top, e) || !game::ChainAt(site, e, .3, &c)) continue;
        if (std::fabs(a.left[0] * b.left[0] + a.left[2] * b.left[2]) < std::cos(ALONG * base::PI / 180)) continue;
        loads::Guide(r, q, std::atan2(b.left[0], b.left[2]));
    }
}
static void Lands() {                                              // a full reel that was lowered onto a shaft
    for (const uintptr_t r : big) for (Trailer& t : all) {
        double p[3], q[3];
        machine::Part a, b;
        if (t.metres >= 0 || !World(r, host::At("big_reel", "shaft"), p, &a) || !World(t.m, host::At("wire_trailer", "shaft"), q, &b)) continue;
        const double off = std::hypot(p[0] - q[0], p[1] - q[1], p[2] - q[2]), line = std::fabs((double)a.left[0] * b.left[0] + (double)a.left[1] * b.left[1] + (double)a.left[2] * b.left[2]);
        if (off > ONTO) { if (off < 1.6 && p[1] > q[1] - .2 && ticks % 120 == 0) SayNear(q, line < std::cos(ALONG * base::PI / 180) ? "Turn the reel so its shaft lies along that of the trailer" : "Lower it onto the trailer's shaft", 25); continue; }
        if (line < std::cos(ALONG * base::PI / 180)) continue;
        double eye[3];
        const Point top{ "thing", { 0, 2.02, 0 }, true };
        game::Chain c;
        if (World(r, top, eye) && game::ChainAt(site, eye, .6, &c)) game::ChainOff(site, c.id);
        const bool steel = machine::Is(r, "lp_hv_reel");
        const size_t i = Place(r);
        if (i == (size_t)-1 || !game::SendBack(site, i)) return;
        t.metres = Number("big_reel", "metres", 1000); t.turn = 0; t.set = 1; t.high = steel;
        for (int k = 0; k < 3; k++) t.from[k] = p[k] - q[k];
        SayNear(q, Says("The reel is on the trailer: %.0f m of %swire", t.metres, t.high ? "high-voltage " : ""));
        Find();
        return;
    }
}
void Tick() {
    if (ticks % 15 == 0) Find();
    for (Trailer& t : all) { World(t.m, host::At("wire_trailer", "wire_out"), t.mouth); t.set = std::max(0., t.set - .025); }
    if (!big.empty()) Guides();
    if (ticks % 6 == 0 && !big.empty()) Lands();
    if (ticks % 6 == 3 && !bundles.empty()) Loads();
}
void Draw() {
    for (const Trailer& t : all) {
        double p[3];
        machine::Part b;
        if (!World(t.m, host::At("wire_trailer", "shaft"), p, &b) || std::hypot(p[0] - me[0], p[2] - me[2]) > 300) continue;
        // An empty one has its bar on it, or that is in the reel that hangs over it: it goes through before that is lifted on
        for (const uintptr_t r : big) if (double at[3]; t.metres < 0) {
            machine::Part a;
            const Point eye{ "thing", { 0, 2.02, 0 }, true };
            double e[3];
            game::Chain c;
            if (!World(r, host::At("big_reel", "shaft"), at, &a) || std::hypot(at[0] - p[0], at[2] - p[2]) > 4 || !World(r, eye, e) || !game::ChainAt(site, e, .3, &c)) continue;
            const double way = a.left[0] * b.left[0] + a.left[2] * b.left[2] < 0 ? -1 : 1;
            b = a;                                                 // its disc stays on the brake's side
            for (int k = 0; k < 3; k++) { p[k] = at[k]; b.left[k] = (float)(b.left[k] * way); b.forward[k] = (float)(b.forward[k] * way); }
            break;
        }
        for (int k = 0; k < 3; k++) p[k] += t.from[k] * t.set;
        Pose q{};
        const double c = std::cos(t.turn), s = std::sin(t.turn);
        for (int k = 0; k < 3; k++) { q.x[k] = b.left[k]; q.y[k] = (float)(b.up[k] * c + b.forward[k] * s); q.z[k] = (float)(b.forward[k] * c - b.up[k] * s); q.at[k] = p[k]; }
        q.at[3] = q.at[2];
        game::Draw(site, bar, q);
        if (t.metres >= 0) game::Draw(site, t.metres > 20 ? t.high ? steel_full : full : empty, q);
    }
}

// ---- by hand
static bool Lies(const machine::Part& body, double mid[3], double* low) {      // on the ground. low: its lower side
    const double g = game::Ground(site, body.at[0], body.at[2]);
    machine::Place(body, BUNDLE_MID, mid);
    *low = mid[1] - std::fabs(body.left[1]) * .50 - std::fabs(body.up[1]) * (body.up[1] > 0 ? .53 : .34);      // it may lie on any of its sides
    return std::isfinite(g) && *low - g <= .45;
}
static bool Apart(const Bundle& b, const machine::Part& body, const double mid[3], double low) {      // its straps are cut
    const size_t i = Place(b.m);
    double turn = std::atan2(body.forward[0], body.forward[2]);
    const double at[3] = { mid[0], low, mid[2] }, flat = std::max(.1, (double)std::hypot(body.forward[0], body.forward[2])), fx = body.forward[0] / flat, fz = body.forward[2] / flat;
    if (i == (size_t)-1 || !game::SendBack(site, i)) return false;
    for (int k = 0; k < 6; k++) {                              // side by side, each a little farther along: so no crossarm lies in another
        const double x = (k - 2.5) * .345, z = (k - 2.5) * .165;
        double p[3] = { at[0] + fz * x + fx * z, 0, at[2] - fx * x + fz * z };
        double high = at[1];
        for (int e : { -5, 0, 6 }) if (const double y = game::Ground(site, p[0] + fx * e, p[2] + fz * e); std::isfinite(y)) high = std::max(high, y);
        p[1] = high + .06;
        uintptr_t m = 0;
        if (game::Make(site, "lp_pole", p, turn, &m)) company::Paid(m); else ml->Log(MOD, "a pole of the bundle could not be laid down");
    }
    Find();
    return true;
}
bool Low(uintptr_t m) { machine::Part b; double mid[3], low; return machine::Body(m, "thing", &b) && Lies(b, mid, &low); }
bool Cut(uintptr_t m) {
    for (const Bundle& b : bundles) if (machine::Part body; b.m == m && machine::Body(m, "thing", &body)) { double mid[3], low; const Bundle one = b; return Lies(body, mid, &low) && Apart(one, body, mid, low); }
    return false;
}
bool Cutters(HandHeld* h) {
    for (const Bundle& b : bundles) {
        machine::Part body;
        if (std::hypot(b.at[0] - me[0], b.at[2] - me[2]) > 8 || !machine::Body(b.m, "thing", &body)) continue;
        const double d[3] = { me[0] - body.at[0], me[1] - body.at[1], me[2] - body.at[2] };
        const double side = std::fabs(d[0] * body.forward[2] - d[2] * body.forward[0]), along = d[0] * body.forward[0] + d[2] * body.forward[2];
        if (side > 2.2 || along < -6.5 || along > 7.5 || std::fabs(d[1]) > 2.5) continue;
        double mid[3], low;
        if (!Lies(body, mid, &low)) { Card("Bundle of 6 poles", "Its straps hold it together", nullptr, nullptr, "Set it down on the ground before you cut them: the poles roll apart"); return true; }
        Card("Bundle of 6 poles", work::Share() > 0 ? Says("Cutting, %.0f%%", work::Share() * 100) : "It lies on the ground", "Hold to cut the straps");
        if (!work::Takes(0x40000, 1.5, h->work_held != 0)) return true;
        if (Apart(b, body, mid, low)) work::Changed();
        return true;
    }
    return false;
}
bool Empty(bool held) {
    for (Trailer& t : all) {
        double p[3];
        if (t.metres < 0 || t.metres > 20 || !World(t.m, host::At("wire_trailer", "shaft"), p) || work::Far(p) > 2.3) continue;
        Card("Wire trailer", work::Share() > 0 ? Says("%.0f%%", work::Share() * 100) : "Its reel is empty", "Hold to roll it off");
        if (work::Takes(0x50000 + t.id, 2, held)) t.metres = -1;
        return true;
    }
    return false;
}
}
