// A steel tower goes up in four sections, and rides on a flatbed two at a time. Where a section belongs, and when it is close enough to go
// there by itself. No calls into the game: test/tower.cpp tries it.
#pragma once
#include <string>
#include <vector>

namespace tower {
enum Part { BASE, MIDDLE, TOP, ARM, PARTS };
const char* Name(int part);                                        // "crossarm"
std::string Next(int up);                                          // so many are up: what the tower wants now, for its card

// off: from where its foot belongs to where that is, m; up: the cosine of its lean. TILTED: it is there, but leans too much
enum Fit { AWAY, NEARBY, TILTED, ONTO };
Fit Fits(const double off[3], double up);
constexpr double PLANNED = 3.5;                                    // m from a planned tower within which a base is meant for that one

// How a thing lies or stands. axis: where its left, its top and its front point
struct Place { double at[3] = {}, axis[3][3] = {}; };
void Out(const Place& p, const double local[3], double out[3]);
// foot: the middle of its foot, in the item, whose top is to +z. The crossarm's is to +y, and its long side goes across the line
Place Stand(int part, const double item_foot[3], const double foot[3], double yaw);

// ---- on the flatbed. A section lies on a line along the deck, from the rear to the front of it: that of the deck, or the top of the one below
struct Shape {                                                     // of an item, from figures.toml
    double middle[3] = {}, under[2][3] = {}, over[2][3] = {};      // where its weight is; the line it lies on and the one others lie on, at its rear and its front
    bool side = false;                                             // it is hauled on its side, turned a quarter to the left about its long axis
    bool bears = false;                                            // another one can lie on it
};
Place Lay(const Shape& s, const Place& flatbed, const double rear[3], const double front[3]);      // rear, front: in the flatbed's frame
bool Lies(const Place& is, const Place& should, const double middle[3]);
const char* Refuses(int below, int part);                          // below: what lies on the deck, or -1. null: it may go there
}
