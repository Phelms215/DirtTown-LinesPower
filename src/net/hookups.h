// Where a building gets its power from the street: what hangs on its outside wall or, for a factory, stands beside it. Each goes with a breaker box inside.
// They can be planned, and nobody sells them yet. No calls into the game
#pragma once
#include "layout.h"
#include "looks.h"

namespace hookups {
struct Hookup {
    layout::Kind kind;
    const char *type, *title, *about, *box, *item;                 // box: what it goes with, inside. item: what it takes
    double mast[2][3];                                             // its pipes up to where the cable comes in: x, thick, y where they begin. Thick 0: there is none
    looks::Look look;                                              // on a wall: z from 0 at the wall
};
constexpr double MAST = 2.6, FROM_WALL = .075;                           // m over its foot, as it usually is; its middle, from the wall
const Hookup* Of(layout::Kind k);
const Hookup* Of(const char* type);
const std::vector<Hookup>& All();
looks::Look Look(const Hookup& h, double mast);                    // with its pipes, as high as that
}
