// When a pole holds. No calls into the game: test/pole.cpp tries it.
//
// A pole is one and the same thing from the yard to the line. It lies, hangs on a hook, leans in its hole, and once the ground is
// closed round a deep enough foot it stands firm. Whoever digs it free, or drives into it hard enough, has it loose again.
#pragma once
#include <functional>
#include <string>

namespace pole {
constexpr double LONG = 12, THICK = .16;                           // m; its radius at the foot
constexpr double DEEP = 1.5, UPRIGHT = 3, RIGHT_DEPTH = 1.8;       // m in the ground at least; degrees off at most; m that are usual
constexpr double EARTH = .25;                                      // m of dirt over its foot that keep it where it stands while the rest goes in
constexpr double LOOSE = 1.0, KNOCK = 4.5;                         // m in the ground below which a firm one is loose again; m/s that knock it out

using Ground = std::function<double(double x, double z)>;          // how high it is, NaN where there is none

struct Lie {                                                       // how it is now
    double foot[3], up[3];                                         // its lower end; which way its top is, length 1
    double speed = 0;                                              // m/s, of whichever end moves faster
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

// One pole's own state. Tick it with what it looks like and it tells what has just come of it.
// The first dirt that goes in round an upright pole grips its foot. From then on it is kept where it is: the ground is a surface over
// squares, and filling the squares beside it would else push it up and out again
enum Turn { SAME, GRIPPED, FIRM, SLIPPED, CAME_LOOSE };
struct Pole {
    bool firm = false, grip = false, seen = false;
    int still = 0, wait = 0;                                       // ticks it has stood right without moving; ticks it is kept for the first dirt to come
    Turn Tick(const Lie& l, const Look& k);
    bool Grip(const Look& k);                                      // dirt is about to go in. False: it does not stand right for that
    bool Hit(double lost);                                         // something against it lost so much speed at once. True: that knocked it loose
};
constexpr int STILL = 45, WAIT = 180;
}
