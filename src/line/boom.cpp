#include "boom.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace boom {
constexpr double HANGS = 1.4;                                      // m the auger may slide out in the air; further only down a hole
constexpr double BITES = .4;                                       // of the feed's own speed, in the ground
constexpr double LOWEST = .85;                                     // m, the same on the low side of a slope
constexpr double REACHED = .76;                                    // m a leg goes out for the driver. The rest is for when a foot sinks
constexpr double HEAD = .15;                                       // m that stay free round the rider's head and shoulders
constexpr double ROOM = 1;                                         // degrees over the least
const std::vector<Rig>& Rigs() {
    static const Rows crane = { { .5, 0, 0 }, { 40, 0, 2 }, { 118, 0, -5 }, { 180, 0, 22 } },
        swings = { { 60, 2, 12 }, { 60, 0, 34 }, { 118, 0, 4 }, { 180, 0, 40 } }, hangs = { { 40, 1.5, 2 }, { 40, 0, 26 }, { 118, 0, -5 }, { 180, 0, 28 } };
    static const std::vector<Rig> all = {
        { "lp_bucket_truck", true, false, false, 1, 3, 16, 11, 15, .65, { { .5, 0, 0 }, { 115, 0, 4 }, { 180, 0, 20 } }, {}, {} },
        { "lp_bucket_crane", false, true, true, 2, 4.4, 9, 6, 0, .5, crane, swings, hangs },
        { "lp_crane_digger", false, false, true, 2, 4.4, 9, 6, 0, .5, crane, swings, hangs },
        { "lp_cherry_picker", false, true, false, 4, 6.6, 5, 4, 0, .35, { { .5, 0, 0 }, { 180, 0, 2 } }, {}, {}, 18.4 },
    };
    return all;
}
double Least(const Rows& rows, double slew, double out) {
    for (const Row& r : rows) if (std::fabs(slew) <= r.turned && out >= r.out) return r.lift;
    return -90;
}
const Rig* RigOf(const char* item) {
    for (const Rig& r : Rigs()) if (!strcmp(r.item, item)) return &r;
    return nullptr;
}

