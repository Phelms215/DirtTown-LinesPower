// What one carries for the line: drill, cutters, bag and box of insulators, remote control, and the lines themselves. Each is a tool of
// Hand Tools, so it is lifted, put down, laid on a truck and saved like any other
#pragma once
#include "host.h"

namespace goods {
enum Kind { DRILL, CUTTERS, REMOTE, INSULATOR, GUIDE, CABLE, GUIDE_END, WIRE_END, BAG, BOX, KINDS };
constexpr int FULL = 12;                                           // insulators in a bag, and in a box
// A bag and a box know how many they have by their size, which the game saves for us: there is one for each number
struct Thing { Kind kind = DRILL; int n = 0; friend bool operator==(const Thing& a, const Thing& b) { return a.kind == b.kind && a.n == b.n; } };

void Join();                                                       // once
void Open();
void Tick();                                                       // unpacks what was delivered
bool Held(Thing* out);                                             // what the player has in the hands
bool TakeUp(const Thing& t);                                       // a new one into empty hands
void UseUp();                                                      // the one in the hands is gone
void Swap(const Thing& t);                                         // in its place comes this
bool Go(const double feet[3]);                                     // the player stands there then, and still has what they carried. false: not on foot
bool Put(const Thing& t, const double at[3], double yaw);          // lies there. at: the middle of its lower side
bool Nearest(const Thing* sorts, int n, double within, size_t* rock, Thing* out, double at[3]);      // one that lies near the player. n of a sort: -1 for any
const char* Title(Kind k);
std::string Title(const Thing& t);
void Draw(const Thing& t, const Pose& p);                          // its model, its own origin there
void Shift(const float by[3], double turn);                        // of what is in the hands, for this picture: how far it reaches out, and how far the drill's bit has turned
}
