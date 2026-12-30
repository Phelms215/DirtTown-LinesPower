#include "boom.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace boom {
constexpr double HANGS = 1.4;                                      // m the auger may slide out in the air; further only down a hole
constexpr double CLEAR = 26;                                       // degrees turned from home at which it hangs clear beside the truck
const std::vector<Rig>& Rigs() {
    static const std::vector<Rig> all = {
        { "lp_bucket_truck", true, false, false, 1, 3, 16, 11, 15, .65, { { 0, 30, 5 }, { 120, 180, 14 } } },
        { "lp_bucket_crane", false, true, true, 2, 4.4, 9, 6, 0, .5, { { 0, 34, 6 }, { 130, 180, 10 } } },
        { "lp_crane_digger", false, false, true, 2, 4.4, 9, 6, 0, .5, { { 0, 34, 6 }, { 130, 180, 10 } } },
        { "lp_cherry_picker", false, true, false, 4, 6.6, 5, 4, 0, .35, { { 0, 40, 9 } } },
    };
    return all;
}
const Rig* RigOf(const char* item) {
    for (const Rig& r : Rigs()) if (!strcmp(r.item, item)) return &r;
    return nullptr;
}

static double Sum(const Read& n) { double s = 0; for (double v : n.reach) s += v; return s; }
static double Toward(double at, double to, double rate) { return std::clamp((to - at) * 1.6 / std::max(rate, .01), -1., 1.); }      // slower near it
static double Near(double ask, double at, double least, double most, double over) {      // slower near an end, and not beyond it
    if (ask > 0) return ask * std::clamp((most - at) / over + .06, 0., 1.);
    if (ask < 0) return ask * std::clamp((at - least) / over + .06, 0., 1.);
    return 0;
}
static double Lift(const Rig& r, double slew, bool turning) {      // how high the boom has to be there
    double lift = -90;
    for (const Zone& z : r.zones) if (std::fabs(slew) >= z.from && std::fabs(slew) <= z.to && (turning || z.from > 0 || std::fabs(slew) > 1.5)) lift = std::max(lift, z.lift);
    return lift;
}
double Boom::Ease(double& has, double wants, double up, double dt) {
    const bool more = wants != 0 && has * wants >= 0 && std::fabs(wants) > std::fabs(has);
    has += std::clamp(wants - has, -(more ? up : up * 2.2) * dt, (more ? up : up * 2.2) * dt);
    if (wants == 0 && std::fabs(has) < .01) has = 0;
    return has;
}
void Boom::Say(Ask& a, const char* what) {
    if (quiet > 0) return;
    a.says = what; quiet = 2.5;
}
bool Boom::Stowed(const Rig& r, const Read& n) const {
    return std::fabs(n.slew) < 1.5 && std::fabs(n.lower) < 1.2 && (!r.upper || n.upper < 1.5) && Sum(n) < .08 && (!r.crane || (n.hoist < .15 && n.swing < 2 && n.feed < .06)) && (!r.turn || std::fabs(n.turn) < 2);
}

