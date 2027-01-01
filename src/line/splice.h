// Joining wire that is cut or too short, and cutting one that lies on the ground. One sleeve on each of its three strands, shown as one
// place on the wire. No calls into the game: test/splice.cpp tries it.
#pragma once
#include "../net/rope.h"
#include <vector>

namespace splice {
using rope::V;
constexpr double BESIDE = 4, BELOW = 7;                            // m between two ends that can be joined; and how far to the side of a bucket one may lie that is pulled up to it
constexpr double REEL = 14, PIECE = 30, LEAST = 5;                 // m to the wire trailer a new piece comes from; how long it is, and the shortest
constexpr double ENDS = 2;                                         // m from either end of a wire where it is not cut: one cuts it loose there instead
constexpr size_t MOST = 40;                                        // sleeves on one wire

// A wire that is down, from the end that is tied, if one is
struct Piece {
    rope::Line line;
    double metres = 0;
    std::vector<double> sleeves;                                   // m from its start
    bool Tied() const { return !line.holds.empty() && line.holds[0].kind == rope::TIED; }
};
Piece Back(Piece p);                                               // the same one from its other end. Not for one that is tied
Piece Cut(Piece* p, int metre);                                    // there: p keeps the start, the rest lies free
bool Cuts(const Piece& p, int metre);
void Join(Piece* to, Piece more);                                  // the start of more on the end of to. more is not tied
Piece Coil(const V& at, double metres, double turn);               // a new piece off a reel, its start there and the rest in rings beside it, to where turn looks

// Two wires tied at their starts, d apart: both of them make one that is up. It is drawn tight at the splice, and what is over is cut off.
// along: how far from the first tie to the second the splice is made, 0 to 1. false: together they are too short
bool Taut(double d, const Piece& a, const Piece& b, double along, double* metres, std::vector<double>* sleeves);
double Missing(double d, double metres);                           // so much more it takes to span that. 0: none

// It is tied on and cut to length: sleeves beyond that go with the rest. at_start: it was shortened there
std::vector<double> Trim(const std::vector<double>& sleeves, double was, double now, bool at_start);
std::vector<double> Turned(std::vector<double> sleeves, double metres);      // measured from the other end
std::vector<double> Good(const std::vector<double>& sleeves, double metres);      // those that can be on it, in order
V At(const std::vector<V>& line, double share, V* along);          // so far along a line that is drawn, 0 to 1, and which way it goes there
}
