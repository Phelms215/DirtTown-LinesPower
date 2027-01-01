// A made-up site: a truck with a real boom (line/boom.cpp moves it), poles, transformers and boxes that obey the same few rules as on the map
#include "../src/line/gang.h"
#include "check.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <map>
using namespace gang;
constexpr double DT = 1 / 60., PI = 3.14159265358979;

struct Mast { uint32_t id; V eye, foot, up{ 0, 1, 0 }; double yaw = 0, deep = 0; bool lies = true, in = false, firm = false; int pin[3] = {}; bool pins = false, pot = false, wired = false; };
struct Pack { uint32_t id; V at; double yaw; bool low; bool cut = false; };
struct Tub { uint32_t id; V at; double yaw = 0; uint32_t pole = 0; bool bolt[2] = {}; bool joined = false; };
struct Town : Site {
    const boom::Rig* r; boom::Read n; boom::Boom b; V at{}; double yaw = 0, speed = 0; bool gone = false, theirs = false;
    boom::Wish w; bool fills = false, asked = false; std::string said;
    std::vector<Hole> holes; std::vector<Mast> poles; std::vector<Tub> pots; std::vector<Pack> packs; bool cutters = false; int aloft = 0; bool hung_up = false, bag = true;
    V goal{}; double drives = 0; int going = THERE, refuse = 0, drove = 0; bool stuck_boom = false, hard = false; double hard_at = .9;
    uint32_t hung = 0; double length = .62; double dirt = 99; int box = 0; bool drill = false; V me{ 100, 0, 100 }; gang::Pointed points; V out{}; bool is_out = false; int outs = 0, used = 0, chained = 0;
    double swing_x = 0, swing_z = 0; bool on_truck = false, dug_through = false; std::vector<std::string> bad_moves;
    explicit Town(const char* rig) : r(boom::RigOf(rig)) {}
    V Left() const { return { std::cos(yaw), 0, -std::sin(yaw) }; }
    V Ahead() const { return { std::sin(yaw), 0, std::cos(yaw) }; }
    V Out_(const V& p) const { const V l = Left(), a = Ahead(); return { at.x + l.x * p.x + a.x * p.z, at.y + p.y, at.z + l.z * p.x + a.z * p.z }; }
    V Tip(reach::What what) const { return Out_(reach::Where(*r, reach::Now(n), what)); }
    bool Look(Truck* t) override { if (gone) return false; t->rig = r; t->read = n; t->bears = b.Bears(); t->stowed = b.Stowed(*r, n); t->still = b.Still(); t->auger = b.Hangs(); t->spins = b.Spins(); t->at = at; t->left = Left(); t->ahead = Ahead(); t->theirs = theirs; return true; }
    void Pull(const boom::Wish& v, bool f) override { w = v; fills = f; asked = true; }
    bool Point(reach::What what, V* p) override { if (!reach::Has(*r, what)) return false; *p = Tip(what); return true; }
    bool Go(double x, double z, double) override { goal = { x, 0, z }; drives = 2; going = GOES; drove++; if (n.leg[0] > .05 || !b.Stowed(*r, n)) bad_moves.push_back("drove off with its boom out or its legs down"); return true; }
    int Going(std::string* why) override { if (going == FAILED) *why = "the truck does not get through there"; return going; }
    void Stand(const V& p, double, bool) override { if (!is_out) outs++; is_out = true; out = p; }
    void Leave() override { is_out = false; }
    void Say(const std::string& s) override { said = s; if (getenv("TALK")) printf("       \"%s\"\n", s.c_str()); }
    double Ground(double, double) override { return 0; }
    bool Near(const V& p, double d) override { return std::hypot(p.x - me.x, p.y - me.y, p.z - me.z) < d; }
    V Player() override { return me; }
    gang::Pointed Points() override { return points; }
    double Weight() const { if (!hung) return 0; for (const Mast& p : poles) if (p.id == hung) return p.firm ? 0 : p.in && p.deep >= Dug(p) - .01 ? 300 : 4500; for (const Pack& p : packs) if (p.id == hung) return p.at.y < .02 ? 1100 : 27000; for (const Tub& p : pots) if (p.id == hung) return (p.bolt[0] && p.bolt[1]) || (p.at.y < .02 && !p.pole) ? 300 : 2600; return 0; }
    uint32_t Hung(double* p) override { *p = Weight(); return hung; }
    V EyeOf(uint32_t id) const { for (const Mast& p : poles) if (p.id == id) return p.eye; for (const Pack& p : packs) if (p.id == id) return { p.at.x, p.at.y + .94, p.at.z }; for (const Tub& p : pots) if (p.id == id) return { p.at.x, p.at.y + 1.42, p.at.z }; return {}; }
    bool Chain(uint32_t id) override { const V e = EyeOf(id), h = Tip(reach::HOOK); const double d = std::hypot(e.x - h.x, e.y - h.y, e.z - h.z); if (d > 1.5 || hung) return false; if (!is_out) bad_moves.push_back("chained it from the cab"); hung = id; length = std::max(.5, d); chained++; return true; }
    bool Unchain() override { if (Weight() > 1200) { bad_moves.push_back("let a load drop"); } hung = 0; return true; }
    void Guide(uint32_t id, const V& to, double y) override {
        for (Mast& p : poles) if (p.id == id && p.up.y > .96) { swing_x += std::clamp(to.x - p.up.x * 5.2 - p.foot.x, -.3, .3) * DT * 1.5; swing_z += std::clamp(to.z - p.up.z * 5.2 - p.foot.z, -.3, .3) * DT * 1.5; p.yaw += std::clamp(std::remainder(y - p.yaw, 2 * PI), -1., 1.) * DT; }
        for (Tub& p : pots) if (p.id == id) { swing_x += std::clamp(to.x - p.at.x, -.3, .3) * DT; swing_z += std::clamp(to.z - p.at.z, -.3, .3) * DT; p.yaw += std::clamp(std::remainder(y - p.yaw, 2 * PI), -1., 1.) * DT; }
        swing_x = std::clamp(swing_x, -.35, .35); swing_z = std::clamp(swing_z, -.35, .35);
    }
    std::vector<Hole> Holes() override { for (Hole& h : holes) { h.pole = 0; h.firm = false; for (const Mast& p : poles) if (p.in && std::hypot(p.foot.x - h.at.x, p.foot.z - h.at.z) < .6) { h.pole = p.id; h.firm = p.firm; } } return holes; }
    std::vector<Load> Loads() override { std::vector<Load> v; for (const Mast& p : poles) if (!p.firm) v.push_back({ p.id, POLE, "pole", p.eye, p.foot, p.lies && hung != p.id }); for (const Tub& p : pots) v.push_back({ p.id, POT, "transformer", EyeOf(p.id), p.at, !p.pole && hung != p.id }); for (const Pack& p : packs) if (!p.cut) v.push_back({ p.id, BUNDLE, "bundle", EyeOf(p.id), p.at, hung != p.id, p.at.y < .05, p.yaw }); return v; }
    gang::Stand Pole(uint32_t id) override { for (const Mast& p : poles) if (p.id == id) return { true, p.in, p.firm, p.foot, p.up, p.yaw, p.deep }; return {}; }
    std::vector<gang::Arm> Arms() override {
        std::vector<gang::Arm> v;
        for (const Mast& p : poles) if (p.firm) {
            gang::Arm a; a.pole = p.id; a.yaw = p.yaw; a.foot = p.foot; a.pins = p.pins; a.pot = p.pot; const double s = std::sin(p.yaw), c = std::cos(p.yaw), g[3] = { -1.12, .45, 1.12 };
            for (int i = 0; i < 3; i++) { a.pin[i] = { p.foot.x + c * g[i] + s * .175, p.foot.y + 11.61, p.foot.z - s * g[i] + c * .175 }; a.state[i] = p.pin[i]; }
            const auto out_ = [&](double o, double h) { return V{ p.foot.x + s * o, p.foot.y + h, p.foot.z + c * o }; };
            a.eye = out_(.5, 10.82); a.bolt[0] = out_(.145, 10.15); a.bolt[1] = out_(.145, 9.65);
            for (const Tub& o : pots) if (o.pole == p.id) { a.has = o.id; a.tight[0] = o.bolt[0]; a.tight[1] = o.bolt[1]; }
            v.push_back(a);
        }
        return v;
    }
    bool Drill(bool up) override { return drill && (hung_up || !up); }
    int Insulators(bool up) override { return up ? aloft : aloft + box; }
    bool Stock(std::string* why) override { if (!b.Stowed(*r, n)) bad_moves.push_back("filled the bag with the bucket up"); if (!bag) { *why = "no bag"; return false; } hung_up = drill; const int k = std::min(12 - aloft, box); aloft += k; box -= k; return true; }
    bool TakeInsulator() override { if (aloft <= 0) return false; aloft--; used++; return true; }
    bool Cutters() override { return cutters; }
    bool Cut(uint32_t id) override { for (Pack& p : packs) if (p.id == id && !p.cut && p.at.y < .4) { if (hung == id) bad_moves.push_back("cut one that hangs"); p.cut = true; for (int k = 0; k < 6; k++) { const double x = (k - 2.5) * .345; Lay(40 + (uint32_t)k, p.at.x + std::cos(p.yaw) * x - std::sin(p.yaw) * 5.2, p.at.z - std::sin(p.yaw) * x - std::cos(p.yaw) * 5.2, p.yaw); } return true; } return false; }
    void Pin(uint32_t pole, int i, int state) override { for (Mast& p : poles) if (p.id == pole) { if (state == 1 && p.pin[i] != 0) bad_moves.push_back("two in one hole"); if (!is_out) bad_moves.push_back("a pin from the cab"); p.pin[i] = state; } }
    bool Fits(uint32_t id, uint32_t pole) override { for (const gang::Arm& a : Arms()) if (a.pole == pole && (!a.has || a.has == id)) for (const Tub& p : pots) if (p.id == id && hung == id) return std::hypot(p.at.x - a.eye.x, p.at.z - a.eye.z) < .35 && std::fabs(p.at.y + 1.42 - a.eye.y) < .3 && std::fabs(std::remainder(p.yaw - a.yaw, 2 * PI)) < .43; return false; }
    bool Bolt(uint32_t id, uint32_t pole, int i) override { if (!Fits(id, pole)) return false; for (Tub& p : pots) if (p.id == id) { p.pole = pole; p.bolt[i] = true; } return true; }
    bool Lead(uint32_t pole, bool clamp) override { for (const Mast& p : poles) if (p.id == pole && p.wired) for (Tub& o : pots) if (o.pole == pole && !o.joined) { if (clamp) o.joined = true; return true; } return false; }

