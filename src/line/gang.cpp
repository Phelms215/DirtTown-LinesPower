#include "gang.h"
#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>

namespace gang {
using boom::Wish;
using reach::AUGER; using reach::BUCKET; using reach::HOOK;
constexpr double PI = 3.14159265358979, CHAIN = .62, WEIGHT = 2400, ARM = 2.8, PINS = 1.8;      // m from hook to eye; N, half of what our lightest load weighs; m one reaches with the drill at a bolt, and at an insulator: as the player
constexpr double SLACK = 1150;                                      // N: no more than the chain itself. trucks.cpp opens the hook up to 1200
constexpr double BUTT = 9.2, HOLDS = .7;                           // m from a pole's foot to the eye it hangs by; m its foot clears the ground
static std::string Says(const char* f, ...) { char s[256]; va_list a; va_start(a, f); vsnprintf(s, sizeof s, f, a); va_end(a); return s; }
static double Flat(const V& a, const V& b) { return std::hypot(a.x - b.x, a.z - b.z); }
static double Far(const V& a, const V& b) { return std::hypot(a.x - b.x, a.y - b.y, a.z - b.z); }
static V Front(const Arm& a, double out) { return { std::sin(a.yaw) * out, 0, std::cos(a.yaw) * out }; }
static V operator+(const V& a, const V& b) { return { a.x + b.x, a.y + b.y, a.z + b.z }; }
static bool In(const std::vector<uint32_t>& v, uint32_t id) { return std::find(v.begin(), v.end(), id) != v.end(); }
V Truck::In(const V& w) const {
    const V d{ w.x - at.x, w.y - at.y, w.z - at.z }; const auto on = [&](const V& a) { return d.x * a.x + d.y * a.y + d.z * a.z; };
    return { on(left), on(up), on(ahead) };
}
V Spot(const Arm& a, const V& truck) {                             // before the crossarm, on the truck's side of it, unless a transformer hangs there
    const V mid = a.pin[1]; const double s = std::sin(a.yaw), c = std::cos(a.yaw);
    double side = (truck.x - a.foot.x) * s + (truck.z - a.foot.z) * c >= 0 ? 1 : -1; if (a.has) side = -1;
    return { a.foot.x + s * 1.05 * side, mid.y - 1.25, a.foot.z + c * 1.05 * side };
}

// ---- what all of them do
void Gang::Step(double dt, Site& s) {
    if (over) return;
    if (!s.Look(&t) || !t.rig) { End("The truck is gone"); return; }
    clock += dt; paid = true;
    if (t.theirs) { rests = 1.5; moving = false; }
    if ((rests -= dt) > 0) { paid = false; return; }               // whoever holds the levers has them
    Work(dt, s);
}
void Gang::Give(Site& s, Wish w, bool fills) {                     // slow beside somebody
    V p;
    const double k = (s.Point(t.rig->crane ? HOOK : BUCKET, &p) && s.Near(p, 3.2)) || (t.rig->turn && s.Point(BUCKET, &p) && s.Near(p, 1.2)) ? .4 : 1;
    w.slew *= k; w.lower *= k; w.upper *= k; w.reach *= k; w.turn *= k;
    s.Pull(w, fills);
}
bool Gang::Reaches(const Aim& a) const { reach::Want w; w.what = a.what; w.at = t.In(a.at); w.least = a.least; w.hoist = a.hoist; w.turn = a.turn; reach::Pose p; return reach::Find(*t.rig, w, reach::Now(t.read), &p); }
void Gang::Solve(Site&, const Aim& a) {
    reach::Want w; w.what = a.what; w.at = t.In(a.at + fix); w.least = a.least; w.hoist = a.hoist; w.turn = a.turn;
    can = reach::Find(*t.rig, w, reach::Now(t.read), &to);
}
Gang::Done Gang::Move(Site& s, const Aim& a, bool rough) {
    if (!moving || a.what != aim.what || Far(a.at, aim.at) > .04) { if (!moving || Far(a.at, aim.at) > .6) fix = {}; moving = true; aim = a; tries = 0; stuck = 0; Solve(s, a); }
    if (!can) { moving = false; why = "the boom does not get there from where the truck stands"; return NO; }
    Wish w;
    const bool there = reach::Steer(*t.rig, t.read, to, a.what == AUGER, &w);
    const reach::Pose now = reach::Now(t.read);                    // it leans on something: then it does not move any more
    if (std::fabs(now.slew - was.slew) + std::fabs(now.lower - was.lower) + std::fabs(now.upper - was.upper) + std::fabs(now.turn - was.turn) * .2 + std::fabs(now.out - was.out) * 10 + std::fabs(now.hoist - was.hoist) * 10 > .4) { was = now; stuck = 0; }
    else if (!there && (stuck += 1 / 60.) > 12) { stuck = 0; moving = false; why = "something is in the way of the boom"; return NO; }
    if (!there || !t.still) { Give(s, there ? Wish{} : w); stood = 0; return BUSY; }
    if ((stood += 1 / 60.) < .5) return BUSY;
    stood = 0;
    V at;
    if (!s.Point(a.what, &at)) return BUSY;
    const V off{ a.at.x - at.x, a.at.y - at.y, a.at.z - at.z };    // the truck leans a little, its legs give: so it looks where it came out
    if (std::hypot(off.x, off.y, off.z) < (rough ? .2 : .08) || tries >= 5) { if (std::hypot(off.x, off.y, off.z) < .35) { moving = false; return DONE; } why = "the boom does not get there"; moving = false; return NO; }
    tries++; fix = fix + off; fix = { std::clamp(fix.x, -1., 1.), std::clamp(fix.y, -1., 1.), std::clamp(fix.z, -1., 1.) }; Solve(s, a);
    return BUSY;
}
Gang::Done Gang::Legs(Site& s) {
    if (t.bears) { part = 0; return DONE; }
    if (clock > 25) { why = "the legs do not find firm ground here"; return NO; }
    Wish w; w.legs = 1; Give(s, w);
    return BUSY;
}
Gang::Done Gang::Home(Site& s) {
    if (!home) { home = true; pressed = 0; stuck = 0; stood = 0; }
    Wish w;
    if (!t.stowed) {
        if (double n; t.rig->crane && s.Hung(&n)) { home = false; why = "something still hangs on the hook"; return NO; }
        if ((stood -= 1 / 60.) <= 0) { if (pressed++ >= 4) { home = false; why = "the boom does not get home: something is in its way"; return NO; } stood = 45; w.stow = true; }      // once more when it gave up
        else if (t.still && (stuck += 1 / 60.) > 8) { stuck = 0; stood = 0; } else if (!t.still) stuck = 0;
        Give(s, w); return BUSY;
    }
    bool up = true; for (const double l : t.read.leg) up &= l < .03;
    if (up) { home = false; return DONE; }
    w.legs = -1; Give(s, w);
    return BUSY;
}
Gang::Done Gang::Park(Site& s, const V& round, double toward, const std::function<std::vector<Aim>(const V&)>& aims) {
    const auto reaches = [&] { const auto all = aims(t.at); return !all.empty() && std::all_of(all.begin(), all.end(), [&](const Aim& a) { return Reaches(a); }); };
    if (!parking) {
        if (reaches() && std::fabs(t.read.speed) < .3) return DONE;      // it stands well already
        parking = true; asked = false; place = 0; places.clear(); why.clear();
        const double far_ = t.rig->limit > 0 ? 11.5 : t.rig->crane ? 8 : 6.5, from = std::atan2(t.at.x - round.x, t.at.z - round.z);
        for (const double r : { far_, far_ + 2 }) for (int i = 0; i < 12; i++) { const double a = (std::isfinite(toward) ? toward : from) + (i % 2 ? 1 : -1) * ((i + 1) / 2) * PI / 6; if (!std::isfinite(toward) || i < 5) places.push_back({ round.x + std::sin(a) * r, 0, round.z + std::cos(a) * r }); }
        const double most = t.rig->limit > 0 ? 16.5 : t.rig->crane ? 12 : 8.8;
        std::erase_if(places, [&](const V& p) { if (!std::isfinite(s.Ground(p.x, p.z))) return true; for (const Aim& a : aims(p)) if (const double d = Flat(a.at, p); d < 4.3 || d > most) return true; return false; });
    }
    if (!asked) {
        if (place >= places.size() || place > 7) { parking = false; if (why.empty()) why = "there is no place where the truck gets to all of it"; return NO; }
        if (!t.stowed || t.bears || t.read.leg[0] > .03) { const Done h = Home(s); if (h == NO) parking = false; return h == NO ? NO : BUSY; }
        asked = s.Go(places[place].x, places[place].z, 2.2);
        place++;
        return BUSY;
    }
    std::string no;
    switch (s.Going(&no)) {
        case GOES: case WAITS: return BUSY;
        case FAILED: asked = false; why = no; return BUSY;
        default: break;
    }
    if (std::fabs(t.read.speed) > .05) return BUSY;
    if (reaches() && t.read.off < 6) { parking = false; return DONE; }
    asked = false; why = t.read.off < 6 ? "" : "the ground is too steep for the truck there";
    return BUSY;
}
Gang::Done Gang::Hands(Site& s, const V& at, double seconds) {
    const double dx = t.at.x - at.x, dz = t.at.z - at.z, d = std::max(.1, std::hypot(dx, dz)), x = at.x + dz / d * .75, z = at.z - dx / d * .75;      // beside it, not between it and the truck
    s.Stand({ x, 0, z }, std::atan2(at.x - x, at.z - z), false);
    s.Pull({}, false);
    return clock < 2 + seconds / pace ? BUSY : DONE;
}
double Gang::Arm(Site& s, const V& at) const {                     // one leans over the rim, as the player does
    V f; if (!s.Point(BUCKET, &f)) return 99;
    return std::hypot(std::max(0., Flat(f, at) - .35), f.y + 1.25 - at.y);
}
Gang::Done Gang::Aloft(Site& s, const V& at, double seconds) {
    V f; if (!s.Point(BUCKET, &f)) return NO;
    s.Stand(f, std::atan2(at.x - f.x, at.z - f.z), true);
    s.Pull({}, false);
    return clock < seconds / pace ? BUSY : DONE;
}
Gang::Done Gang::Hook(Site& s, uint32_t load, const V& eye) {
    double n;
    if (s.Hung(&n) == load) { part = 0; s.Leave(); return DONE; }
    if (part == 0) {
        const Done d = Move(s, { HOOK, eye + V{ 0, CHAIN, 0 } }, true);
        if (d == DONE) { part = 1; clock = 0; }
        return d == NO ? NO : BUSY;
    }
    if (eye.y - s.Ground(eye.x, eye.z) < 2.4) { if (Hands(s, eye, 3) == BUSY) return BUSY; }
    else if (!reach::Has(*t.rig, BUCKET) || Arm(s, eye) > 2.6) { s.Pull({}, false); paid = false; return BUSY; }      // up there only somebody in a bucket gets at it
    else if (Aloft(s, eye, 3) == BUSY) return BUSY;
    const bool on = s.Chain(load); s.Leave();
    part = 0; if (on) return DONE;
    clock = 0;
    if (++tries > 3) { tries = 0; why = "the chain does not get round it"; return NO; }
    return BUSY;
}
Gang::Done Gang::Open(Site& s) {
    double n = 0;
    if (!s.Hung(&n)) { Wish w; w.hoist = -1; if (part != 7) { part = 7; clock = 0; } if (clock < 1.2 && t.read.hoist > .1) { Give(s, w); return BUSY; } part = 0; return DONE; }
    if (n < SLACK && clock > 1) { if (s.Unchain()) return BUSY; }
    if (clock > 14) { why = "the chain does not come off: it is tight"; return NO; }
    Wish w; w.hoist = n < SLACK ? 0 : .5; Give(s, w);
    return BUSY;
}

// ---- poles
enum { PICK, PARK, LEGS, LIFT, OUT, OVER, DRILL, RAISE, BACK, FETCH, CARRY_UP, CARRY, LOWER, FILL, OPEN, HOME, B_PARK, B_LEGS, B_HOOK, B_UP, B_OVER, B_DOWN, B_OPEN, B_CUT };
static const Load* ForHole(const std::vector<Load>& all, const Hole& h) { const Load* best = nullptr; double d = FAR_POLE; for (const Load& l : all) if (l.sort == POLE && l.ready) if (const double f = Flat(l.eye, h.at); f < d) { d = f; best = &l; } return best; }
bool Sets(Site& s, std::string* no) {
    Truck t; if (!s.Look(&t)) return false;
    bool any = false, bundle = false; const auto loads = s.Loads();
    for (const Hole& h : s.Holes()) if (!h.firm && Flat(h.at, t.at) < ROUND) { any = true; if (!h.pole && ForHole(loads, h)) return true; if (!h.pole) for (const Load& l : loads) bundle |= l.sort == BUNDLE && l.ready && Flat(l.at, h.at) < FAR_POLE; }
    if (bundle && s.Cutters()) return true;
    *no = bundle ? "a bundle of poles lies there, but no wire cutters for its straps. Lay some beside the truck" : any ? "no pole lies ready within 20 m of a planned one. Bring poles there" : "there is no planned pole near here";
    return false;
}
// A bundle near a hole that has no pole yet: off its trailer, down beside it, and its straps cut
bool Poles::Packs(Site& s) {
    if (!s.Cutters()) return false;
    for (const Hole& h : s.Holes()) if (!h.firm && !h.pole && !In(skip, h.id) && Flat(h.at, t.at) < ROUND) for (const Load& l : s.Loads()) if (l.sort == BUNDLE && l.ready && !In(skip, l.id) && Flat(l.at, h.at) < FAR_POLE) { pack = l; return true; }
    return false;
}
static V Beside(const Load& l, const V& truck) {                   // 3.2 m to its side: to the truck's, if that leaves room before it
    const double x = std::cos(l.yaw) * 3.2, z = -std::sin(l.yaw) * 3.2, way = (truck.x - l.at.x) * x + (truck.z - l.at.z) * z > 0 ? 1 : -1; const V by{ l.at.x + x * way, 0, l.at.z + z * way };
    return Flat(by, truck) > 5.6 ? by : V{ l.at.x - x * way, 0, l.at.z - z * way };
}
void Poles::Bundle(Site& s) {
    double n = 0; const uint32_t hung = s.Hung(&n); const auto fails = [&](const std::string& text) { s.Say(text); s.Leave(); skip.push_back(pack.id); To(PICK); };
    V by = Beside(pack, t.at); by.y = s.Ground(by.x, by.z); if (!std::isfinite(by.y)) by.y = pack.at.y;
    const V high{ by.x, std::max(by.y + 1.6, pack.eye.y + .9) + CHAIN, by.z };
    switch (step) {
    case B_PARK: {
        doing = "drives to the bundle of poles"; const Done d = Park(s, pack.at, std::nan(""), [&](const V& at) { std::vector<Aim> v{ { HOOK, pack.eye + V{ 0, CHAIN, 0 } } }; if (!pack.low) { const V b = Beside(pack, at); v.push_back({ HOOK, { b.x, high.y, b.z } }); } return v; });
        if (d == NO) fails("I do not get at the bundle of poles: " + why); else if (d == DONE) To(pack.low ? B_CUT : B_LEGS); return;
    }
    case B_LEGS: { doing = "sets the legs"; const Done d = Legs(s); if (d == NO) fails("I cannot work there: " + why); else if (d == DONE) To(B_HOOK); return; }
    case B_HOOK: { doing = "hooks up the bundle of poles"; const Done d = Hook(s, pack.id, pack.eye); if (d == NO) fails("I cannot hook up the bundle: " + why); else if (d == DONE) To(B_UP); return; }
    case B_UP: case B_OVER: {
        doing = "lifts the bundle off"; if (hung != pack.id) { fails("The bundle came off the hook"); return; }
        const Done d = Move(s, { HOOK, step == B_UP ? V{ pack.eye.x, high.y, pack.eye.z } : high }, true); if (d == NO) End("The bundle does not get down from there: " + why + ". It hangs on the hook"); else if (d == DONE) To(step == B_UP ? B_OVER : B_DOWN); return;
    }
    case B_DOWN: { doing = "sets the bundle down"; if (hung != pack.id) { To(B_CUT); return; } if (n < 3000 && clock > 1) { To(B_OPEN); return; } Wish w; w.hoist = .6; Give(s, w); if (clock > 40) End("The bundle does not get down to the ground. It hangs on the hook"); return; }
    case B_OPEN: { doing = "takes the chain off"; const Done d = Open(s); if (d == NO) End("The bundle is down. " + why); else if (d == DONE) { for (const Load& l : s.Loads()) if (l.id == pack.id) pack = l; To(B_CUT); } return; }
    default: {
        doing = "cuts the straps of the bundle"; if (Hands(s, pack.at, 3) == BUSY) return; s.Leave();
        if (s.Cut(pack.id)) To(PICK); else fails("The straps do not come off there"); return;
    }
    }
}
void Poles::Pass(Site& s, const std::string& text) { s.Say(text); s.Leave(); skip.push_back(hole.id); To(PICK); }
void Poles::Work(double dt, Site& s) {
    double n = 0; if (step >= B_PARK) { Bundle(s); return; }
    const V above = hole.at + V{ off_x, BUTT + CHAIN + HOLDS, off_z };      // the hook, when the pole's foot is over the hole
    const Stand p = pole ? s.Pole(pole) : Stand{};
    if (step > FETCH && step < OPEN && (!p.there || (step < FILL && s.Hung(&n) != pole))) { pole = 0; off_x = off_z = 0; s.Say("The pole came off the hook"); To(PICK); return; }
    if (step >= CARRY && step <= FILL && Flat(p.foot, hole.at) < 1.6 && p.up.y > .96 && !p.firm) {      // a hand on it: its foot over the hole, its crossarm as it is planned
        double left = std::remainder(hole.yaw - p.yaw, 2 * PI); const double yaw = p.yaw + std::clamp(left, -1.2, 1.2);
        const double lean = p.up.y > .5 ? 5.2 / p.up.y : 0; s.Guide(pole, { hole.at.x + p.up.x * lean, 0, hole.at.z + p.up.z * lean }, yaw);
    }
    switch (step) {
    case PICK: {
        const auto loads = s.Loads(); const uint32_t hung = s.Hung(&n); double d = ROUND; hole = {}; pole = 0;
        for (const Hole& h : s.Holes()) if (!h.firm && (!h.pole || h.pole == hung) && !In(skip, h.id) && Flat(h.at, t.at) < d) if (const Load* l = hung ? nullptr : ForHole(loads, h); hung || l) { d = Flat(h.at, t.at); hole = h; pole = hung ? hung : l->id; }
        off_x = off_z = 0; bad = false;
        if (!hole.id && !hung && Packs(s)) { To(B_PARK); return; }
        if (!hole.id) { std::string no; Sets(s, &no); if (hung) { End("A load hangs on the hook, and there is no planned hole for it here"); return; } why = set ? "" : no; To(HOME); return; }
        if (hung) { if (!p.there && !s.Pole(hung).there) { End("Something hangs on the hook already. Take it off first"); return; } const Stand in = s.Pole(hung); To(!t.bears ? LEGS : in.in && in.deep >= 1.5 && in.up.y > .96 && Flat(in.foot, hole.at) < .5 ? FILL : CARRY_UP); return; }
        To(PARK); return;
    }
    case PARK: {
        doing = "drives to the next planned pole"; V eye{}; for (const Load& l : s.Loads()) if (l.id == pole) eye = l.eye;
        const Done d = Park(s, hole.at, std::nan(""), [&](const V&) { return std::vector<Aim>{ { AUGER, hole.at + V{ 0, .3, 0 } }, { HOOK, eye + V{ 0, CHAIN, 0 } }, { HOOK, above } }; });
        if (d == NO) Pass(s, "I cannot set the pole there: " + why); else if (d == DONE) To(LEGS);
        return;
    }
    case LEGS: { doing = "sets the legs"; const Done d = Legs(s); if (d == NO) Pass(s, "I cannot work there: " + why); else if (d == DONE) To(s.Hung(&n) ? PICK : hole.deep >= 1.7 ? FETCH : LIFT); return; }
    case LIFT: {                                                   // beside the truck and high enough for the auger to swing out
        doing = "swings the auger out"; if (t.auger) { To(OVER); return; }
        reach::Want w; w.what = AUGER; w.at = t.In(hole.at + V{ 0, .3, 0 }); reach::Pose goes;
        if (!reach::Find(*t.rig, w, reach::Now(t.read), &goes)) { Pass(s, "The auger does not get to that hole from here"); return; }
        goes.lower = std::max(goes.lower, boom::Least(t.rig->swings, goes.slew, goes.out) + 4); goes.hoist = 0;
        Wish g; if (reach::Steer(*t.rig, t.read, goes, false, &g) && t.still) To(OUT); else Give(s, g);
        if (clock > 120) Pass(s, "Something is in the way of the boom there");
        return;
    }
    case OUT: { Wish w; w.auger = !t.auger && std::fmod(clock, 4) < 1.5 / 60; Give(s, w); if (t.auger && std::fabs(t.read.hangs) < 1.5) To(OVER); else if (clock > 30) Pass(s, "The auger does not swing out"); return; }
    case OVER: { doing = "brings the auger over the hole"; const Done d = Move(s, { AUGER, hole.at + V{ 0, .3, 0 } }); if (d == NO) { bad = true; s.Say("The auger does not get over that hole: " + why); To(RAISE); } else if (d == DONE) { best = -9; since = 0; To(DRILL); } return; }
    case DRILL: {
        V tip; Wish w; if (!s.Point(AUGER, &tip)) return;
        const double deep = hole.at.y - tip.y; doing = Says("drills the hole, %.1f of 1.8 m", std::clamp(deep, 0., 1.8));
        w.spin = !t.spins && std::fmod(clock, 2) < 1.5 / 60;
        if (t.spins) w.feed = 1;
        if (t.read.feed > 2.72) w.lower = -.3;
        if (deep > best + .03) { best = deep; since = 0; } else since += dt;
        if (deep >= HOLE) { hole.deep = deep; To(RAISE); } else if (since > 16) { bad = true; s.Say(Says("The auger does not get deeper than %.1f m here", std::max(0., best))); To(RAISE); }
        Give(s, w); return;
    }
    case RAISE: { doing = "brings the auger up"; Wish w; if (t.spins) w.spin = std::fmod(clock, 2) < 1.5 / 60; if (t.read.feed > .06) w.feed = -1; else if (t.read.digging) w.lower = .5; else if (clock > 4) { To(BACK); return; } Give(s, w); return; }
    case BACK: {
        Wish w; if (!t.auger) { if (bad) { skip.push_back(hole.id); To(PICK); } else To(FETCH); return; }
        if (t.read.lower < boom::Least(t.rig->swings, t.read.slew, reach::Now(t.read).out) + 2) w.lower = 1; else if (t.still) w.auger = std::fmod(clock, 15) < 1.5 / 60;
        Give(s, w); if (clock > 60) Pass(s, "The auger does not go back on the boom"); return;
    }
    case FETCH: {
        doing = "hooks up the pole"; const auto loads = s.Loads(); const auto l = std::find_if(loads.begin(), loads.end(), [&](const Load& o) { return o.id == pole; });
        if (l == loads.end()) { s.Say("The pole is gone"); To(PICK); return; }
        const Done d = Hook(s, pole, l->eye); if (d == NO) Pass(s, "I cannot hook up that pole: " + why); else if (d == DONE) To(CARRY_UP);
        return;
    }
    case CARRY_UP: {                                               // straight up first: it turns upright over its foot
        doing = "lifts the pole"; if (!hole.id) { To(PICK); return; }
        if (!(best = clock < .05 ? 0 : best)) { V h; if (!s.Point(HOOK, &h)) return; aim_ = { h.x, std::max(above.y, h.y), h.z }; best = 1; }
        const Done d = Move(s, { HOOK, aim_ }, true);
        if (d == NO) { aim_ = { above.x + (aim_.x - above.x) * .6, above.y, above.z + (aim_.z - above.z) * .6 }; if (++lifts > 5) { lifts = 0; End("The pole does not come up from here: " + why); } }
        else if (d == DONE) { lifts = 0; To(CARRY); }
        return;
    }
    case CARRY: {
        doing = "brings the pole over its hole"; if (V h; s.Point(HOOK, &h) && p.up.y > .96) { off_x += std::clamp(h.x - p.foot.x, -.5, .5) * dt * .5 - off_x * dt * .5; off_z += std::clamp(h.z - p.foot.z, -.5, .5) * dt * .5 - off_z * dt * .5; }
        const Done d = Move(s, { HOOK, above }, true);      // it hangs by an eye at its side, so its foot is a little off the hook
        if (d == NO) { End("The pole does not get over its hole from here: " + why + ". It hangs on the hook"); return; }
        if (d == DONE && Flat(p.foot, hole.at) < .3) To(LOWER);
        else if (clock > 150) End("The pole swings too much to get it into the hole. It hangs on the hook");
        return;
    }
    case LOWER: {
        doing = "lets the pole down into its hole"; s.Hung(&n); Wish w; const double deep = hole.at.y - p.foot.y;
        if (deep > 0 && !p.in && Flat(p.foot, hole.at) > .6) { To(CARRY); return; }
        if ((deep >= 1.5 && n < WEIGHT * .5) || deep >= 1.8) { if (std::fabs(std::remainder(hole.yaw - p.yaw, 2 * PI)) < .15 || clock > 40) { since = 0; To(FILL); } return; }
        if (t.read.under && deep < 1.5) { if ((since += dt) > 5) { End(Says("The pole only goes %.1f m into the ground. Dig the hole out, it hangs on the hook", std::max(0., deep))); return; } }
        w.hoist = deep > -.2 && deep < .3 ? .4 : .8; Give(s, w); if (clock > 90) End("The pole does not go down into its hole. It hangs on the hook"); return;
    }
    case FILL: {
        doing = "fills in round the pole"; if (p.firm) { set++; best = 0; To(OPEN); return; }
        Give(s, {}, true); if (clock > 80) { paid = false; if (since <= 0) { since = 1; s.Say("There is not enough dirt round the hole. Bring some more, I hold the pole"); } doing = "holds the pole, and waits for dirt"; }
        return;
    }
    case OPEN: { doing = "takes the chain off"; const Done d = Open(s); if (d == NO) End("The pole stands. " + why); else if (d == DONE) { pole = 0; To(PICK); } return; }
    default: {
        doing = "packs up"; const Done d = Home(s); if (d == BUSY) return;
        End(set ? Says("%d %s set. That is all that lies ready", set, set == 1 ? "pole is" : "poles are") : "No pole was set: " + (why.empty() ? std::string("there is nothing to do") : why)); return;
    }
    }
}

// ---- insulators and transformers
enum { G_PICK, G_PARK, G_STOCK, G_LEGS, G_UP, G_PIN, G_FETCH, G_LIFT, G_FRONT, G_IN, G_TURN, G_BOLT, G_OFF, G_LEAD, G_HOME };
static const Load* APot(const std::vector<Load>& all, const Arm& a) { const Load* best = nullptr; double d = FAR_POLE; for (const Load& l : all) if (l.sort == POT && l.ready) if (const double f = Flat(l.eye, a.foot); f < d) { d = f; best = &l; } return best; }
static bool Open_(const Arm& a) { return a.pins && (a.state[0] < 2 || a.state[1] < 2 || a.state[2] < 2); }
static int Empty(const Arm& a) { return (a.state[0] == 0) + (a.state[1] == 0) + (a.state[2] == 0); }
static std::string Want(const boom::Rig& r, Site& s, const V& at, const std::vector<uint32_t>& skip, Arm* out, uint32_t* pot) {      // the nearest thing to do, or why there is none
    std::string no = "no planned pole near here stands without its gear"; double best = ROUND; bool found = false; const auto loads = s.Loads(); const int have = s.Insulators(false); const bool drill = s.Drill(false);
    for (const Arm& a : s.Arms()) {
        if (In(skip, a.pole) || Flat(a.foot, at) >= best) continue;
        const bool pins = Open_(a), pot_ = a.pot && !a.has; if (!pins && !pot_) continue;
        const Load* l = pot_ && r.crane && r.turn ? APot(loads, a) : nullptr;
        if (!drill) { if (!found) no = "there is no drill at hand. Hang one on the bucket, or lay it beside the truck"; continue; }
        const bool can = pins && (have > 0 || !Empty(a));
        if (!can && !l) { if (!found) no = pins ? "there are no insulators at hand. Put a box of them beside the truck" : !(r.crane && r.turn) ? "a transformer needs the bucket and crane truck, or a crane truck that works with you" : "no transformer lies ready within 20 m of its pole"; continue; }
        best = Flat(a.foot, at); found = true; *out = a; if (!can) out->pins = false; *pot = l ? l->id : 0;
    }
    return found ? "" : no;
}
bool Hangs(const boom::Rig& r, Site& s, std::string* no) { Truck t; if (!reach::Has(r, BUCKET) || !s.Look(&t)) return false; Arm a; uint32_t p; *no = Want(r, s, t.at, {}, &a, &p); return no->empty(); }
void Gear::Pass(Site& s, const std::string& text) { s.Say(text); s.Leave(); skip.push_back(arm.pole); double n; if (t.rig->crane && s.Hung(&n)) { End("A transformer hangs on the hook. Work with me to set it down"); return; } To(G_PICK); }
void Gear::Now(Site& s) { const bool pins_ = arm.pins; for (const gang::Arm& a : s.Arms()) if (a.pole == arm.pole) arm = a; arm.pins &= pins_; }
void Gear::Work(double, Site& s) {
    double n = 0; if (step > G_PICK && step < G_HOME) Now(s);
    const V eye = arm.eye + V{ 0, CHAIN, 0 };
    const auto potOff = [&](const V& e) { V h; for (const Load& l : s.Loads()) if (l.id == pot && s.Point(HOOK, &h) && Far(h, l.eye) < 2) return V{ e.x + std::clamp(h.x - l.eye.x, -.3, .3), e.y + h.y - l.eye.y, e.z + std::clamp(h.z - l.eye.z, -.3, .3) }; return e + V{ 0, CHAIN, 0 }; };
    switch (step) {
    case G_PICK: {
        if (t.rig->crane && s.Hung(&n)) { End("Something hangs on the hook already. Take it off first"); return; }
        why = Want(*t.rig, s, t.at, skip, &arm, &pot); To(why.empty() ? G_PARK : G_HOME); return;
    }
    case G_PARK: {
        doing = "drives to the next pole"; V from{}; for (const Load& l : s.Loads()) if (l.id == pot) from = l.eye;
        const Done d = Park(s, arm.foot, pot ? arm.yaw : std::nan(""), [&](const V& at) { std::vector<Aim> v; if (Open_(arm)) v.push_back({ BUCKET, Spot(arm, at) }); if (pot) { v.push_back({ HOOK, from + V{ 0, CHAIN, 0 } }); v.push_back({ HOOK, eye, 0, .05 }); v.push_back({ HOOK, eye + Front(arm, 1.4), 0, .05 }); } return v; });
        if (d == NO) Pass(s, "I cannot get at that pole: " + why); else if (d == DONE) To(s.Drill(true) && (!Open_(arm) || s.Insulators(true) >= Empty(arm)) ? G_LEGS : G_STOCK);
        return;
    }
    case G_STOCK: {
        doing = "hangs the tools on the bucket"; if (!t.stowed || t.bears) { const Done d = Home(s); if (d == NO) Pass(s, "I cannot get at my tools: " + why); if (d != DONE) return; clock = 0; }
        V at; if (!s.Point(BUCKET, &at) || Hands(s, t.at + V{ t.left.x * 2.6 - t.ahead.x * 2, 0, t.left.z * 2.6 - t.ahead.z * 2 }, 4) == BUSY) return;
        s.Leave(); if (!s.Stock(&why)) { End("I cannot go up: " + why); return; } To(G_LEGS); return;
    }
    case G_LEGS: { doing = "sets the legs"; const Done d = Legs(s); if (d == NO) Pass(s, "I cannot work there: " + why); else if (d == DONE) To(Open_(arm) ? G_UP : pot ? G_FETCH : G_PICK); return; }
    case G_UP: { doing = "goes up to the crossarm"; const Done d = Move(s, { BUCKET, Spot(arm, t.at) }); if (d == NO) Pass(s, "The bucket does not get to that crossarm: " + why); else if (d == DONE) To(G_PIN); else { V f; if (s.Point(BUCKET, &f)) s.Stand(f, std::atan2(arm.foot.x - f.x, arm.foot.z - f.z), true); } return; }
    case G_PIN: {
        int i = 0; while (i < 3 && arm.state[i] == 2) i++;
        if (i == 3) { s.Leave(); pins++; To(pot ? G_FETCH : G_PICK); return; }
        if (!s.Drill(true)) { Pass(s, "The drill is gone"); return; }
        if (Arm(s, arm.pin[i]) > PINS) { Pass(s, "That insulator is out of reach from the bucket"); return; }
        doing = Says("puts on the insulators, %d of 3", i + 1);
        if (arm.state[i] == 0) { if (Aloft(s, arm.pin[i], 1.2) == BUSY) return; if (!s.TakeInsulator()) { Pass(s, "There are no insulators left in the bag"); return; } s.Pin(arm.pole, i, 1); }
        else { if (Aloft(s, arm.pin[i], 1.4) == BUSY) return; s.Pin(arm.pole, i, 2); }
        To(G_PIN); return;
    }
    case G_FETCH: {
        doing = "hooks up the transformer"; V e{}; bool there = false; for (const Load& l : s.Loads()) if (l.id == pot) { e = l.eye; there = true; }
        if (!there) { s.Say("The transformer is gone"); To(G_PICK); return; }
        const Done d = Hook(s, pot, e); if (d == NO) Pass(s, "I cannot hook up that transformer: " + why); else if (d == DONE) { up_ = {}; To(G_LIFT); }
        return;
    }
    case G_LIFT: {
        doing = "lifts the transformer"; if (s.Hung(&n) != pot) { s.Say("The transformer came off the hook"); To(G_PICK); return; }
        if (up_.y == 0) { V h; if (!s.Point(HOOK, &h)) return; up_ = { h.x, std::max(eye.y, h.y), h.z }; }
        const Done d = Move(s, { HOOK, up_ }, true); if (d == DONE) { To(G_FRONT); return; }
        if (d == NO) { const V f = eye + Front(arm, 1.4); if (Flat(up_, f) < .3) { End("The transformer does not get up there from here: " + why + ". It hangs on the hook"); return; } up_ = { up_.x + (f.x - up_.x) * .5, up_.y, up_.z + (f.z - up_.z) * .5 }; }
        return;
    }
    case G_FRONT: { doing = "brings the transformer to the pole"; if (s.Hung(&n) != pot) { To(G_PICK); return; } const Done d = Move(s, { HOOK, eye + Front(arm, 1.4), 0, .05 }, true); if (d == NO) End("The transformer does not get to the pole from here: " + why + ". It hangs on the hook"); else if (d == DONE) To(G_IN); return; }
    case G_IN: {
        doing = "sets the transformer to its bracket"; if (s.Hung(&n) != pot) { To(G_PICK); return; }
        s.Guide(pot, arm.eye, arm.yaw);
        if (clock < .05 || Far(up_, arm.eye) > 2) up_ = potOff(arm.eye);
        const Done d = Move(s, { HOOK, up_, 0, .05 }); if (d == NO) { End("The transformer does not get to its bracket: " + why + ". It hangs on the hook"); return; }
        if (d == DONE) { if (s.Fits(pot, arm.pole)) To(G_TURN); else if (clock > 90) End("The transformer does not come to sit before its bracket. It hangs on the hook"); else up_ = potOff(arm.eye); }
        return;
    }
    case G_TURN: {                                                 // the bucket to where one gets at the bolts
        s.Guide(pot, arm.eye, arm.yaw); reach::Pose p = reach::Now(t.read); const V b0 = t.In(arm.bolt[0]), b1 = t.In(arm.bolt[1]); double best = 99, turn = p.turn;
        for (double a = 0; a <= 180; a += 10) { p.turn = a; const V f = reach::Where(*t.rig, p, BUCKET); const double d = std::max(std::hypot(f.x - b0.x, f.y + 1.25 - b0.y, f.z - b0.z), std::hypot(f.x - b1.x, f.y + 1.25 - b1.y, f.z - b1.z)) + std::fabs(a - t.read.turn) * .0005; if (d < best) { best = d; turn = a; } }
        if (clock < .05) { turn_ = turn; down_ = 0; }
        if (std::fabs(turn_ - t.read.turn) < 1.5 || clock > 15) { To(G_BOLT); return; }
        Wish w; w.turn = std::clamp((turn_ - t.read.turn) / 20, -1., 1.); Give(s, w); return;
    }
    case G_BOLT: {
        const int i = arm.tight[0] && arm.has == pot ? 1 : 0; s.Guide(pot, arm.eye, arm.yaw);
        if (arm.has == pot && arm.tight[0] && arm.tight[1]) { s.Leave(); pots++; To(G_OFF); return; }
        doing = Says("bolts the transformer on, bolt %d of 2", i + 1);
        if (!s.Drill(true)) { End("The drill is gone. The transformer hangs on the hook"); return; }
        if (Arm(s, arm.bolt[i]) > ARM && i && down_ < .55) {      // the first one holds it: the chain may go slack, and the boom comes down a little
            const Done d = Move(s, { HOOK, { arm.eye.x, arm.eye.y + CHAIN - down_ - .2, arm.eye.z }, 0, .05 }, true); clock = 0; if (d != BUSY) down_ += d == DONE ? .2 : 9;
            return;
        }
        if (Arm(s, arm.bolt[i]) > ARM) { End("The bolts are out of reach from this bucket. Bolt the transformer on yourself: I hold it on the hook"); return; }
        if (arm.has != pot && !s.Fits(pot, arm.pole)) { s.Pull({}, false); if (clock > 20) { up_ = {}; To(G_IN); } return; }
        if (Aloft(s, arm.bolt[i], 1.8) == BUSY) return;
        if (!s.Bolt(pot, arm.pole, i)) { End("The bolt does not go in. The transformer hangs on the hook"); return; }
        To(G_BOLT); return;
    }
    case G_OFF: { doing = "takes the chain off"; const Done d = Open(s); if (d == NO) End("The transformer is on. " + why); else if (d == DONE) To(G_LEAD); return; }
    case G_LEAD: {
        if (!s.Lead(arm.pole, false) || Arm(s, arm.eye) > ARM) { s.Leave(); pot = 0; To(G_PICK); return; }      // no wire up there yet: that is for later
        doing = "clamps the lead to the wire"; if (Aloft(s, arm.eye, 1.6) == BUSY) return;
        s.Lead(arm.pole, true); s.Leave(); pot = 0; To(G_PICK); return;
    }
    default: {
        doing = "packs up"; s.Leave(); const Done d = Home(s); if (d == BUSY) return;
        if (!pins && !pots) { End("Nothing was hung: " + (why.empty() ? std::string("there is nothing to do") : why)); return; }
        End((pins ? Says("The insulators of %d %s on. ", pins, pins == 1 ? "pole are" : "poles are") : "") + (pots ? Says("%d %s on. Shut the fuse when the wire is up", pots, pots == 1 ? "transformer is" : "transformers are") : "That is all that lies ready")); return;
    }
    }
}

// ---- along with the player
enum { W_GO, W_LEGS, W_READY, W_MOVE, W_HOOK, W_LIFT, W_FRONT, W_IN, W_HOLD, W_OLD_FRONT, W_OLD, W_AWAY, W_OVER, W_SET, W_OPEN, W_CLEAR, W_LOW, W_HOME };
enum { O_HOOK = 1, O_PICK, O_BRACKET, O_OPEN, O_OLD, O_SET, O_LOW, O_BUCKET, O_UP, O_DOWN, O_PACK };
std::string With::Keep() const { return Says("with %u %.2f %.2f %.2f", pole, goal.x, goal.y, goal.z); }
const gang::Arm* With::At(Site& s, uint32_t id) { arms = s.Arms(); for (const gang::Arm& a : arms) if (a.pole == id) return &a; return nullptr; }
void With::Ready(Site& s, const std::string& text) { s.Leave(); if (!text.empty()) s.Say(text); To(W_READY); }
std::vector<Line> With::Orders(Site& s) {
    std::vector<Line> v; if (over || !s.Look(&t) || !t.rig || step < W_READY || step == W_HOME) return v;
    double n; const uint32_t hung = t.rig->crane ? s.Hung(&n) : 0; const Pointed p = s.Points(); const gang::Arm* a = At(s, p.pole ? p.pole : pole); const auto loads = s.Loads();
    const auto sort = [&](uint32_t id) { for (const Load& l : loads) if (l.id == id) return l.sort; return OTHER; };
    if (t.rig->crane) {
        if (hung && sort(hung) == POT && a && !a->has) v.push_back({ O_BRACKET, "Hold the transformer at its place on the pole" });
        if (!hung && a && a->has) v.push_back({ O_OLD, "Bring the hook to the transformer on the pole" });
        if (!hung && p.load) for (const Load& l : loads) if (l.id == p.load && l.ready) v.push_back({ O_PICK, "Pick up the " + l.title + " I look at" });
        if (hung && p.on && !(a && a->has == hung)) v.push_back({ O_SET, "Set it down where I look" });
        if (hung) v.push_back({ O_OPEN, "Take the chain off" });
        if (p.on && !hung) v.push_back({ O_HOOK, "Bring the hook to where I look" });
    }
    if (reach::Has(*t.rig, BUCKET) && !hung) {
        if (p.on) v.push_back({ O_BUCKET, "Bring the bucket to where I look" });
        v.push_back({ O_LOW, "Bring the bucket down, as low as it goes" });
    }
    v.push_back({ O_UP, "A little higher" }); v.push_back({ O_DOWN, "A little lower" }); v.push_back({ O_PACK, "Pack up, we are done here" });
    return v;
}
void With::Told(int c, Site& s) {
    if (over || !s.Look(&t) || !t.rig || step < W_READY) return;
    double n; const uint32_t hung = t.rig->crane ? s.Hung(&n) : 0; const Pointed p = s.Points(); const auto what = [&] { return t.rig->crane && (hung || !reach::Has(*t.rig, BUCKET) || !up) ? HOOK : BUCKET; };
    const double dx = t.at.x - p.at.x, dz = t.at.z - p.at.z, d = std::max(.1, std::hypot(dx, dz));
    if (p.pole && At(s, p.pole)) pole = p.pole;
    s.Leave();
    switch (c) {
    case O_HOOK: if (!p.on) return; up = false; spot = { p.at.x + (p.pole ? dx / d * .7 : 0), p.at.y + (p.pole ? 0 : .7), p.at.z + (p.pole ? dz / d * .7 : 0) }; To(W_MOVE); return;
    case O_BUCKET: if (!p.on) return; up = true; spot = { p.at.x + dx / d * 1.05, p.at.y - 1.25, p.at.z + dz / d * 1.05 }; spot.y = std::max(spot.y, s.Ground(spot.x, spot.z) + .3); To(W_MOVE); return;
    case O_UP: case O_DOWN: { V at; if (!s.Point(what(), &at)) return; up = what() == BUCKET; spot = at + V{ 0, c == O_UP ? .3 : -.3, 0 }; To(W_MOVE); return; }
    case O_PICK: load = p.load; up = false; To(W_HOOK); return;
    case O_OLD: up = false; To(W_OLD_FRONT); return;
    case O_BRACKET: load = hung; spot = {}; up = false; To(W_LIFT); return;
    case O_SET: if (!p.on) return; load = hung; spot = p.at; spot.y = s.Ground(spot.x, spot.z); To(W_AWAY); return;
    case O_OPEN: To(W_OPEN); return;
    case O_LOW: up = true; low_ = false; pressing_ = 0; To(W_LOW); return;
    case O_PACK: To(W_HOME); return;
    default: return;
    }
}
void With::Work(double, Site& s) {
    double n = 0; const uint32_t hung = t.rig->crane ? s.Hung(&n) : 0; const gang::Arm* a = step > W_READY ? At(s, pole) : nullptr; const V eye = a ? a->eye + V{ 0, CHAIN, 0 } : V{};
    const auto no = [&](const char* what) { Ready(s, std::string(what) + ": " + why); };
    switch (step) {
    case W_GO: {
        doing = "drives to the pole"; const gang::Arm* m = At(s, pole);
        V lies{}; double near_ = 12; if (t.rig->crane && m && !alone_) for (const Load& l : s.Loads()) if (l.sort == POT && l.ready && Flat(l.eye, goal) < near_) { near_ = Flat(l.eye, goal); lies = l.eye; }      // from one place it gets to the new one as well, if there is such a place
        const Done d = Park(s, goal, m ? m->yaw : std::nan(""), [&](const V& at) { std::vector<Aim> v; if (near_ < 12) v.push_back({ HOOK, lies + V{ 0, CHAIN, 0 } }); if (!m) { V g = goal; g.y = s.Ground(g.x, g.z) + 3.5; v.push_back({ t.rig->crane ? HOOK : BUCKET, g }); return v; } if (t.rig->crane) { v.push_back({ HOOK, m->eye + V{ 0, CHAIN, 0 }, 0, .05 }); v.push_back({ HOOK, m->eye + V{ 0, CHAIN, 0 } + Front(*m, 1.4), 0, .05 }); } if (reach::Has(*t.rig, BUCKET)) v.push_back({ BUCKET, Spot(*m, at) }); return v; });
        if (d == NO && near_ < 12) { alone_ = true; return; }
        if (d == NO) { End("I cannot get the truck to that pole: " + why + ". Park it beside the pole yourself and ask me again"); return; }
        if (d == DONE) To(W_LEGS);
        return;
    }
    case W_LEGS: { doing = "sets the legs"; const Done d = Legs(s); if (d == NO) End("I cannot set the truck up there: " + why); else if (d == DONE) { s.Say("The truck stands. Tell me what to do"); To(W_READY); } return; }
    case W_READY: doing = hung ? "holds the load, and waits for you" : "waits for you to say what to do"; s.Pull({}, false); return;
    case W_MOVE: { doing = up ? "brings the bucket" : "brings the hook"; if (clock < .05) turn_ = -999; const Done d = Move(s, { up ? BUCKET : HOOK, spot, 0, .05, up && t.rig->turn && t.read.turn > 1 ? t.read.turn : turn_ }); if (d == NO) no("I do not get there"); else if (d == DONE) Ready(s, ""); return; }
    case W_HOOK: {
        doing = "hooks it up"; V e{}; bool there = false; for (const Load& l : s.Loads()) if (l.id == load) { e = l.eye; there = true; }
        if (!there) { Ready(s, "That is gone"); return; }
        const Done d = Hook(s, load, e); if (d == NO) no("I cannot hook it up"); else if (d == DONE) { V h; s.Point(HOOK, &h); up = false; spot = h + V{ 0, 1.2, 0 }; To(W_MOVE); }
        return;
    }
    case W_LIFT: {                                                 // up first, then to the front of the pole, then in
        doing = "lifts the transformer"; if (!a || a->has || hung != load) { Ready(s, !a ? "That pole does not stand firm" : a->has ? "There is a transformer on that pole already" : "Nothing hangs on the hook"); return; }
        if (spot.y == 0) { V h; if (!s.Point(HOOK, &h)) return; spot = { h.x, std::max(eye.y, h.y), h.z }; }
        const Done d = Move(s, { HOOK, spot }, true); if (d == DONE) { To(W_FRONT); return; }
        if (d == NO) { const V f = eye + Front(*a, 1.4); if (Flat(spot, f) < .3) { no("I do not get it up there"); return; } spot = { spot.x + (f.x - spot.x) * .5, spot.y, spot.z + (f.z - spot.z) * .5 }; }
        return;
    }
    case W_FRONT: { doing = "brings the transformer to the pole"; if (!a) { Ready(s, "That pole does not stand any more"); return; } const Done d = Move(s, { HOOK, eye + Front(*a, 1.4), 0, .05 }, true); if (d == NO) no("I do not get it to the pole"); else if (d == DONE) { spot = eye; To(W_IN); } return; }
    case W_IN: case W_HOLD: {
        if (!a || hung != load) { Ready(s, hung ? "That pole does not stand any more" : "It came off the hook"); return; }
        if (a->has == load && a->tight[0] && a->tight[1]) { s.Say("Both bolts are in. I take the chain off"); To(W_OPEN); return; }
        s.Guide(load, a->eye, a->yaw);
        doing = step == W_HOLD ? "holds the transformer at its place: bolt it on" : "sets the transformer to its bracket";
        if (step == W_HOLD) { s.Pull({}, false); if (!a->has && !s.Fits(load, pole)) { if (clock > 3) { spot = eye; To(W_IN); } } else clock = 0; return; }
        const Done d = Move(s, { HOOK, spot, 0, .05 }); if (d == NO) { no("I do not get it to its bracket"); return; }
        if (d != DONE) return;
        if (s.Fits(load, pole)) { s.Say("It sits at its bracket. Bolt it on"); To(W_HOLD); return; }
        V h; for (const Load& l : s.Loads()) if (l.id == load && s.Point(HOOK, &h)) spot = { a->eye.x + std::clamp(h.x - l.eye.x, -.3, .3), a->eye.y + h.y - l.eye.y, a->eye.z + std::clamp(h.z - l.eye.z, -.3, .3) };
        if (clock > 90) Ready(s, "It does not come to sit right. Turn it by hand, then tell me again");
        return;
    }
    case W_OLD_FRONT: { doing = "brings the hook to the transformer"; if (!a || !a->has) { Ready(s, "There is no transformer on that pole"); return; } load = a->has; const Done d = Move(s, { HOOK, eye + Front(*a, 1.2) + V{ 0, .5, 0 }, 0, .05 }, true); if (d == NO) no("I do not get the hook there"); else if (d == DONE) { spot = {}; To(W_OLD); } return; }
    case W_OLD: {
        if (hung) { s.Say("It is on the hook. Loosen its bolts, I hold it"); Ready(s, ""); return; }
        if (!a || a->has != load) { Ready(s, "It is gone"); return; }
        doing = spot.y == 0 ? "brings the hook to the transformer" : reach::Has(*t.rig, BUCKET) ? "chains the transformer to the hook" : "holds the hook over its eye: chain it on from your bucket";
        const Done d = Hook(s, load, a->eye); if (d == NO) { no("I do not get the hook there"); return; }
        V h; if (d == BUSY && spot.y == 0 && s.Point(HOOK, &h) && Far(h, eye) < .25 && t.still) { spot = h; if (!reach::Has(*t.rig, BUCKET) || Arm(s, a->eye) > 2.6) s.Say("The hook is over its eye. Chain it on from your bucket"); }
        return;
    }
    case W_AWAY: {                                                 // clear of a pole that stands close by, and high enough for the way there
        doing = "swings it round"; V h; if (!s.Point(HOOK, &h)) return; if (hung != load) { Ready(s, "It came off the hook"); return; }
        const gang::Arm* near_ = nullptr; for (const gang::Arm& o : arms) if (Flat(o.foot, h) < 1.3) near_ = &o;
        if (clock < .05) away_ = near_ ? V{ near_->eye.x, h.y, near_->eye.z } + Front(*near_, 1.6) : h;
        const Done d = Move(s, { HOOK, away_, 0, .05 }, true); if (d == NO) no("I do not get it away from the pole"); else if (d == DONE) To(W_OVER);
        return;
    }
    case W_OVER: {                                                 // its lower side a meter and a half over the ground there, or as high as it is already hauled
        doing = "swings it round"; if (hung != load) { Ready(s, "It came off the hook"); return; } V h; if (!s.Point(HOOK, &h)) return; if (clock < .05) { double low = 0; for (const Load& l : s.Loads()) if (l.id == load) low = l.sort == POLE ? 9.2 : 1.8; away_ = { spot.x, std::max(h.y, spot.y + low + 2), spot.z }; }
        const Done d = Move(s, { HOOK, away_, 0, .05 }, true); if (d == NO) { if (away_.y > spot.y + 4.5) { away_.y = std::max(spot.y + 4, away_.y - 2); return; } no("I do not get it there"); } else if (d == DONE) To(W_SET);
        return;
    }
    case W_SET: { doing = "sets it down"; if (hung != load) { Ready(s, ""); return; } if ((n < SLACK || t.read.under || t.read.rests) && clock > 1) { To(W_OPEN); return; } Wish w; w.hoist = .7; Give(s, w); if (clock > 40) Ready(s, "It does not get down to the ground here"); return; }
    case W_OPEN: { doing = "takes the chain off"; const Done d = Open(s); if (d == NO) no("The chain stays on"); else if (d == DONE) To(W_CLEAR); return; }
    case W_CLEAR: {                                                // the hook out of the way
        V h; if (!s.Point(HOOK, &h)) return; if (clock < .05) { away_ = h + V{ 0, .8, 0 }; if (a && Flat(h, a->foot) < 1.3) away_ = away_ + Front(*a, 1.3); }
        const Done d = Move(s, { HOOK, away_, 0, .05 }, true); if (d != BUSY) Ready(s, "The hook is off"); return;
    }
    case W_LOW: {                                                  // beside the player if it gets down there, else home on the truck, where one climbs in over its steps
        doing = "brings the bucket down"; if (clock < .05) { looks_ = 0; low_ = false; }
        if (!low_ && looks_ < 120) {                               // one place a tick: the lowest it gets to round the player
            const V me = s.Player(); const double way = std::atan2(t.at.x - me.x, t.at.z - me.z) + (looks_ % 2 ? 1 : -1) * ((looks_ % 12 + 1) / 2) * PI / 6; away_ = { me.x + std::sin(way) * 1.7, 0, me.z + std::cos(way) * 1.7 }; away_.y = s.Ground(away_.x, away_.z) + .35 + looks_ / 12 * .25; looks_++;
            const V in = t.In(away_); low_ = (std::fabs(in.x) > 2.2 || in.z < -7.6 || in.z > 6.6) && Reaches({ BUCKET, away_ }); return;
        }
        if (low_) { const Done m = Move(s, { BUCKET, away_ }, true); if (m == DONE) Ready(s, "Climb in"); else if (m == NO) { low_ = false; pressing_ = 0; } return; }
        if (t.stowed) { Ready(s, "This is as low as it gets. Climb in over the truck's steps"); return; }
        Wish w; w.stow = (pressing_ -= 1 / 60.) <= 0; if (w.stow) pressing_ = 50; Give(s, w); if (clock > 150) Ready(s, "The boom does not get home: something is in its way"); return;
    }
    default: { doing = "packs up"; if (hung) { Ready(s, "Something still hangs on the hook. Where shall I set it down?"); return; } const Done d = Home(s); if (d == NO) no("I cannot pack up"); else if (d == DONE) End("The truck is packed up"); return; }
    }
}
std::unique_ptr<Gang> Again(const std::string& kept, double pace) {
    if (kept == "poles") return std::make_unique<Poles>(pace);
    if (kept == "gear") return std::make_unique<Gear>(pace);
    if (kept.rfind("with ", 0)) return nullptr;
    const char* at = kept.c_str() + 5; double v[4];
    for (double& x : v) { char* end; x = strtod(at, &end); if (end == at || !std::isfinite(x)) return nullptr; at = end; }
    return v[0] >= 0 && v[0] < 4e9 ? std::make_unique<With>(pace, V{ v[1], v[2], v[3] }, (uint32_t)v[0]) : nullptr;
}
}
