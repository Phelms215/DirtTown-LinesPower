// Where a building gets its power from the street: what hangs on its outside wall or, for a factory, stands beside it. Each goes with a breaker box inside.
// This is how they are planned. What really hangs there is in mounts.h, a factory's parts in plant.h. No calls into the game
#pragma once
#include "layout.h"
#include "looks.h"

namespace hookups {
struct Hookup {
    layout::Kind kind;
    const char *type, *title, *about, *box, *item;                 // box: what it goes with, inside. item: what it takes, null for the factory's three parts
    double mast[2][3];                                             // its pipes up to where the cable comes in: x, thick, y where they begin. Thick 0: there is none
    looks::Look look;                                              // on a wall: z from 0 at the wall
};
constexpr double MAST = 2.6, FROM_WALL = .075;                           // m over its foot, as it usually is; its middle, from the wall
const Hookup* Of(layout::Kind k);
const Hookup* Of(const char* type);
const std::vector<Hookup>& All();
double Top(const Hookup& h, double mast);                          // how high its pipe goes, over its foot. mast: as the plan says, 0 for as usual. It ends above its box
looks::Look Look(const Hookup& h, double mast);                    // with its pipes, as high as that
}