Ask Boom::Step(const Rig& r, const Read& n, const Wish& w, double dt) {
    Ask a;
    quiet -= dt;
    if (fresh) {                                                   // the map was opened with the boom out: it goes on as it stands
        fresh = false;
        out = r.crane && n.swing > 5; shut = n.claws > 30;
        for (int i = 0; i < LEGS; i++) { was[i] = n.leg[i]; stands[i] = n.leg[i] > .12; }
    }
    const bool stowed = Stowed(r, n), rolls = std::fabs(n.speed) > .3;

    // ---- the legs. Each goes down until it bears, and a corner that is high goes slower, so that the truck comes up level
    double legs = std::clamp(w.legs, -1., 1.);
    if (legs != 0 && rolls) { legs = 0; Say(a, "Stop the truck first"); }
    if (legs < 0 && !stowed) { legs = 0; Say(a, "Stow the boom before you lift the legs"); }
    bears = 0;
    for (int i = 0; i < LEGS; i++) {
        const double went = std::fabs(n.leg[i] - was[i]) / std::max(dt, 1e-4);
        was[i] = n.leg[i];
        if (n.leg[i] < .1) stands[i] = false;
        else if (legs > 0 && went < .04) { if (++still_leg[i] > 20) stands[i] = true; }
        else still_leg[i] = 0;
        bears += stands[i];
        a.legs[i] = legs * (legs > 0 ? std::clamp(1 - 14 * n.high[i], .12, 1.) : 1);
        if (legs > 0 && n.leg[i] > .84) stands[i] = true;          // all the way out. It bears, or the ground is too low there
    }
    const bool steady = bears == LEGS && !rolls;

    // ---- what is wanted
    double s = w.slew, l = w.lower, u = r.upper ? w.upper : 0, o = w.reach, t = r.turn ? w.turn : 0, h = r.crane ? w.hoist : 0, f = r.crane ? w.feed : 0;
    const bool touched = s != 0 || l != 0 || u != 0 || o != 0 || h != 0 || f != 0 || t != 0;
    if (w.fine) { slow = !slow; Say(a, slow ? "Slow and careful" : "Normal speed"); }
    if (w.stow) {
        quiet = 0;
        if (stowing) { stowing = false; Say(a, "Stopped"); }
        else if (stowed) Say(a, "It is all stowed");
        else if (rolls) Say(a, "Stop the truck first");
        else { stowing = true; Say(a, "Stowing the boom"); }
    }
    if (touched && stowing) stowing = false;
    if (r.crane && w.claws) { shut = !shut; quiet = 0; Say(a, shut ? "The claws close" : "The claws open"); }
    if (r.crane && w.auger) {
        quiet = 0;
        if (out && !homing) {
            if (n.digging) Say(a, "Bring the auger out of the ground first");
            else { homing = true; spins = false; Say(a, "The auger goes back on the boom"); }
        } else if (homing) { homing = false; Say(a, "The auger stays out"); }
        else if (!steady) Say(a, "Set the legs down first");
        else if (std::fabs(n.slew) < CLEAR) Say(a, "Turn the boom out beside the truck first");
        else if (n.lower < -2) Say(a, "Lift the boom first");
        else { out = true; Say(a, "The auger swings out"); }
    }
    if (r.crane && w.spin) {
        quiet = 0;
        if (!out) Say(a, "Swing the auger out first");
        else { spins = !spins; Say(a, spins ? "The auger turns" : "The auger stops"); }
    }
    if (!out) spins = false;

    // ---- home, one after the other: what hangs, what is long, then the turn, then down
    if (stowing) {
        s = l = u = o = t = h = f = 0;
        shut = false;
        const double most = std::fabs(Lift(r, 0, true)) + 1.5;
        if (out) { homing = true; spins = false; }
        else if (r.crane && n.hoist > .05) h = -1;
        else if (Sum(n) > .04) o = -1;
        else if (r.upper && n.upper > 1 && std::fabs(n.slew) > 1.5 && n.lower < 30 && n.upper > 25) l = 1;      // it folds up high, and clear of what is about
        else if (r.upper && n.upper > .8) u = Toward(n.upper, 0, r.upper_rate);
        else if (r.turn && std::fabs(n.turn) > 1) t = Toward(n.turn, 0, 30);
        else if (std::fabs(n.slew) > .8) {
            double need = most;
            for (const Zone& z : r.zones) if (std::fabs(n.slew) >= z.from) need = std::max(need, z.lift + 1.5);
            if (n.lower < need) l = 1; else s = Toward(n.slew, 0, r.slew_rate);
        } else if (std::fabs(n.lower) > .5) l = Toward(n.lower, 0, r.lower_rate);
        else { stowing = false; quiet = 0; Say(a, "All stowed. The legs can come up"); }
    } else if (slow) { s *= .25; l *= .25; u *= .25; o *= .25; h *= .25; f *= .4; t *= .4; }

    // ---- what is not allowed, whoever asks
    if (touched || stowing) {
        if (rolls) { s = l = u = o = t = h = f = 0; Say(a, "Stop the truck first"); }
        else if (!steady && !stowing) { s = l = u = o = t = h = f = 0; Say(a, "Set the legs down first"); }
        else if (n.off > 7 && !stowing) { Say(a, "The truck is not level: bring the boom in"); o = std::min(o, 0.); l = std::max(l, 0.); }
    }
    if (homing) {
        if (n.feed > .05) f = -1;
        else { homing = out = false; }
    } else if (out && n.feed > HANGS && !n.digging) {              // in the air it comes back by itself
        if (f > 0) Say(a, "Lower the boom: the auger is out as far as it goes in the air");
        f = n.feed > HANGS + .1 ? -1 : std::min(f, 0.);
    } else if (f != 0 && !out) { f = 0; Say(a, "Swing the auger out first"); }
    if (n.digging && n.feed > .3 && (s != 0 || o != 0 || l > 0)) { s = o = 0; l = std::min(l, 0.); Say(a, "The auger is in the ground: bring it up first"); }
    if ((out || n.swing > 3) && s * n.slew < 0 && std::fabs(n.slew) < CLEAR + 6) { s = 0; Say(a, "Put the auger back on the boom first"); }
    if (s != 0 && n.lower < Lift(r, n.slew + (s > 0 ? 5 : -5), true)) { s = 0; Say(a, "Lift the boom clear of the truck first"); }
    const double soon = slew == 0 && s == 0 ? n.slew : n.slew + std::copysign(8, slew != 0 ? slew : s);      // where it is by the time it has stopped
    if (l < 0 && n.lower < std::max(Lift(r, n.slew, false), Lift(r, soon, false)) + .5 + r.lower_rate * .2) { l = 0; Say(a, "The truck is under the boom"); }

    // ---- eased, slower near the ends
    s = Near(s, n.slew, -174, 174, 14); l = Near(l, n.lower, r.zones[0].from == 0 && std::fabs(n.slew) < 1.5 ? 0 : -8, r.upper ? 84 : 74, 8);
    u = Near(u, n.upper, 0, 168, 12); o = Near(o, Sum(n), 0, r.reach * r.reaches, .8); h = Near(h, n.hoist, 0, 19.4, .6); f = Near(f, n.feed, 0, 2.8, .25);
    Ease(slew, s, .9, dt); Ease(lower, l, .9, dt); Ease(upper, u, .9, dt); Ease(reach, o, 1, dt); Ease(hoist, h, 1.6, dt); Ease(feed, f, 2.5, dt); Ease(turn, t, 1.5, dt);
    Ease(winch, r.crane ? w.winch : 0, .5, dt);
    a.slew = slew; a.lower = lower; a.upper = upper; a.hoist = hoist; a.feed = feed; a.turn = turn; a.winch = winch;
    const double mean = Sum(n) / r.reaches;                        // all of its pieces go out alike
    for (int i = 0; i < r.reaches; i++) a.reach[i] = std::clamp(reach + (mean - n.reach[i]) * 2, -1., 1.);
    a.level = std::clamp(-n.nod * .12, -1., 1.);
    if (r.crane) {
        a.swing = out && !homing ? std::clamp(n.hangs * .09, -1., 1.) : out ? 0 : n.swing > .1 ? std::clamp(-n.swing * .09, -1., -.05) : 0;
        a.spin = spins ? 1 : 0;
        const double to = shut ? 60 : 0;
        a.claws = std::fabs(to - n.claws) > .5 || shut ? (shut ? 1 : -1) : 0;
    }
    still = slew == 0 && lower == 0 && upper == 0 && reach == 0 && turn == 0;
    return a;
}
}
