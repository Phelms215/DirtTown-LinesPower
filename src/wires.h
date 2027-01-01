// The wire that is up, three strands from pole to pole. It can be cut, it can come down, and it can be tied on again. And how any line
// is held and drawn
#pragma once
#include "host.h"
#include "line/pull.h"
#include <cstdint>
#include <string>
#include <vector>

namespace wires {
using rope::V;
enum Sort { GUIDE, WIRE, CABLE, HEAVY };                           // HEAVY: from tower to tower
inline constexpr double THICK[] = { .011, .016, .015, .022 };

// ---- lines, whatever they are
V Of(const double p[3]);
double High(double x, double z);                                   // the ground, 0 off the map
V Hands(const rope::Line& l);                                      // where the player holds it: before the chest, or over the rim of the bucket they stand in
void Strand(Sort s, const std::vector<V>& line, const std::vector<double>& sleeves = {});      // drawn, round every bucket it would run through. sleeves: how far along each splice is, 0 to 1
void ToHands(Sort s, const V& at);                                 // from there into the player's hands
std::vector<V> Hang(const V& a, const V& b, double metres, int parts);      // so much line between two points; what would hang lower lies on the ground

// ---- the three wires. An end is the number of a pole, of the grid's supply, of a tower or of a piece of a substation. Some of those
// have two sides, 0 and 1: see net/station.h
bool Pins(uint32_t id, V out[3], V* middle = nullptr, int side = 0);      // where they are tied there. false: it is gone
bool Strong(uint32_t id);                                          // it carries the high voltage. A substation transformer does on side 0
int Sides(uint32_t id);
int SideTo(uint32_t id, uint32_t to);                              // the one that a wire to that one goes to
uint32_t Place(uint32_t id, int side);                             // its number in the grid
const char* No(uint32_t a, uint32_t b);                            // why no wire goes from one to the other. null: it may
bool Ready(uint32_t id);                                           // they can be tied there: it stands firm, with its three insulators
bool Flipped(uint32_t a, uint32_t b);                              // its first wire goes to the third place of the other
struct Span {
    uint32_t id = 0, end[2] = {};
    int side[2] = {};                                              // of its ends
    bool tied[2] = { true, true };
    double metres = 0;
    // while one end is loose, or both: how it lies. Its start is the end that is tied
    rope::Line loose;
    int first = 0;                                                 // which end that is
    std::vector<double> sleeves;                                   // where it was spliced, m from end 0
    std::vector<V> shape; bool moves = true;                       // where each metre of it is, and whether that has to be worked out again
    bool Up() const { return tied[0] && tied[1]; }
    uint32_t At(int e) const { return Place(end[e], side[e]); }
};
void Open(std::vector<Span> was, uint32_t next);                   // next: see tags.h
uint32_t Next();
std::vector<Span>& All();
void Add(uint32_t a, uint32_t b, double metres);
void Fallen(uint32_t on, uint32_t off, bool tied, const V& from, const V& to, double metres);      // one that is down: from where it is tied yet, if it is, along the ground to where it was tied at the other
bool Between(uint32_t a, uint32_t b);                              // one that is tied yet. A piece that lies about is none
void Cut(Span& s, int end);                                        // it falls down there
unsigned Changes();                                                // goes up whenever something is tied or comes off

std::vector<V> Wire(const Span& s, const V a[3], const V b[3], int j);      // one that is up, between the pins of its ends: how its strand j hangs

void Tick();
void Draw();
bool Held(HandHeld* h);                                            // a loose end in the hands. false: it is no wire of this
bool Holds();
void LetGo();
bool Cutters(HandHeld* h);
bool Tells();
bool Heavy(const Span& s);                                         // it is high-voltage wire
Span* Mine();                                                      // the one whose loose end the player holds, or null
void Changed(Span* s);                                             // it was cut or spliced
uint32_t Number();                                                 // for a new one
bool Empty(bool pressed, bool held);                               // empty hands. true: it has shown its card
}
