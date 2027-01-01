// Where a boom has to stand so that its hook, its bucket or its auger is at a place, and the levers that bring it there. For the hired worker at the
// levers; what the boom may not do is boom.h's as for everybody. No calls into the game: test/reach.cpp tries it, against the models too.
//
// Places here are in the truck's own frame: + x left, + y up, + z ahead, from the place of its chassis.
#pragma once
#include "boom.h"

namespace reach {
struct V { double x = 0, y = 0, z = 0; };
enum What { HOOK, BUCKET, AUGER };                                 // the lower end of the hook; the middle of the bucket's floor; the tip of the auger that hangs down
struct Pose { double slew = 0, lower = 0, upper = 0, out = 0, turn = 0, hoist = 0, feed = 0; };      // out: m, of all its sliders together
Pose Now(const boom::Read& n);
bool Has(const boom::Rig& r, What w);
V Where(const boom::Rig& r, const Pose& p, What w);
double Axis(const boom::Rig& r);                                   // z of its turntable
// How it has to stand for that. least: m the boom's tip is at least over the truck's place, hoist: m of line that hang out at least. false: it does not get there
struct Want { What what = HOOK; V at{}; double least = 0, hoist = .5, turn = -1; };      // turn: of a bucket that turns, degrees. Below -180: any
bool Find(const boom::Rig& r, const Want& w, const Pose& from, Pose* to);
// The levers for the next moment. it lifts clear first, then turns and goes out, and comes down last. true: it is there
bool Steer(const boom::Rig& r, const boom::Read& n, const Pose& to, bool auger, boom::Wish* w);
}
