// The power hookups that really hang on the wall of a building: of what parts each is put together, where one goes on a wall, what it still
// wants, and a save of them. src/meters.cpp lets the player do it. No calls into the game: test/mounts.cpp tries it
#pragma once
#include "../base/rest.h"
#include "layout.h"
#include <cstdint>
#include <string>
#include <vector>

namespace mounts {
using rope::V;
constexpr uint32_t FIRST = 0x08000000, LAST = 0x0FFFFFFF;          // tags count from 1, what other mods bring from 0x10000000
constexpr double GAP = .008;                                       // m from the wall's face as the plan has it: boards on it reach a little farther out

enum Sort { HOUSE, SHOP, WAREHOUSE, SORTS };
enum Part { HOUSE_BOX, SHOP_BOX, METER, MAIN, GUTTER, PARTS };
constexpr int MOST = 3, SCREWS = 2;                                // parts of one; screws of a part
// Places are in the hookup's own frame: x to its left as it looks out from the wall, y over its foot, z out of the wall
struct Piece { Part part; Sort sort; const char *title, *said; double at[3], half[3], screw[SCREWS][2]; };
const Piece& What(Part p);
std::vector<Part> Parts(Sort s);
layout::Kind KindOf(Sort s);
bool Is(layout::Kind k, Sort* s);

struct Place { V at{}; double yaw = 0, over = 0; };                // at: its foot, on the face of the wall. over: how high the wall goes on over that, 0 when nobody knows
struct Mount {
    uint32_t id = 0;
    Sort sort = HOUSE;
    Place on;
    double top = 0;                                                // of its pipe, over its foot
    int screws[MOST] = { -1, -1, -1 };                             // of each of its parts, by their order. -1: the part is not there
    bool up = false;                                               // its pipe is on as well: it is ready for a cable
    V Out(double x, double y, double z) const;                     // on the map
    V Tie() const;                                                 // where the service cable is tied, as the plan has it
    V Meter() const;
    V Lever() const;                                               // of its main breaker
    V Middle(Part p) const;
    bool Has(Part p) const;
};
double Top(Sort s, double mast);                                   // how high the pipe goes. mast: as the plan says, 0 for as usual
V Planned(Sort s, const Place& p);                                 // that place as Planner has it, which is half its depth out from the wall
Place Real(Sort s, const V& at, double yaw);                       // and back

// What is to be done next at one
struct Next { enum Do { PART, SCREW, PIPE, NOTHING } what = NOTHING; Part part = PARTS; int screw = 0; };
Next After(const Mount& m);
std::string Wants(const Mount& m);                                 // in words, for its card. "": nothing

// ---- walls
struct Hole { double from, to, low, high; };                       // a door or window: along the wall from its start, and over its foot
struct Wall { uint32_t id = 0; V a{}, b{}; double thick = 0, high = 0, skin[2] = {}; std::vector<Hole> holes; };      // skin: what is on it, to its left and to its right seen along it
// Where on it one looks from there. false: not at this wall, and then why is "", or it does not go there
bool At(const Wall& w, Sort s, const V& eye, const V& way, double reach, Place* out, std::string* why);
bool Clash(const Mount& m, Sort s, const Place& p);                // the two would hang in one another
bool Behind(const Wall& w, const Place& p);                        // that place is on this wall
double Skin(const Wall& w, const Place& p);                        // how thick what is on it is, on the side of that place
bool Through(const Mount& m, const V& from);                       // a cable from there would come through the wall

class Book {
public:
    void Open(const base::Data& d);
    void Save(base::Data* d) const;
    Mount* Of(uint32_t id);
    const Mount* Of(uint32_t id) const;
    const std::vector<Mount>& All() const { return all; }
    Mount* Near(Sort s, const Place& p);                           // the one that hangs at that place
    Mount& Add(Sort s, const Place& p, double mast);
    void Remove(uint32_t id);
private:
    std::vector<Mount> all;
    uint32_t next = FIRST;
};
}
