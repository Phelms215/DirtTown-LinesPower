#include "pulls.h"
#include "bucket.h"
#include "fit.h"
#include "mains.h"
#include "poles.h"
#include "reels.h"
#include "towers.h"
#include "trucks.h"
#include "wires.h"
#include "work.h"
#include <algorithm>
#include <cmath>
#include <cstring>

using namespace host;
using pull::V;
using wires::Of;
namespace pulls {
constexpr double REACH = 2.7, FOOT = 2.2;                          // m to a crossarm's roller; m to a pole's foot
struct Line {
    pull::Job job;
    std::vector<V> guide, wire;                                    // where each metre of them is
    double before = 0;
    uint32_t truck = 0;                                            // whose winch it was on a tick ago
};
static std::vector<Line> all;
static uint32_t next = 1, mine = 0;                                // mine: what the player holds is of this one
static bool heavy = false;
static int without = 0, roller = -1, board = -1;
static pull::World world;

bool Uses(uint32_t pole) {
    for (const Line& l : all) {
        for (const rope::Line* r : { &l.job.guide, &l.job.wire }) for (const rope::Hold& h : r->holds) if ((h.kind == rope::ROLLER || h.kind == rope::TIED) && h.id == pole) return true;
        if (std::find(l.job.poles.begin(), l.job.poles.end(), pole) != l.job.poles.end()) return true;
    }
    return false;
}
static Line* Get(uint32_t id) { for (Line& l : all) if (id && l.job.id == id) return &l; return nullptr; }
bool Holds() { return mine != 0; }
void Open(const std::vector<std::string>& was) {
    all.clear(); next = 1; mine = 0; without = 0; world = {};
    for (const std::string& s : was) {
        Line l;
        if (!l.job.Load(s)) { ml->Log(MOD, "a line that was being pulled could not be read"); continue; }
        l.before = l.job.paid;
        next = std::max(next, l.job.id + 1);
        all.push_back(std::move(l));
    }
    roller = Model("lp_roller.mesh"); board = Model("lp_board.mesh");
}
std::vector<std::string> Keep() {
    std::vector<std::string> v;
    for (const Line& l : all) v.push_back(l.job.Save());
    return v;
}

// ---- what there is on the map
static bool Roller(const poles::Pole& p, double at[3]) {           // between two of the insulators
    Point q = host::At("pole", "insulator_1");
    q.at[0] = -.335; q.at[2] -= host::Number("roller", "foot", -.2);
    return World(p.m, q, at);
}
// What a line runs over: a wood pole, or a steel tower that is up
struct Mast { uint32_t id = 0; bool firm = false, steel = false; V knot{}; };      // knot: where a line is tied to its foot, at the height of one's chest
static bool Steel(const pull::Job& j) {                            // it is for the towers
    for (const rope::Hold& h : j.guide.holds) if (h.id && towers::Of(h.id)) return true;
    return !j.poles.empty() && towers::Of(j.poles[0]);
}
static void See() {
    world = {};
    double at[3];
    for (const towers::Tower& t : towers::All()) if (const uintptr_t m = towers::Arm(t.id)) {
        Point q = host::At("tower_arm", "roller");
        q.at[1] -= host::Number("roller", "foot", -.2);
        if (World(m, q, at)) world.poles.push_back({ t.id, Of(at), true });
    }
    for (const poles::Pole& p : poles::All()) if (Roller(p, at)) world.poles.push_back({ p.id, Of(at), wires::Ready(p.id) });
    for (const reels::Trailer& t : reels::Trailers()) if (t.metres >= 0) world.reels.push_back({ t.id, Of(t.mouth), t.metres });
    for (trucks::Truck& t : trucks::All()) {
        t.line = false;
        if (t.rig->crane && World(t.m, host::At(t.figures, "line_sheave"), at)) world.winches.push_back({ t.id, Of(at), t.draw, t.boom.Bears() });
    }
}
static trucks::Truck* TruckOf(uint32_t id) { for (trucks::Truck& t : trucks::All()) if (id && t.id == id) return &t; return nullptr; }
static void Drop(bool used) {                                      // out of the hands
    if (Line* l = Get(mine)) l->job.LetGo();
    mine = 0; without = 0;
    if (used) { goods::UseUp(); work::Changed(); }
}
static V Knot(const poles::Pole& p) {                              // where a line is tied to its foot, at the height of one's chest
    const double up = std::max(0., p.look.deep) + 1.2;
    return { p.at[0] + p.up[0] * up + p.front[0] * .18, p.at[1] + p.up[1] * up + p.front[1] * .18, p.at[2] + p.up[2] * up + p.front[2] * .18 };
}

void Tick() {
    if (ticks % 30 == 0) for (const goods::Kind k : { goods::GUIDE_END, goods::WIRE_END }) for (const goods::Lying& r : goods::All(k)) goods::Take(r.rock);      // what one held is only ever in one's hands
    if (ticks % 60 == 0) for (const goods::Lying& r : goods::All(goods::GUIDE_OUT)) {      // its line is wound up again, or cut off at the winch
        const bool tied = std::any_of(all.begin(), all.end(), [&](const Line& l) { return l.job.stage == pull::LAY && l.job.guide.reel && !l.job.winch && rope::Flat(l.job.guide.End(), Of(r.at)) < 6; });
        if (tied) continue;
        const double low[3] = { r.at[0], r.at[1] - .27, r.at[2] };
        goods::Take(r.rock);
        goods::Put({ goods::GUIDE, 0 }, low, r.yaw);
        break;
    }
    if (all.empty()) { for (trucks::Truck& t : trucks::All()) t.line = false; return; }
    See();
    if (mine) {
        goods::Thing t;
        without = goods::Swapping() || (goods::Held(&t) && t.kind == (heavy ? goods::WIRE_END : goods::GUIDE_END)) ? 0 : without + 1;
        if (without > 5) Drop(false);
    }
    for (size_t i = 0; i < all.size(); i++) {
        Line& l = all[i];
        pull::Job& j = l.job;
        trucks::Truck* t = TruckOf(j.winch);
        if (t) t->line = true;
        const uint32_t reel = j.reel;
        const char* told = j.Tick(world, 1 / 60.);
        if (j.paid != l.before) { reels::Use(j.paid > 0 || l.before > 0 ? (j.reel ? j.reel : reel) : 0, j.paid - l.before); l.before = j.paid; }
        const V at = j.stage == pull::LAY ? (j.guide.holds.empty() ? j.guide.End() : j.guide.holds[0].at) : j.run.at[0];
        if (told) { SayNear(&at.x, told, 400); ml->Log(MOD, "line %u: %s", j.id, told); }
        if (t && (machine::Driven(site) == t->m || bucket::Works(*t))) Card("Winch", j.says, nullptr, nullptr, !t->boom.Bears() ? "The truck has to stand on its legs before it draws" : j.hint.empty() ? nullptr : j.hint.c_str());
        const bool held = mine == j.id;
        if (j.stage == pull::LAY && (held || j.winch ? ticks % 2 == 0 : ticks % 20 == i % 20 || l.guide.empty())) l.guide = j.guide.Shape(wires::High);
        if (j.out && (held ? ticks % 2 == 0 : ticks % 20 == i % 20 || l.wire.empty())) l.wire = j.wire.Shape(wires::High);
        if (!j.out) l.wire.clear();
    }
}

// ---- by hand
static const pull::Pole* PoleHere(double d = REACH) {              // whose crossarm is at hand
    const pull::Pole* best = nullptr;
    for (const pull::Pole& p : world.poles) if (const double f = work::Far(&p.roller.x); f < d) { d = f; best = &p; }
    return best;
}
static Mast Foot() {                                               // the one whose foot one stands at. id 0: none
    Mast f;
    if (const poles::Pole* p = poles::Near(me[0], me[2], FOOT)) f = { p->id, p->state.firm, false, Knot(*p) };
    else for (const towers::Tower& t : towers::All()) if (std::hypot(t.foot[0] - me[0], t.foot[2] - me[2]) < FOOT + 1.2) {
        const double c = std::cos(t.yaw), s = std::sin(t.yaw);     // round one of its legs
        f = { t.id, towers::Arm(t.id) != 0, true, { t.foot[0] + 1.12 * (c + s), t.foot[1] + 1.2, t.foot[2] + 1.12 * (c - s) } };
    }
    return f;
}
static Mast FootHere() { const Mast f = Foot(); return f.firm && !bucket::Aboard() ? f : Mast{}; }
static const char* Up() { return bucket::Near() && !bucket::Aboard() ? "Climb into the bucket" : nullptr; }
static bool Reel(const goods::Thing& t, HandHeld* h) {             // the guide line's reel in the arms
    const Mast p = FootHere();
    if (t.kind == goods::GUIDE) {
        const Mast near_ = Foot();
        Card("Guide line, 500 m", p.id ? p.steel ? "This is the first tower of the new line" : "This is the first pole of the new line" : near_.id && !near_.firm ? near_.steel ? "This tower is not whole yet" : "This pole does not stand firm yet" : "Go up to the first pole of the new line", p.id ? p.steel ? "Tie it to this tower" : "Tie it to this pole" : nullptr, nullptr, "Then walk it past the others and put the reel down at the last one");
        if (!p.id || !h->work_pressed) return true;
        Line l;
        l.job.id = next++;
        l.job.Begin(p.id, p.knot);
        all.push_back(std::move(l));
        goods::Swap({ goods::GUIDE_OUT, 0 });
        work::Changed();
        return true;
    }
    Line* l = nullptr;
    double d = 6;
    for (Line& k : all) if (k.job.stage == pull::LAY && k.job.guide.reel && !k.job.winch) if (const double f = rope::Flat(k.job.guide.End(), Of(me)); f < d) { d = f; l = &k; }
    if (!l) { if (!goods::Swapping()) goods::Swap({ goods::GUIDE, 0 }); return true; }
    const bool more = l->job.Carry(me[0], me[2]);
    Card("Guide line", more ? Says("%d of %d m laid", l->job.guide.Len(), pull::GUIDE) : "That is all of it", nullptr, nullptr, p.id && l->job.guide.Len() > 8 ? "Go on to the last pole. Put the reel down there" : "Walk past the poles and put the reel down at the last one");
    if (ticks % 2 == 0) l->guide = l->job.guide.Shape(wires::High);
    return true;
}
bool Held(const goods::Thing& t, HandHeld* h) {
    if (t.kind == goods::GUIDE || t.kind == goods::GUIDE_OUT) return Reel(t, h);
    if (t.kind != goods::GUIDE_END && t.kind != goods::WIRE_END) return false;
    Line* l = Get(mine);
    if (!l) return false;
    pull::Job& j = l->job;
    const char* title = heavy ? Steel(j) ? "High-voltage wire" : "Power wire" : "Guide line";
    if (j.stage != pull::LAY || !j.Held()) { Drop(true); return true; }
    const pull::Grip g = j.Hold(heavy, wires::Hands(heavy ? j.wire : j.guide));
    if (g == pull::SLIPPED) { Drop(true); ml->Toast("It is tight: it slipped out of your hands"); return true; }
    if (g == pull::TIGHT) { Card(title, "It is tight", nullptr, nullptr, "Give it slack from the other side first"); return true; }
    const pull::Pole* pole = PoleHere();
    const auto does = [&](const char* no, const char* yes) { if (no) ml->Toast(no); else { Drop(true); if (yes) ml->Toast(yes); } };
    if (heavy) {
        const uint32_t first = j.First();
        if (!first) { Card(title, "Pull it to the first pole", nullptr, Up(), "The guide line has to lie in its rollers before the wire can be coupled to it"); return true; }
        if (pole && pole->id == first) {
            Card(title, work::Share() > 0 ? Says("Coupling it, %.0f%%", work::Share() * 100) : "Beside the guide line", "Hold to couple it to the guide line");
            if (work::Takes(0x60000 + pole->id, 3, h->work_held != 0)) does(j.Couple(*pole), "The wire is coupled to the guide line");
            return true;
        }
        Card(title, Says("%d m off the reel", j.wire.Len()), nullptr, Up(), pole ? "It goes to the pole where the guide line begins" : bucket::Aboard() ? PoleHere(4.5) ? "The roller is out of reach yet. Bring the bucket closer" : "Take it up to the guide line's first roller" : "Take it to the first pole and up in the bucket");
        return true;
    }
    if (pole && !j.guide.Of(rope::ROLLER, pole->id)) {
        if (Steel(j) != (towers::Of(pole->id) != nullptr)) { Card(title, "One line goes over poles or over towers, not over both"); return true; }
        if (!pole->ready) { Card(title, "This pole has to stand firm and have its three insulators first"); return true; }
        if (mains::Live(pole->id)) { Card(title, Steel(j) ? "The line on this tower is live" : "The line on this pole is live", nullptr, nullptr, Steel(j) ? "Switch the off-map power source off first" : "Switch the supply off first"); return true; }
        Card(title, work::Share() > 0 ? Says("Hanging the roller, %.0f%%", work::Share() * 100) : "A roller fits on this crossarm", "Hold to lay it in a roller");
        if (work::Takes(0x70000 + pole->id, 1.5, h->work_held != 0)) does(j.Lay(*pole), nullptr);
        return true;
    }
    if (!bucket::Aboard()) for (const pull::Winch& w : world.winches) {
        const trucks::Truck* t2 = TruckOf(w.id);
        if (!t2 || (std::hypot(t2->at[0] - me[0], t2->at[2] - me[2]) > 5.5 && rope::Flat(w.tip, Of(me)) > 3.5)) continue;
        const bool taken = std::any_of(all.begin(), all.end(), [&](const Line& k) { return k.job.winch == w.id; });
        const char* no = taken ? "There is a line on its winch already" : j.guide.holds.back().kind != rope::HAND ? "Bring the other end of it: this is not past the last roller" : j.Rollers() < 2 ? "Lay it in the rollers of two poles or more before it goes to the winch" : nullptr;
        Card(title, no ? no : "The truck's winch is free", no ? nullptr : "Lead it over the sheave to the winch", Up(), no ? nullptr : "The boom's end should be up beyond the last pole, in line with the poles");
        if (no || !h->work_pressed) return true;
        does(j.Hook(w), "The line is on the winch");
        return true;
    }
    const rope::Hold* hand = j.guide.Of(rope::HAND, 0);
    Card(title, Says("%d m of it behind you", hand ? hand->s : 0), nullptr, Up(), bucket::Aboard() ? PoleHere(4.5) ? "The crossarm is out of reach yet. Bring the bucket closer" : "Bring the bucket up to a crossarm" : "Take it up in the bucket, or its far end to a truck with a winch");
    return true;
}
static bool Grab(Line& l, bool wire, int metre) {
    const V hand = wires::Hands(wire ? l.job.wire : l.job.guide);
    if (const char* no = l.job.Grab(wire, metre, hand)) { ml->Toast(no); return false; }
    if (!goods::TakeUp({ wire ? goods::WIRE_END : goods::GUIDE_END, 0 })) { l.job.LetGo(); return false; }
    mine = l.job.id; heavy = wire; without = -30;
    work::Changed();
    return true;
}
static void Finished(size_t i) {
    double m = 0;
    int n = 0;
    for (const pull::Strung& s : all[i].job.Spans()) if (!wires::Between(s.a, s.b)) { wires::Add(s.a, s.b, s.metres); m += s.metres; n++; }
    ml->Log(MOD, "line %u is up: %d spans, %.0f m", all[i].job.id, n, m);
    all.erase(all.begin() + (ptrdiff_t)i);
    ml->Toast(Says("The line is up: %.0f m of it", m).c_str());
}
bool Empty(bool pressed, bool other, bool held) {
    const V at = Of(me);
    const bool on_foot = !bucket::Aboard();
    for (size_t i = 0; i < all.size(); i++) {
        Line& l = all[i];
        pull::Job& j = l.job;
        for (size_t k = 0; k < j.poles.size(); k++) {              // it runs over this pole
            const pull::Pole* p = world.PoleOf(j.poles[k]);
            if (!p || work::Far(&p->roller.x) > REACH + (work::Share() > 0 ? .4 : 0)) continue;
            const std::string going = Says("%.0f%%", work::Share() * 100);
            if (j.stage == pull::DRAW) {
                if (j.run.stuck != (int)k) continue;
                Card("The coupling", work::Share() > 0 ? going : "It jumped out of the roller", "Hold to set it right");
                if (work::Takes(0x80000 + p->id, 2.5, held)) { const char* no = j.SetRight(k); ml->Toast(no ? no : "It sits in the roller again"); }
                return true;
            }
            if (j.clamped[k]) { Card("The wire", "It is clamped here", nullptr, nullptr, "On to the next pole"); return true; }
            if (std::any_of(j.poles.begin(), j.poles.end(), mains::Live)) { Card("The wire", "The line it is clamped to is live", nullptr, nullptr, Steel(j) ? "Switch the off-map power source off first" : "Switch the supply off first"); return true; }
            const bool right = j.sag >= pull::SAG_LOW && j.sag <= pull::SAG_HIGH;
            Card("The wire", !right ? j.sag > pull::SAG_HIGH ? "It hangs too low" : "It is too tight" : work::Share() > 0 ? going : "Its sag is right", right ? "Hold to clamp the three wires" : nullptr, nullptr, right ? nullptr : "The winch has to set the sag before it is clamped");
            if (!right || !work::Takes(0x90000 + p->id, 3, held)) return true;
            bool done = false;
            if (const char* no = j.Clamp(k, &done)) ml->Toast(no);
            if (done) Finished(i);
            return true;
        }
        if (j.stage != pull::LAY) {
            const Mast p = on_foot ? FootHere() : Mast{};
            if (!p.id || (p.id != j.poles.front() && p.id != j.poles.back())) continue;
            Card("The wire", j.stage == pull::DRAW ? "It is being drawn through" : "It is through, and is clamped on every pole now", nullptr, "Wind all of it back on its reel");
            if (other) { reels::Use(j.reel, -j.paid); all.erase(all.begin() + (ptrdiff_t)i); work::Changed(); ml->Toast("The wire is wound back on its reel"); }
            return true;
        }
        if (j.out && !j.coupled && l.wire.size() && rope::Flat(l.wire[0], at) < 1.8 && std::fabs(l.wire[0].y - at.y) < 1.7) {
            Card("Power wire", "Its end lies here", "Pick it up", Up());
            if (pressed) Grab(l, true, 0);
            return true;
        }
        if (const int k = j.guide.Near(at, 1.7, l.guide); k > 0 && !(j.winch && k > j.guide.Len() - 8)) {
            const bool up = on_foot && !bucket::Near();
            Card("Guide line", j.guide.reel && !j.winch ? "It runs to its reel" : "It lies here", "Pick it up", up ? "Wind all of it up again" : Up());
            if (pressed) Grab(l, false, k);
            else if (other && up) { all.erase(all.begin() + (ptrdiff_t)i); work::Changed(); ml->Toast("The guide line is on its reel again"); }
            return true;
        }
    }
    double here[3] = { me[0], me[1], me[2] };
    if (const reels::Trailer* t = on_foot ? reels::Near(here, 2) : nullptr; t && t->metres >= 20) {
        Line* to = nullptr;
        double d = 1e9;
        for (Line& l : all) if (l.job.stage == pull::LAY && !l.job.out && !l.job.guide.holds.empty()) if (const double f = rope::Flat(l.job.guide.holds[0].at, at); f < d) { d = f; to = &l; }
        const bool taken = std::any_of(all.begin(), all.end(), [&](const Line& l) { return l.job.out && l.job.reel == t->id; });
        const std::string has = Says("%.0f m of %s on its reel", t->metres, t->high ? "high-voltage wire" : "wire");
        if (!to || taken) { Card("Wire trailer", has, nullptr, nullptr, taken ? "Its wire is out already" : "First a guide line is laid over the poles. The wire is drawn in with that"); return true; }
        if (Steel(to->job) != t->high) { Card("Wire trailer", has, nullptr, nullptr, t->high ? "That is for steel towers. The guide line here goes over poles" : "That is for wood poles. The guide line here goes over towers"); return true; }
        Card("Wire trailer", has, "Pull the end of the wire off", nullptr, "Bring it up to the guide line's first roller");
        if (!pressed) return true;
        const V hand = wires::Hands(to->job.guide);
        if (const char* no = to->job.PullOff({ t->id, Of(t->mouth), t->metres }, hand)) { ml->Toast(no); return true; }
        if (!goods::TakeUp({ goods::WIRE_END, 0 })) { to->job.LetGo(); return true; }
        mine = to->job.id; heavy = true; without = -30;
        work::Changed();
        return true;
    }
    return false;
}

// ---- drawn
static void Over(uint32_t id) {                                    // the roller on a crossarm
    if (const uintptr_t arm = towers::Arm(id)) {
        Point r = host::At("tower_arm", "roller");
        r.at[1] -= host::Number("roller", "foot", -.2);
        double up[3];
        machine::Part a;
        if (!World(arm, r, up, &a) || std::hypot(up[0] - me[0], up[2] - me[2]) > 200) return;
        Pose t{};
        for (int k = 0; k < 3; k++) { t.x[k] = a.forward[k]; t.y[k] = a.up[k]; t.z[k] = -a.left[k]; t.at[k] = up[k]; }
        t.at[3] = t.at[2];
        game::Draw(site, roller, t);
        return;
    }
    const poles::Pole* p = poles::Of(id);
    machine::Part b;
    double at[3];
    if (!p || !Roller(*p, at) || !machine::Body(p->m, "thing", &b) || std::hypot(at[0] - me[0], at[2] - me[2]) > 200) return;
    Pose q{};
    for (int k = 0; k < 3; k++) { q.x[k] = -b.left[k]; q.y[k] = b.forward[k]; q.z[k] = b.up[k]; q.at[k] = at[k]; }
    q.at[3] = q.at[2];
    game::Draw(site, roller, q);
}
void Draw() {
    for (const Line& l : all) {
        const pull::Job& j = l.job;
        const wires::Sort thick = Steel(j) ? wires::HEAVY : wires::WIRE;
        if (j.stage == pull::LAY) for (const rope::Hold& h : j.guide.holds) if (h.kind == rope::ROLLER) Over(h.id);
        if (j.stage != pull::LAY) for (size_t i = 0; i < j.poles.size(); i++) if (j.stage != pull::SAG || !j.clamped[i]) Over(j.poles[i]);
        if (const trucks::Truck* t = TruckOf(j.winch)) {           // from the sheave down the boom to the drum
            double p[3][3];
            if (World(t->m, host::At(t->figures, "line_sheave"), p[0]) && World(t->m, host::At(t->figures, "line_roller"), p[1]) && World(t->m, host::At(t->figures, "line_drum"), p[2])) for (int i = 0; i < 2; i++) {
                const V a = Of(p[i]), b = Of(p[i + 1]);
                wires::Strand(wires::GUIDE, { a, b });
            }
        }
        if (j.stage == pull::LAY && l.guide.size() > 1) wires::Strand(wires::GUIDE, l.guide);
        if (j.stage == pull::LAY) if (const rope::Hold* h = const_cast<rope::Line&>(j.guide).Of(rope::HAND, 0)) wires::ToHands(wires::GUIDE, h->at);
        if (j.out && l.wire.size() > 1) {
            std::vector<V> v = l.wire;
            if (const reels::Trailer* t = reels::Of(j.reel)) {     // up to the rollers it leaves the trailer by
                const V q = Of(t->mouth);
                const double up = q.y - v.back().y;
                const int n = (int)std::min<size_t>(v.size() - 1, (size_t)std::max(1., up * 1.3 + 1.2));
                v.back() = q;
                for (int i = 1; i < n; i++) { V& b = v[v.size() - 1 - (size_t)i]; const double k = 1 - (double)i / n; b.y = std::max(b.y, b.y + up * k * k); }
                if (double top[3]; World(t->m, host::At("wire_trailer", "reel_top"), top)) wires::Strand(thick, { q, Of(top) });
            }
            wires::Strand(thick, v);
            if (const rope::Hold* h = const_cast<rope::Line&>(j.wire).Of(rope::HAND, 0)) wires::ToHands(thick, h->at);
        }
        if (j.stage == pull::LAY) continue;
        const rope::Through& r = j.run;
        double from = 0;
        for (size_t i = 0; i < r.len.size(); i++) {                // ahead of the coupling the guide line, behind it the three wires
            const double L = r.len[i], till = j.stage == pull::SAG ? (i + 1 < r.len.size() ? L : 0) : std::clamp(r.front - from, 0., L);
            const auto P = [&](double m) { V v = r.Point(from + m); v.y = std::max(v.y, wires::High(v.x, v.z) + rope::LIES); return v; };
            const int n = std::max(2, (int)(L / 2.5));
            std::vector<V> g;
            if (till < L) { for (int k = 0; k <= n; k++) g.push_back(P(till + (L - till) * k / n)); wires::Strand(wires::GUIDE, g); }
            V a[3], b[3];
            if (till > 0 && i + 1 < j.poles.size() && wires::Pins(j.poles[i], a) && wires::Pins(j.poles[i + 1], b)) {
                const bool flip = wires::Flipped(j.poles[i], j.poles[i + 1]);
                for (int s = 0; s < 3; s++) {
                    const V &wa = a[s], &wb = b[flip ? 2 - s : s];
                    g.clear();
                    for (int k = 0; k <= n; k++) {
                        const double m = till * k / n, u = m / L, near_ = till < L ? std::clamp((till - m) / 5, .03, 1.) : 1;
                        V v = P(m);
                        v.x += near_ * ((wa.x - r.at[i].x) * (1 - u) + (wb.x - r.at[i + 1].x) * u);
                        v.y += near_ * ((wa.y - r.at[i].y) * (1 - u) + (wb.y - r.at[i + 1].y) * u);
                        v.z += near_ * ((wa.z - r.at[i].z) * (1 - u) + (wb.z - r.at[i + 1].z) * u);
                        g.push_back(v);
                    }
                    wires::Strand(thick, g);
                }
                if (till < L) {
                    const V q = P(till), q2 = P(std::min(L, till + .4));
                    game::Draw(site, board, Upright(q.x, q.y, q.z, std::atan2(q2.x - q.x, q2.z - q.z)));
                }
            }
            from += L;
        }
    }
}
}