static double Sum(const Read& n) { double s = 0; for (double v : n.reach) s += v; return s; }
static double Toward(double at, double to, double rate) { return std::clamp((to - at) * 1.6 / std::max(rate, .01), -1., 1.); }      // slower near it
static double Near(double ask, double at, double least, double most, double over, double creep = .06) {      // slower near an end, and not beyond it
    if (ask > 0) return ask * std::clamp((most - at) / over + creep, 0., 1.);
    if (ask < 0) return ask * std::clamp((at - least) / over + creep, 0., 1.);
    return 0;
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

// A boom that comes up against something stops. Pushing on would lift the truck off its legs. It backs off a little and does not go that way
// again until the lever has been let go. Gives back what is asked of the drive this tick
double Boom::Blocked(Drive& d, double at, double eased, double wants, double rate, double most, double dt, bool* hits) {
    const double went = d.known ? at - d.at : 0;
    d.at = at; d.known = true;
    d.short_of += d.asked * rate * dt - went;
    d.short_of -= d.short_of * std::min(1., dt / .5);              // a drive that only starts late is forgiven
    if (wants == 0 || wants * d.shut < 0) d.shut = 0;
    if (d.asked == 0) d.short_of = 0;
    else if (std::fabs(d.short_of) > most && d.short_of * d.asked > 0 && d.backs <= 0) {
        d.shut = d.hit = d.asked > 0 ? 1 : -1; d.short_of = 0; d.backs = .5; *hits = true;
    }
    double gives = eased;
    if (d.backs > 0) { d.backs -= dt; d.short_of = 0; gives = -d.hit * .25; }
    else if (d.shut && gives * d.shut > 0) gives = 0;
    return d.asked = gives;
}

Ask Boom::Step(const Rig& r, const Read& n, const Wish& w, double dt) {
    Ask a;
    quiet -= dt;
    if (fresh) {                                                   // the map was opened with the boom out: it goes on as it stands
        fresh = false;
        out = r.crane && n.swing > 5; open = n.claws > 30;
        for (int i = 0; i < LEGS; i++) { was[i] = n.leg[i]; stands[i] = n.leg[i] > .12; }
    }
    const bool stowed = Stowed(r, n), rolls = std::fabs(n.speed) > .3;

    // ---- the legs. Each goes down until it bears. From then on a corner that is high waits for the low ones, so that the truck comes up level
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
        const bool touches = n.gap[i] < .03;
        a.legs[i] = legs * (legs > 0 && touches ? std::clamp(1 - 90 * n.high[i], 0., 1.) : 1);
        if (legs > 0 && n.leg[i] > (touches && n.high[i] < -.01 ? LOWEST : REACHED)) {                      // as far as it goes for the driver. It bears, or the ground is too low there
            stands[i] = true;
            a.legs[i] = 0;
        }
    }
    if (legs > 0 && n.off > 3 && std::all_of(a.legs, a.legs + LEGS, [](double v) { return v < .02; })) Say(a, n.off > 7 ? "The ground is too steep for the legs: the truck leans. Find a flatter place, or take care" : "The legs get it no more level here, but it will do");
    // a foot sinks into soft ground little by little: the leg goes after it with what it has left, so the truck stays as it was set up
    if (legs != 0 || bears < LEGS || rolls) set = false;
    else if (!set) { set = true; for (int i = 0; i < LEGS; i++) stand[i] = n.corner[i]; }
    else for (int i = 0; i < LEGS; i++) if (const double low = stand[i] - n.corner[i]; low > .004) a.legs[i] = std::min(low * 8, .15);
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
        else if (n.chained) Say(a, "There is a chain on the hook. Set the load down and take the chain off first");
        else { stowing = true; Say(a, "Stowing the boom"); }
    }
    if (touched && stowing) stowing = false;
    // how high it has to be there, with the auger as it is just now
    const double sum = Sum(n);
    const auto floor = [&](double slewed, double reached) {
        double v = Least(r.bare, slewed, reached);
        if (out && !homing && n.hangs < 8) v = std::max(v, Least(r.hangs, slewed, reached));
        else if (out || n.swing > .5) v = std::max(v, Least(r.swings, slewed, reached));
        if (r.turn && !r.crane && std::fabs(n.turn) > .6) v = std::max(v, std::fabs(slewed) <= 25 ? 8. : 2.);      // a turned bucket sticks out over the cab
        return v + (v > 0 ? ROOM : 0);
    };
    if (r.crane && w.claws) {
        quiet = 0;
        if (!open && r.turn && std::fabs(n.turn) > 126) Say(a, "Turn the bucket away from the claws first");
        else { open = !open; Say(a, open ? "The claws open" : "The claws close"); }
    }
    if (r.crane && w.auger) {
        quiet = 0;
        const char* const HIGHER = std::fabs(n.slew) < 60 ? "Lift the boom higher first, or turn it out beside the truck" : "Lift the boom higher first";
        if (out && !homing) {
            if (n.digging) Say(a, "Bring the auger out of the ground first");
            else if (n.lower < Least(r.swings, n.slew, sum) + ROOM) Say(a, HIGHER);
            else { homing = true; spins = false; Say(a, "The auger goes back on the boom"); }
        } else if (homing) { homing = false; Say(a, "The auger stays out"); }
        else if (!steady) Say(a, "Set the legs down first");
        else if (n.lower < Least(r.swings, n.slew, sum) + ROOM) Say(a, HIGHER);
        else { out = true; Say(a, "The auger swings out"); }
    }
    if (r.crane && w.spin) {
        quiet = 0;
        if (!out) Say(a, "Swing the auger out first");
        else { spins = !spins; Say(a, spins ? "The auger turns" : "The auger stops"); }
    }
    if (!out) spins = false;

    if (stowing) {                                                 // leaning on something it would creep for ever
        const double now[8] = { n.slew, n.lower, n.upper, n.turn, sum * 20, n.hoist * 20, n.swing, n.feed * 20 };
        double moved = 0;
        for (int i = 0; i < 8; i++) moved = std::max(moved, std::fabs(now[i] - stood[i]));
        waits += dt;
        if (moved > .5) { waits = 0; std::copy(now, now + 8, stood); }
        if (waits > 5) { stowing = false; quiet = 0; Say(a, "Something is in the way: the boom does not get home. Lift it or turn it first"); }
    } else { waits = 0; stood[0] = 1e9; }

    // ---- home, one after the other: what hangs, what is long, then the turn, then down
    if (stowing) {
        s = l = u = o = t = h = f = 0;
        open = false;
        const auto up_to = [&](double least) { if (n.lower >= least) return true; l = 1; return false; };
        if (r.crane && n.hoist > .05) h = -1;
        else if (out && n.feed > .05) f = -1;
        else if (out || n.swing > .5) { spins = false; if (homing || up_to(Least(r.swings, n.slew, sum) + ROOM + 1)) homing = true; }
        else if (sum > .04) { if (up_to(floor(n.slew, 0))) o = -1; }
        else if (r.upper && n.upper > .8 && n.lower > 26) l = -1;                      // it folds up high, and clear of what is about
        else if (r.upper && n.upper > .8) { if (std::fabs(n.slew) < 1.5 || up_to(22.5)) u = Toward(n.upper, 0, r.upper_rate); }
        else if (r.turn && std::fabs(n.turn) > .3) { if (up_to(std::fabs(n.slew) < 26 ? 9 : 3)) t = Toward(n.turn, 0, 30); }
        else if (std::fabs(n.slew) > .4) {
            double need = 0;
            for (double k = 0; k <= std::fabs(n.slew) + 3; k += 1) need = std::max(need, floor(k, 0));
            if (up_to(need + 1)) s = Toward(n.slew, 0, r.slew_rate);
        } else if (std::fabs(n.lower) > .5) l = Toward(n.lower, 0, r.lower_rate);
        else { stowing = false; quiet = 0; Say(a, "All stowed. The legs can come up"); }
    } else if (slow) { s *= .25; l *= .25; u *= .25; o *= .25; h *= .25; f *= .4; t *= .4; }

    // ---- what is not allowed, whoever asks
    if (touched || stowing) {
        if (rolls) { s = l = u = o = t = h = f = 0; Say(a, "Stop the truck first"); }
        else if (!steady && !stowing) { s = l = u = o = t = h = f = 0; Say(a, "Set the legs down first"); }
        else if (n.off > (n.chained ? 7 : 9) && !stowing) {                          // it tips at 14 degrees and more, and sooner the longer the boom is: whoever is up there always gets down
            if (o > 0) { o = 0; Say(a, "The truck leans: the boom must not get longer. Stow it and set the truck on its legs again"); }
            if (l < 0 && sum > .34 * r.reach * r.reaches && (n.off > 10 || r.limit > 0)) { l = 0; Say(a, "The truck leans: make the boom short before you let it down"); }
        }
    }
    if (homing) {
        if (n.feed > .05) f = -1;
        else { homing = out = false; }
    } else if (out && n.feed > HANGS && !n.digging) {              // in the air it comes back by itself
        if (f > 0) Say(a, "Lower the boom: the auger is out as far as it goes in the air");
        f = n.feed > HANGS + .1 ? -1 : std::min(f, 0.);
    } else if (f != 0 && !out) { f = 0; Say(a, "Swing the auger out first"); }
    if (f > 0 && n.digging && n.feed > 2.75) Say(a, "The auger is out all the way. Lower the boom to go deeper");
    if (n.digging) f *= f > 0 ? BITES : .7;                        // it eats its way down
    if (n.digging && (s != 0 || o != 0 || (l > 0 && n.feed > .3))) {
        s = o = 0;
        if (n.feed > .3) l = std::min(l, 0.);
        Say(a, n.feed > .3 ? "The auger is in the ground: bring it up first" : "The auger is in the ground: lift the boom first");
    }
    if (h > 0 && n.rests) { h = 0; Say(a, "The hook is on the ground"); }
    if (h > 0 && n.under) { h = 0; Say(a, "The chain is slack now"); }
    if (f > 0 && out && n.over && n.feed > .02) { f = 0; Say(a, "The auger is over the truck"); }
    if (s != 0 && n.lower < floor(n.slew + (s > 0 ? 6 : -6), sum)) { s = 0; Say(a, out && n.lower >= Least(r.bare, n.slew + (s > 0 ? 6 : -6), sum) ? "The auger would hit the truck. Lift the boom, or put it back" : "Lift the boom clear of the truck first"); }
    if (o < 0 && n.lower < floor(n.slew, sum - .3)) { o = 0; Say(a, "The auger would hit the truck. Lift the boom first"); }
    const double soon = slew == 0 && s == 0 ? n.slew : n.slew + std::copysign(8, slew != 0 ? slew : s);      // where it is by the time it has stopped
    if (const double least = std::max(floor(n.slew, sum), floor(soon, sum)); l < 0 && least > 0 && n.lower < least + .5 + r.lower_rate * .2) { l = 0; if (!stowing) Say(a, "The truck is under the boom"); }
    if (r.upper) {                                                 // the second boom and what hangs on it, over the cab
        if (l > 0 && n.lower > 25 && n.upper < n.lower + 1) { l = 0; Say(a, "Open the upper boom first"); }
        if (u < 0 && n.lower > 26.5 && n.upper < n.lower + 2) { u = 0; Say(a, "Bring the lower boom down first"); }
        if (o > 0 && n.upper < 62) { o = 0; Say(a, "Open the upper boom further first"); }
        if (u < 0 && sum > .04 && n.upper < 64) { u = 0; Say(a, "Make the boom short first"); }
    }
    if (r.turn && t != 0) {
        const double least = r.crane ? -90 : std::fabs(n.slew) < 26 ? 9 : 3;
        if (n.lower < least) { t = 0; Say(a, "Lift the boom a little first"); }
        if (r.crane && open && t > 0 && n.turn > 124) { t = 0; Say(a, "The claws are open: the bucket would hit them"); }
    }
    if (r.limit > 0 && n.away > r.limit) {
        if (o > 0 || l < 0) Say(a, "That is as far out as it may go. Higher up it reaches further");
        o = std::min(o, 0.); l = std::max(l, 0.);
    }

    // ---- nobody is squeezed: what brings the rider nearer to something stops short of it, and the way back stays free
    {
        double* const asks[5] = { &s, &l, &u, &o, &t };
        double* const goes[5] = { &slew, &lower, &upper, &reach, &turn };
        if (n.room > HEAD + .1) for (int& k : no) k = 0;
        else if (n.room < HEAD && n.room < had_room - 5e-4) {
            for (int i = 0; i < 5; i++) if (*goes[i] != 0) { no[i] = *goes[i] > 0 ? 1 : -1; *goes[i] = 0; }
            quiet = 0; stowing = false;
        }
        had_room = n.room;
        for (int i = 0; i < 5; i++) if (no[i] && *asks[i] * no[i] > 0) { *asks[i] = 0; Say(a, "You would bump into something: the boom stops"); }
    }

    // ---- eased, slower near the ends
    const double under = floor(n.slew, sum), low = std::max(-4.8, under > 0 ? under - ROOM / 2 : under);
    s = Near(s, n.slew, -174, 174, 14); l = Near(l, n.lower, low, r.upper ? 84 : r.crane ? 71 : 79, 5, .01);
    u = Near(u, n.upper, 0, 168, 12); o = Near(o, Sum(n), 0, r.reach * r.reaches, .8); h = Near(h, n.hoist, 0, 19.4, .6); f = Near(f, n.feed, 0, 2.8, .25);
    Ease(slew, s, .9, dt); Ease(lower, l, .9, dt); Ease(upper, u, .9, dt); Ease(reach, o, 1, dt); Ease(hoist, h, 1.6, dt); Ease(feed, f, 2.5, dt); Ease(turn, t, 1.5, dt);
    Ease(winch, r.crane ? w.winch : 0, .5, dt);
    bool side = false, high = false;
    a.slew = Blocked(turns, n.slew, slew, s, r.slew_rate, r.slew_rate * .22, dt, &side); a.lower = Blocked(lifts, n.lower, lower, l, r.lower_rate, r.lower_rate * .3, dt, &high);
    const double long_ = Blocked(longer, Sum(n) / r.reaches, reach, o, r.reach_rate, r.reach_rate * .3, dt, &high);
    if (a.slew != slew) slew = 0;
    if (a.lower != lower) lower = 0;
    if (long_ != reach) reach = 0;
    if (side || high) { quiet = 0; stowing = false; }
    const auto held = [](const Drive& d, double wants) { return d.shut * wants > 0; };      // still the same way: it is said again now and then
    if (side || held(turns, s)) Say(a, "The boom is up against something");
    else if (high || held(lifts, l) || held(longer, o)) Say(a, "The boom does not get any further: something is in the way, or it is too heavy");
    a.upper = upper; a.hoist = hoist; a.feed = feed; a.turn = turn; a.winch = winch;
    const double mean = Sum(n) / r.reaches;                        // all of its pieces go out alike
    for (int i = 0; i < r.reaches; i++) a.reach[i] = std::clamp(long_ + (mean - n.reach[i]) * 2, -1., 1.);
    a.level = std::clamp(-n.nod * .12, -1., 1.);
    if (r.crane) {
        a.swing = out && !homing ? std::clamp(n.hangs * .09, -1., 1.) : out ? 0 : n.swing > .1 ? std::clamp(-n.swing * .09, -1., -.05) : 0;
        a.spin = spins ? 1 : 0;
        a.claws = open ? (n.claws < 59 ? 1 : 0) : n.claws > .5 ? -1 : 0;      // round a pole they go on pressing
    }
    still = slew == 0 && lower == 0 && upper == 0 && reach == 0 && turn == 0;
    return a;
}
}