    double Dug(const Mast& p) const { for (const Hole& h : holes) if (std::hypot(p.foot.x - h.at.x, p.foot.z - h.at.z) < .32) return h.deep; return 0; }
    void Step() {
        if (!asked) { w = {}; fills = false; } asked = false;
        if (going == GOES && (drives -= DT) <= 0) { const double y = std::atan2(goal.x - at.x, goal.z - at.z); if (refuse > 0) { refuse--; going = FAILED; } else { yaw = y; at = { goal.x - std::sin(y) * 1.4, 0, goal.z - std::cos(y) * 1.4 }; going = THERE; } }
        const V h0 = Tip(reach::HOOK); n.chained = hung; n.rests = h0.y < .12; n.under = hung && h0.y < EyeOf(hung).y - .1;
        const V f = reach::Has(*r, reach::BUCKET) ? reach::Where(*r, reach::Now(n), reach::BUCKET) : V{}; n.away = std::hypot(f.x, f.z - reach::Axis(*r));
        V tip{}; if (r->crane) { const V q = reach::Where(*r, reach::Now(n), reach::AUGER); n.over = std::fabs(q.x) < 1.9 && q.z > -6.6 && q.z < 5.6; tip = Out_(q); n.digging = b.Hangs() && std::fabs(n.hangs) < 20 && tip.y < -.08; }
        const boom::Ask a = b.Step(*r, n, w, DT);
        if (!a.says.empty() && getenv("TALK")) printf("       [%s]\n", a.says.c_str());
        const auto go = [&](double& v, double ask, double rate, double lo, double hi) { v = std::clamp(v + ask * rate * DT, lo, hi); };
        for (int k = 0; k < boom::LEGS; k++) { go(n.leg[k], a.legs[k], .3, 0, .4); n.corner[k] = 1 + n.leg[k] * .937; }
        at.y = std::max(0., n.leg[0] - .5) * .9;
        const double u = n.upper, l = n.lower;
        if (!stuck_boom) go(n.slew, a.slew, r->slew_rate, -175, 175);
        go(n.lower, a.lower, r->lower_rate, -8, 85); if (r->upper) go(n.upper, a.upper, r->upper_rate, 0, 170);
        for (int k = 0; k < r->reaches; k++) go(n.reach[k], a.reach[k], r->reach_rate, 0, r->reach);
        if (r->turn) go(n.turn, a.turn, 30, r->crane ? 0 : -90, r->crane ? 180 : 90);
        n.nod += (n.lower - l) - (n.upper - u); go(n.nod, a.level, 40, -90, 90);
        if (!r->crane) return;
        go(n.hoist, a.hoist, .8, 0, 19.5); go(n.swing, a.swing, 25, 0, 105); n.hangs = 90 - n.lower - n.swing; if (b.Hangs() && n.swing > 104) n.hangs = 0;
        double feed = n.feed; go(feed, a.feed, .6, 0, 2.8);
        if (b.Hangs() && std::fabs(n.hangs) < 20) {                // it cuts only where it turns, and only a planned hole is counted
            const double low = tip.y - (feed - n.feed); Hole* in = nullptr; for (Hole& h : holes) if (std::hypot(tip.x - h.at.x, tip.z - h.at.z) < .35) in = &h;
            const double deep = in ? in->deep : 0;
            if (-low > deep) { if (!b.Spins() || (hard && -low > hard_at)) feed = std::max(0., n.feed + deep + tip.y); else if (in) in->deep = -low; else dug_through = true; }
        }
        n.feed = feed; swing_x *= 1 - DT * .3; swing_z *= 1 - DT * .3;
        const V h = Tip(reach::HOOK);
        for (Mast& p : poles) if (p.id == hung && !p.firm) {     // its eye is 9.2 m over its foot. It turns up round its foot, then it is off the ground
            const V e{ h.x + swing_x, h.y - length, h.z + swing_z }; const double dug = Dug(p), dx = e.x - p.foot.x, dz = e.z - p.foot.z, far_ = std::hypot(dx, dz);
            if (e.y > .5) p.lies = false;
            if (e.y >= 9.2 - dug) { p.eye = e; p.up = { 0, 1, 0 }; const double low = std::max(e.y - 9.2, -Dug(p)); p.foot = { e.x - std::sin(p.yaw) * .24, low, e.z - std::cos(p.yaw) * .24 }; }      // it hangs by its side
            else if (p.foot.y < 0 && dug > 0) { p.foot.y = std::max(-dug, e.y - 9.2); p.eye = { p.foot.x, p.foot.y + 9.2, p.foot.z }; }
            else if (e.y > .5) { const double r_ = std::sqrt(9.2 * 9.2 - e.y * e.y); if (far_ > .01) { p.foot.x = e.x - dx / far_ * r_; p.foot.z = e.z - dz / far_ * r_; } p.foot.y = 0; p.eye = e; p.up = { (e.x - p.foot.x) / 9.2, e.y / 9.2, (e.z - p.foot.z) / 9.2 }; }
            p.deep = std::max(0., -p.foot.y); p.in = p.deep > .3;
        }
        for (Tub& p : pots) if (p.id == hung && !(p.bolt[0] || p.bolt[1])) { p.at = { h.x + swing_x, std::max(0., h.y - length - 1.42), h.z + swing_z }; if (h.y - length < 1.3) p.at = { p.at.x, 0, p.at.z }; }
        for (Pack& p : packs) if (p.id == hung) { const double y = h.y - length - .94; if (y >= p.at.y || p.at.y > .02) p.at = { h.x + swing_x, std::max(0., y), h.z + swing_z }; }
        if (fills) for (Mast& p : poles) if (p.in && !p.firm && p.deep >= 1.5 && std::hypot(p.eye.x - h.x, p.eye.z - h.z) < 4.5) { if (dirt <= 0) break; dirt -= DT; p.yaw = p.yaw; if ((p.up.y > .96) && (fill_[p.id] += DT) > 6) { p.firm = true; p.lies = false; } }
    }
    std::map<uint32_t, double> fill_;
    void Lay(uint32_t id, double x, double z, double to) { Mast p; p.id = id; p.foot = { x, .17, z }; p.up = { std::sin(to), 0, std::cos(to) }; p.eye = { x + p.up.x * 9.2, .35, z + p.up.z * 9.2 }; poles.push_back(p); }
    Mast& Firm(uint32_t id, double x, double z, double y) { Mast p; p.id = id; p.foot = { x, -1.8, z }; p.eye = { x, 7.4, z }; p.yaw = y; p.deep = 1.8; p.in = p.firm = true; p.lies = false; poles.push_back(p); return poles.back(); }
    Hole& Plan(uint32_t id, double x, double z, double y) { Hole h; h.id = id; h.at = { x, 0, z }; h.yaw = y; holes.push_back(h); return holes.back(); }
};
static double Run(Town& t, Gang& g, double most) {
    std::string was; double s = 0;
    for (; s < most && !g.over; s += DT) { g.Step(DT, t); t.Step(); if (getenv("TALK") && g.doing.substr(0, 14) != was) { was = g.doing.substr(0, 14); printf("  %5.0f s %s\n", s, g.doing.c_str()); } }
    if (getenv("TALK") || !g.over) printf("     %.0f s, %s: %s\n", s, g.doing.c_str(), g.ended.c_str());
    return s;
}
static void Good(const char* what, const Town& t) { for (const std::string& s : t.bad_moves) printf("     %s: %s\n", what, s.c_str()); Check(what, t.bad_moves.empty() && !t.dug_through); }
static void Tell(Town& t, Gang& g, const char* text, double most = 120) {      // the order that begins like that, and until it is done
    for (const Line& l : g.Orders(t)) if (!l.text.rfind(text, 0)) { g.Told(l.choice, t); for (double s = 0; s < most && !g.over; s += DT) { g.Step(DT, t); t.Step(); if (s > 1 && (!g.doing.rfind("waits", 0) || !g.doing.rfind("holds the", 0))) return; } if (!g.over) { printf("     \"%s\" goes on: %s. %s\n", text, g.doing.c_str(), t.said.c_str()); Check(text, false); } return; }
    printf("     no such order: %s\n", text); for (const Line& l : g.Orders(t)) printf("       %s\n", l.text.c_str()); Check(text, false);
}
int main() {
    for (const char* rig : { "lp_crane_digger", "lp_bucket_crane" }) {      // three poles along a road
        Town t(rig); t.at = { -14, 0, -9 }; t.yaw = 1.2; for (int i = 0; i < 3; i++) { t.Plan(10 + (uint32_t)i, i * 28., 0, .4); t.Lay(20 + (uint32_t)i, i * 28. - 5, 4.5, 1.57); }
        std::string why; Check("there are poles to set", Sets(t, &why)); Poles g(1); const double s = Run(t, g, 1500); int firm = 0; double off = 0, turned = 0;
        for (const Mast& p : t.poles) { firm += p.firm; for (const Hole& h : t.holes) if (std::hypot(h.at.x - p.foot.x, h.at.z - p.foot.z) < 3) { off = std::max(off, std::hypot(h.at.x - p.foot.x, h.at.z - p.foot.z)); turned = std::max(turned, std::fabs(std::remainder(h.yaw - p.yaw, 2 * PI))); } }
        printf("     %s: %d poles in %.0f s, %.2f m and %.2f rad off at most. %s\n", rig, firm, s, off, turned, g.ended.c_str());
        Check("all three stand", firm == 3 && g.set == 3 && off < .32 && turned < .2); Check("the hook is free", !t.hung && t.b.Stowed(*t.r, t.n) && t.n.leg[0] < .05); Check("each was chained once", t.chained == 3); Good("by the rules", t);
    }
    {   // a hole somebody dug already; rock under another; no pole for a third
        Town t("lp_crane_digger"); t.at = { -12, 0, 4 }; t.Plan(10, 0, 0, 0).deep = 1.85; t.Lay(20, -4, 5, 1.57); t.Plan(12, 90, 0, 0);
        Poles g(1); Run(t, g, 900); Check("the one that can be set is", g.set == 1 && t.poles[0].firm); Good("a hole that was there", t); std::string no; Check("no more to do", !Sets(t, &no) && no.find("no pole lies ready") == 0);
        Town u("lp_crane_digger"); u.at = { -12, 0, 4 }; u.hard = true; u.Plan(10, 0, 0, 0); u.Lay(20, -4, 5, 1.57); Poles h(1); Run(u, h, 900); Check("rock: it says so and packs up", h.over && !h.set && u.said.find("deeper than") != std::string::npos && !u.hung && u.b.Stowed(*u.r, u.n));
        Town v("lp_crane_digger"); Check("nothing planned", !Sets(v, &no) && no.find("no planned pole") != std::string::npos);
    }
    {   // it does not get near; the truck goes; the player takes the levers; no dirt left
        Town t("lp_crane_digger"); t.at = { -60, 0, 4 }; t.refuse = 99; t.Plan(10, 0, 0, 0); t.Lay(20, -4, 5, 1.57); Poles g(1); Run(t, g, 300); Check("no way there", g.over && !g.set && t.drove == 8 && t.said.find("get through") != std::string::npos);
        Town u("lp_crane_digger"); u.at = { -60, 0, 4 }; u.refuse = 2; u.Plan(10, 0, 0, 0); u.Lay(20, -4, 5, 1.57); Poles h(1); for (int i = 0; i < 60 * 40; i++) { h.Step(DT, u); u.Step(); }
        u.theirs = true; for (int i = 0; i < 60; i++) { h.Step(DT, u); Check("hands off while the player has the levers", !u.asked && !h.paid); u.Step(); } u.theirs = false; Run(u, h, 900); Check("another place, and on after the player", h.set == 1);
        Town v("lp_crane_digger"); v.at = { -12, 0, 4 }; v.dirt = 0; v.Plan(10, 0, 0, 0); v.Lay(20, -4, 5, 1.57); Poles k(1); for (int i = 0; i < 60 * 500 && v.said.empty(); i++) { k.Step(DT, v); v.Step(); } for (int i = 0; i < 120; i++) { k.Step(DT, v); v.Step(); }
        Check("waits for dirt with the pole on the hook", !k.over && v.hung == 20 && !k.paid && v.said.find("enough dirt") != std::string::npos); v.dirt = 50; Run(v, k, 300); Check("and goes on", k.set == 1);
        v.gone = true; Poles z(1); z.Step(DT, v); Check("the truck is gone", z.over);
    }
    {   // from a bundle on a trailer, and from one on the ground
        for (const double high : { 1., 0. }) {
            Town t("lp_crane_digger"); t.at = { -16, 0, 2 }; for (int i = 0; i < 2; i++) t.Plan(10 + (uint32_t)i, i * 14., 0, .2); t.packs.push_back({ 30, { 5, high, 8 }, 1.4, false }); std::string no; Check("no cutters", !Sets(t, &no) && no.find("cutters") != std::string::npos); t.cutters = true; Check("a bundle will do", Sets(t, &no));
            Poles g(1); const double s = Run(t, g, 1500); int firm = 0; for (const Mast& p : t.poles) firm += p.firm; printf("     a bundle %s: %d poles in %.0f s. %s\n", high > 0 ? "on a trailer" : "on the ground", firm, s, g.ended.c_str()); Check("two out of six", firm == 2 && t.poles.size() == 6 && g.set == 2); Good("the bundle by the rules", t);
        }
        Town u("lp_crane_digger"); u.at = { -12, 0, 4 }; u.Plan(10, 0, 0, 0); u.Lay(20, -4, 5, 1.57); Poles g(1); for (int i = 0; i < 60 * 600 && g.doing.rfind("fills", 0); i++) { g.Step(DT, u); u.Step(); } Check("a save in the middle", u.hung == 20 && !g.over); auto h = Again(g.Keep(), 1); for (int i = 0; i < 60 * 300 && !h->over; i++) { h->Step(DT, u); u.Step(); } Check("goes on after it", u.poles[0].firm && !u.hung && h->over);
    }
    for (const char* rig : { "lp_bucket_truck", "lp_cherry_picker", "lp_bucket_crane" }) {      // insulators
        Town t(rig); t.at = { -16, 0, -9 }; for (int i = 0; i < 2; i++) t.Firm(20 + (uint32_t)i, i * 30., 0, .3).pins = true; t.box = 5; t.drill = true; t.poles[0].pin[1] = 1;
        Gear g(1); std::string no; Check("there is gear to hang", Hangs(*t.r, t, &no)); const double s = Run(t, g, 900); int tight = 0; for (const Mast& p : t.poles) for (const int k : p.pin) tight += k == 2;
        printf("     %s: %d insulators in %.0f s. %s\n", rig, tight, s, g.ended.c_str()); Check("six are on, five from the box", tight == 6 && !t.box && !t.aloft && t.used == 5 && g.pins == 2); Good("insulators by the rules", t); Check("packed up", t.b.Stowed(*t.r, t.n));
    }
    {   // transformers, and what is missing
        Town t("lp_bucket_crane"); t.at = { -14, 0, 9 }; for (int i = 0; i < 2; i++) { Mast& p = t.Firm(20 + (uint32_t)i, i * 30., 0, i * 2.); p.pins = p.pot = true; p.wired = !i; t.pots.push_back({ 30 + (uint32_t)i, { i * 30. + 3, 0, 5 }, 1 }); } t.box = 12; t.drill = true;
        Gear g(1); const double s = Run(t, g, 1500); int on = 0; for (const Tub& p : t.pots) on += p.pole && p.bolt[0] && p.bolt[1]; printf("     %d transformers in %.0f s. %s\n", on, s, g.ended.c_str());
        Check("both hang", on == 2 && g.pots == 2 && !t.hung); Check("the lead where there is a wire", t.pots[0].joined && !t.pots[1].joined); Good("transformers by the rules", t);
        std::string no; Town u("lp_bucket_truck"); Mast& p = u.Firm(20, 8, 0, 0); Check("nothing wanted there", !Hangs(*u.r, u, &no) && no.find("no planned pole") == 0); p.pins = true; Check("no drill", !Hangs(*u.r, u, &no) && no.find("drill") != std::string::npos); u.drill = true; Check("no insulators", !Hangs(*u.r, u, &no) && no.find("no insulators") != std::string::npos);
        p.pins = false; p.pot = true; Check("no crane", !Hangs(*u.r, u, &no) && no.find("bucket and crane") != std::string::npos); Check("a digger truck has no bucket", !Hangs(*boom::RigOf("lp_crane_digger"), u, &no));
        Town v("lp_bucket_truck"); v.at = { -10, 0, 6 }; v.Firm(20, 0, 0, 0).pins = true; v.box = 2; v.drill = true; Gear z(1); v.bag = false; Run(v, z, 100); Check("no bag to carry them in", z.over && z.ended.find("no bag") != std::string::npos); v.bag = true; Gear h(1); Run(v, h, 600); Check("two of three, then it says so", h.over && v.poles[0].pin[0] == 2 && v.poles[0].pin[1] == 2 && !v.poles[0].pin[2] && v.said.find("no insulators left") != std::string::npos);
    }
    for (const char* rig : { "lp_bucket_crane", "lp_crane_digger" }) {      // episode 2: the old transformer down, the new one up, the player at the bolts
        Town t(rig); t.at = { -25, 0, 12 }; t.Firm(20, 0, 0, .5); t.pots.push_back({ 30, { std::sin(.5) * .5, 7.6, std::cos(.5) * .5 }, .5, 20, { true, true }, true }); t.pots.push_back({ 31, { 5, 0, 7 }, 2 });
        With g(1, { 0, 0, 0 }, 20); Check("no orders before it stands", g.Orders(t).empty()); for (int i = 0; i < 60 * 120 && g.doing.rfind("waits", 0); i++) { g.Step(DT, t); t.Step(); } Check("it stands at the pole", !g.over && t.b.Bears());
        t.me = { 2, 8, 2 };
        const bool bucket = t.r->turn;
        if (bucket) Tell(t, g, "Bring the hook to the transformer");
        else { for (const Line& l : g.Orders(t)) if (!l.text.rfind("Bring the hook to the transformer", 0)) g.Told(l.choice, t); for (int i = 0; i < 60 * 90 && !t.hung; i++) { g.Step(DT, t); t.Step(); if (!g.doing.rfind("holds the hook", 0) && t.b.Still()) { t.is_out = true; t.Chain(30); t.is_out = false; } } for (int i = 0; i < 60; i++) { g.Step(DT, t); t.Step(); } }
        Check("the old one is on the hook", t.hung == 30); t.pots[0].bolt[0] = t.pots[0].bolt[1] = false; t.pots[0].pole = 0;      // the player loosens it
        t.points = { true, { -6, 0, 6 }, 0, 0 }; Tell(t, g, "Set it down where I look"); Check("the old one stands there", !t.hung && t.pots[0].at.y < .05 && std::hypot(t.pots[0].at.x + 6, t.pots[0].at.z - 6) < .6);
        t.points = { true, { 5, 1, 7 }, 31, 0 }; Tell(t, g, "Pick up"); Check("the new one hangs", t.hung == 31 && t.pots[1].at.y > .3); t.points = {};
        Tell(t, g, "Hold the transformer"); for (int i = 0; i < 600; i++) { g.Step(DT, t); t.Step(); } Check("it is held at its bracket", t.Fits(31, 20) && g.doing.find("bolt it on") != std::string::npos);
        Check("first bolt", t.Bolt(31, 20, 0)); for (int i = 0; i < 300; i++) { g.Step(DT, t); t.Step(); } Check("one bolt: it holds on", t.hung == 31); Check("second bolt", t.Bolt(31, 20, 1)); for (int i = 0; i < 60 * 40; i++) { g.Step(DT, t); t.Step(); } Check("then the chain comes off", !t.hung && t.pots[1].pole == 20);
        if (bucket) { t.me = t.Out_({ 6, 0, -3 }); Tell(t, g, "Bring the bucket down"); const V f = t.Tip(reach::BUCKET); Check("the bucket is down at the player", f.y < 2.8 && std::hypot(f.x - t.me.x, f.z - t.me.z) < 2.6); }
        t.points = { true, { 3, 4, 5 }, 0, 0 }; Tell(t, g, "Bring the hook to where I look"); const V h = t.Tip(reach::HOOK); Check("the hook is there", std::hypot(h.x - 3, h.y - 4.7, h.z - 5) < .4);
        Tell(t, g, "A little higher"); Check("a little higher", std::fabs(t.Tip(reach::HOOK).y - h.y - .3) < .15 || bucket);
        const auto orders = g.Orders(t); g.Told(orders.back().choice, t); Run(t, g, 200); Check("packed up", g.over && t.b.Stowed(*t.r, t.n) && t.n.leg[0] < .05); Good("with the player, by the rules", t);
    }
    {   // the cherry picker and the bucket truck bring only a bucket
        Town t("lp_cherry_picker"); t.at = { -30, 0, 12 }; t.Firm(20, 0, 0, .5); With g(1, {}, 20); for (int i = 0; i < 60 * 120 && g.doing.rfind("waits", 0); i++) { g.Step(DT, t); t.Step(); } Check("it stands there", !g.over); t.points = { true, { 0, 8, 0 }, 0, 20 }; Tell(t, g, "Bring the bucket to where I look", 150); const V f = t.Tip(reach::BUCKET); Check("the bucket is at the pole", std::hypot(f.x, f.z) < 1.5 && std::fabs(f.y - 6.75) < .4); for (const Line& l : g.Orders(t)) Check("no hook on it", l.text.find("hook") == std::string::npos);
    }
    Poles p(1); Gear g(1); With w(1, { 1.5, 2, -3.25 }, 77); for (const Gang* x : { (Gang*)&p, (Gang*)&g, (Gang*)&w }) { const auto y = Again(x->Keep(), 1); Check("kept and taken up again", y && y->Keep() == x->Keep()); } for (const char* s : { "", "with", "with 3 nan 0 0", "other" }) Check("nonsense", !Again(s, 1));
    return Done();
}
