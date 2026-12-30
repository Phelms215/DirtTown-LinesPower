// Hands on a load that hangs from a crane: it stops swinging, comes along when one walks, and turns when one turns. No calls into the
// game: test/steady.cpp tries it.
//
// One takes it at the spot nearest to the shoulders. From then on that spot wants to stay where it was in front of the player, and the
// load to be turned to them as it was. A long one, a pole taken by its end, only comes along with that end. Hands pull only so hard, so a heavy one follows slowly, and nobody lifts anything.
#pragma once

namespace steady {
constexpr double ARM = 1.15, LINE = 2.6, TAG = 4.5, LOST = 3;      // m from the shoulders: with the hands, with a rope on it, with a long one on what hangs; m the spot may get away from where it should be
constexpr double LONG = 1.5;                                       // m from its weight to the hands, across: from there on it is a long one
constexpr double PULL = 450, TURN = 260;                           // N and Nm: two hands and one's own weight

struct Load {                                                      // as it is now, in the world
    double at[3] = {}, axis[3][3] = {}, half[3] = {}, kg = 0;      // the middle of its box; left, up, forward, each of length 1; half its size along those
    double mass[3] = {}, speed[3] = {}, spin[3] = {};              // where its weight sits; m/s of that; rad/s
};
struct Hold { bool on = false; double spot[3] = {}, reach[3] = {}, turned = 0; int by = 0; };      // spot: on the box, along its axes; reach: from the player, right of, above and ahead of them
struct Push { double force[3] = {}, spot[3] = {}, turn = 0; };     // N at that place in the world, and Nm about the upright

double Nearest(const Load& l, const double from[3], double spot[3]);      // m to its box, and which spot of it that is
Hold Take(const Load& l, const double from[3], double yaw, double line = LINE);      // off when it is too far
bool Between(const Load& l, const double from[3], const double to[3]);      // it is in the way of a straight chain from its eye to a hook
bool Guide(const Load& l, const double to[3], double along, Push* p);      // over what it is to sit on: eased to that place, its left-hand axis along that heading or against it. No harder than hands
bool Plumb(const Load& l, Push p[2]);                              // a pole on the hook with its foot in the hole: the hole and a hand on it stand it upright, though it hangs by an eye at its side. False: it leans too much for that
bool Pull(Hold* h, const Load& l, const double from[3], double yaw, Push* p);      // each tick. False: it got away
// A bundle of poles over the cradles of a trailer. off: its middle from where it belongs, to the left, up and ahead of the trailer; along: the
// cosine between the two. LIES: it is there. ONTO: close enough to go there by itself. ACROSS: it would be, but has to be turned first. BESIDE:
// not close enough, and not well clear either, so that one that is lifted off does not go back at once
enum Cradle { CLEAR, BESIDE, ACROSS, ONTO, LIES };
Cradle Over(const double off[3], double along);
}
