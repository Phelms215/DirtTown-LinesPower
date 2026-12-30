// The steel towers of the map, and what lies on the flatbeds that haul them. Any crane's hook will do, also one of another mod
#pragma once
#include "line/tower.h"
#include <cstdint>
#include <vector>

namespace towers {
struct Section {
    uintptr_t m = 0;
    uint32_t id = 0;
    int part = 0;
    uint32_t on = 0;                                               // the number of its tower's base, its own when it is the base. 0: it is loose
};
struct Tower { uint32_t id = 0; double foot[3] = {}, yaw = 0; int up = 0; };      // id: its base's. yaw: along the line. up: how many sections
struct Saved { uint32_t id = 0, on = 0; double foot[3] = {}, yaw = 0; };           // of one that is up
void Open(std::vector<Saved> was);
void Close();
std::vector<Saved> Keep();
void Tick();                                                       // early, as the poles: what is up is held before it can fall
void Loads();                                                      // once all is in its place
const std::vector<Tower>& All();
const Tower* Of(uint32_t id);                                      // null: there is none, or its base is gone
uintptr_t Arm(uint32_t id);                                        // its crossarm, where the wires are. 0: it is not up yet
bool Waits();                                                      // the map was just opened, and not all stand again
bool Fixed(uintptr_t m);                                           // it is part of a tower
bool Tells();                                                      // the card of the one the player stands at
}
