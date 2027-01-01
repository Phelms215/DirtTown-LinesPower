// What one carries for the line: drill, cutters, bag and box of insulators, remote control, and the lines themselves. Each is a tool of
// Hand Tools, so it is lifted, put down, laid on a truck and saved like any other
#pragma once
#include "host.h"

namespace goods {
enum Kind { DRILL, CUTTERS, REMOTE, INSULATOR, GUIDE, CABLE, GUIDE_END, WIRE_END, GUIDE_OUT, CABLE_OUT, CABLE_END,
    HOOKUP_HOUSE, HOOKUP_SHOP, HOOKUP_METER, HOOKUP_MAIN, HOOKUP_GUTTER, SPLICE, FLOOD_LIGHT, WALL_LANTERN, POST_LAMP, PATH_LIGHT, BAG, BOX, KINDS };      // _OUT: a reel whose line is tied somewhere. HOOKUP_: in the order of mounts::Part. SPLICE: a kit, for one wire. Then the lights, in the order of lamps::Kind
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
bool Swapping();                                                   // it is on its way into the hands
bool Go(const double feet[3]);                                     // the player stands there then, and still has what they carried. false: not on foot
bool Put(const Thing& t, const double at[3], double yaw);          // lies there. at: the middle of its lower side
bool Nearest(const Thing* sorts, int n, double within, size_t* rock, Thing* out, double at[3]);      // one that lies near the player. n of a sort: -1 for any
struct Lying { size_t rock; double at[3]; float yaw; };
std::vector<Lying> All(Kind k);                                    // those that lie on the map, the last one first: so each can be removed in turn
void Take(size_t rock);                                            // away with it
bool What(size_t rock, Thing* t);                                  // what that is. false: nothing of these
std::string Id(const Thing& t);                                    // "power.bag_7"
bool Named(const std::string& id, Thing* t);
const char* Title(Kind k);
std::string Title(const Thing& t);
void Draw(const Thing& t, const Pose& p);                          // its model, its own origin there
void Shift(const float by[3], double turn);                        // of what is in the hands, for this picture: how far it reaches out, and how far the drill's bit has turned
}
