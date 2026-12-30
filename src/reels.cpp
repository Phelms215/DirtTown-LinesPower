#include "reels.h"
#include "company.h"
#include "game/chain.h"
#include "loads.h"
#include "tags.h"
#include "work.h"
#include <algorithm>
#include <cmath>
#include <cstring>

using namespace host;
namespace reels {
constexpr double ONTO = .30, ALONG = 25;                           // m its middle may be off the shaft; degrees off the shaft's own line
static std::vector<Trailer> all;
static All were;
struct Bundle { uintptr_t m; double at[3]; };
static std::vector<uintptr_t> big;
static std::vector<Bundle> bundles;
static int full = -1, empty = -1, bar = -1;

std::vector<Trailer>& Trailers() { return all; }
Trailer* Of(uint32_t id) { for (Trailer& t : all) if (id && t.id == id) return &t; return nullptr; }
Trailer* Near(const double at[3], double within) {
    Trailer* best = nullptr;
    for (Trailer& t : all) if (const double d = std::hypot(t.mouth[0] - at[0], t.mouth[2] - at[2]); d < within) { within = d; best = &t; }
    return best;
}
void Open(const All& was) {
    all.clear(); big.clear(); bundles.clear(); were = was;
    full = Model("lp_trailer_reel.mesh"); empty = Model("lp_trailer_reel_empty.mesh"); bar = Model("lp_trailer_bar.mesh");
}
All Metres() {
    All a = were;
    for (const Trailer& t : all) if (t.metres >= 0) a[t.id] = t.metres; else a.erase(t.id);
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
        else if (const auto m = were.find(g.id); m != were.end()) { t.metres = m->second; were.erase(m); }
        t.id = g.id; t.m = g.m;
        now.push_back(t);
    }
    all = std::move(now);
    big.clear(); bundles.clear();
    for (size_t i = 0; i < game::Machines(site); i++) {
        const uintptr_t m = game::Machine(site, i);
        if (!m) continue;
        if (machine::Is(m, "lp_big_reel")) big.push_back(m);
        else if (Bundle b{ m, {} }; machine::Is(m, "lp_pole_bundle") && game::Where(m, b.at)) bundles.push_back(b);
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
        const size_t i = Place(r);
        if (i == (size_t)-1 || !game::SendBack(site, i)) return;
        t.metres = Number("big_reel", "metres", 1000); t.turn = 0; t.set = 1;
        for (int k = 0; k < 3; k++) t.from[k] = p[k] - q[k];
        SayNear(q, Says("The reel is on the trailer: %.0f m of wire", t.metres));
        Find();
        return;
    }
}
void Tick() {
    if (ticks % 15 == 0) Find();
    for (Trailer& t : all) { World(t.m, host::At("wire_trailer", "wire_out"), t.mouth); t.set = std::max(0., t.set - .025); }
    if (!big.empty()) Guides();
    if (ticks % 6 == 0 && !big.empty()) Lands();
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
        if (t.metres >= 0) game::Draw(site, t.metres > 20 ? full : empty, q);
    }
}

// ---- by hand
bool Cutters(HandHeld* h) {
    for (const Bundle& b : bundles) {
        machine::Part body;
        if (std::hypot(b.at[0] - me[0], b.at[2] - me[2]) > 8 || !machine::Body(b.m, "thing", &body)) continue;
        const double d[3] = { me[0] - body.at[0], me[1] - body.at[1], me[2] - body.at[2] };
        const double side = std::fabs(d[0] * body.left[0] + d[2] * body.left[2]), along = d[0] * body.forward[0] + d[2] * body.forward[2];
        if (side > 2.2 || along < -6.5 || along > 7.5 || std::fabs(d[1]) > 2.5) continue;
        const double g = game::Ground(site, body.at[0], body.at[2]);
        if (!std::isfinite(g) || body.at[1] - g > .45) { Card("Bundle of 6 poles", "Its straps hold it together", nullptr, nullptr, "Set it down on the ground before you cut them: the poles roll apart"); return true; }
        Card("Bundle of 6 poles", work::Share() > 0 ? Says("Cutting, %.0f%%", work::Share() * 100) : "It lies on the ground", "Hold to cut the straps");
        if (!work::Takes(0x40000, 1.5, h->work_held != 0)) return true;
        const size_t i = Place(b.m);
        double turn = std::atan2(body.forward[0], body.forward[2]);
        const double at[3] = { body.at[0], body.at[1], body.at[2] };
        if (i == (size_t)-1 || !game::SendBack(site, i)) return true;
        for (int k = 0; k < 6; k++) {                              // side by side, each a little farther along: so no crossarm lies in another
            const double x = (k - 2.5) * .345, z = (k - 2.5) * .165;
            double p[3] = { at[0] + body.left[0] * x + body.forward[0] * z, 0, at[2] + body.left[2] * x + body.forward[2] * z };
            double high = at[1];
            for (int e : { -5, 0, 6 }) if (const double y = game::Ground(site, p[0] + body.forward[0] * e, p[2] + body.forward[2] * e); std::isfinite(y)) high = std::max(high, y);
            p[1] = high + .06;
            uintptr_t m = 0;
            if (game::Make(site, "lp_pole", p, turn, &m)) company::Paid(m); else ml->Log(MOD, "a pole of the bundle could not be laid down");
        }
        Find();
        work::Changed();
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
