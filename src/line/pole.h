// When a pole holds. No calls into the game: test/pole.cpp tries it.
//
// A pole is one and the same thing from the yard to the line. It lies, hangs on a hook, leans in its hole, and once the ground is
// closed round a deep enough foot it stands firm. Whoever digs it free, or drives into it hard enough, has it loose again.
#pragma once
#include <functional>
#include <string>
#include <vector>

namespace pole {
constexpr double LONG = 12, THICK = .16;                           // m; its radius at the foot
constexpr double DEEP = 1.5, UPRIGHT = 3, RIGHT_DEPTH = 1.8;       // m in the ground at least; degrees off at most; m that are usual
constexpr double EARTH = .25;                                      // m of dirt over its foot that keep it where it stands while the rest goes in
constexpr double LOOSE = 1.0, KNOCK = 4.5;                         // m in the ground below which a firm one is loose again; m/s that knock it out
constexpr double DRAWS = 12000, LETS = 6000;                       // N that draw a firm one out, its own weight in them; N below which that is over
constexpr double ASKEW = 15;                                       // degrees its crossarm may be off the line before anybody says so

using Ground = std::function<double(double x, double z)>;          // how high it is, NaN where there is none

struct Lie {                                                       // how it is now
    double foot[3], up[3];                                         // its lower end; which way its top is, length 1
    double speed = 0;                                              // m/s, of whichever end moves faster
    double drawn = 0;                                              // N that a crane pulls at it
};
struct Look {
    double off = 90;                                               // degrees from upright
    double deep = 0;                                               // m of it under the ground round the hole
    double open = 1;                                               // the share of the ring round its foot that is not filled in yet
    double fill = 0;                                               // m that are missing there, on average
    double over = 0;                                               // m of dirt that lie over its foot, right beside it
    bool known = false;                                            // the ground there can be read
    bool in = false;                                               // its foot is in a hole
};
Look At(const Lie& l, const Ground& g);

enum How { LIES, HANGS, LEANS, OPEN, SHALLOW, READY };             // on the ground or in the air; in a hole but not upright; not filled in; not deep enough
How Is(const Look& k);
std::string Says(const Look& k, bool firm);                        // for the card

// Its crossarm goes square to the line. The line runs to the nearest other pole, and on to the nearest one on the far side if there is one.
// front: which way the crossarm looks. to: x and z from here to each other pole. off: degrees to turn it, + to the left. False: there is no line yet
struct Other { double x, z; };
bool Askew(const double front[3], const std::vector<Other>& to, double* off);

// One pole's own state. Tick it with what it looks like and it tells what has just come of it.
// The first dirt that goes in round an upright pole grips its foot. From then on it is kept where it is: the ground is a surface over
// squares, and filling the squares beside it would else push it up and out again
enum Turn { SAME, GRIPPED, FIRM, SLIPPED, CAME_LOOSE, DRAWN_OUT };
struct Pole {
    bool firm = false, grip = false, seen = false;
    bool drawn = false;                                            // it is on its way out: the dirt it stands in does not grip it again
    int still = 0, wait = 0, drawing = 0;                          // ticks it has stood right without moving; it is kept for the first dirt to come; a crane has pulled hard
    Turn Tick(const Lie& l, const Look& k);
    bool Grip(const Look& k);                                      // dirt is about to go in. False: it does not stand right for that
    bool Hit(double lost);                                         // something against it lost so much speed at once. True: that knocked it loose
};
constexpr int STILL = 45, WAIT = 180, DRAWING = 45;
}
