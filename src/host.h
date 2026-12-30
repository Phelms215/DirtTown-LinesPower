// Lines & Power in the game: which map and save are open, the player and their keys, the ground, and the other mods
#pragma once
#include "../third_party/hand_tools/hand_tools.h"
#include "../third_party/modloader/modloader.h"
#include "../third_party/planner/planner.h"
#include "base/figures.h"
#include "base/ground.h"
#include "game/game.h"
#include "game/machine.h"
#include <string>
#include <vector>

namespace host {
extern const char* const MOD;
extern const MLApi* ml;
extern const HandToolsApi* hands;                                  // never null once a map is open
extern const PlannerApi* planner;                                  // null when it is not installed
extern std::string folder;                                         // the mod's own, with a slash at its end
extern uintptr_t site;                                             // 0 while no map is open
extern unsigned ticks;                                             // since the map was opened, 60 a second
extern double me[3];                                               // the player, at chest height
extern double ahead[2];                                            // which way they look, along x and z
extern float look, yaw;                                            // how far down, in radians, below 0 is down; and which way: 0 is along z
extern bool foot;                                                  // on foot
extern int carried;                                                // the loose piece in their arms, or -1
extern bool work_pressed, work_held, smooth_pressed, smooth_held;  // Hand Tools' keys, whatever the player has set them to
extern bool window;                                                // Planner's or the company's is open: the letters one types there work nothing of ours
extern bool slow_pressed, stow_pressed, unhook_pressed;            // the boom's keys that count once, on foot
extern base::Land& land;

bool Join();                                                       // finds the other mods. false: Hand Tools is not there
void Look();                                                       // the player, each tick
int Model(const char* file);
std::string Says(const char* format, ...);
std::string Key(const char* name);                                 // of one of our settings, as the player has it: "PgUp"
void Card(const char* title, const std::string& state, const char* work = nullptr, const char* smooth = nullptr, const char* hint = nullptr);
void SayNear(const double at[3], const std::string& what, double within = 60);      // only to somebody who is there

Pose Upright(double x, double y, double z, double yaw);
void DrawBar(int model, const double a[3], const double b[3], double wide);      // a round or square bar of 1 x 1 x 1, drawn from one point to another

// Points of the items and models, from lines_power_models/figures.toml
using base::Point;
const Point& At(const char* what, const char* name);               // what: "bucket_crane". there: false when there is none
const std::vector<Point>& Row(const char* what, const char* name);      // a list of points, without a body. Empty: there is none
double Number(const char* what, const char* name, double otherwise);
bool World(uintptr_t machine, const Point& p, double out[3], machine::Part* part = nullptr);      // where that point is now
}
