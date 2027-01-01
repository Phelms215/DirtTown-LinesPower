#include "yard.h"
#include "game/chain.h"
#include "game/hold.h"
#include "host.h"
#include "loads.h"
#include "net/lamps.h"
#include "net/plant.h"
#include "net/station.h"
#include "plan.h"
#include "plants.h"
#include "setdown.h"
#include "tags.h"
#include "work.h"
#include <cmath>
#include <cstring>
#include <set>

using namespace host;
namespace yard {
constexpr double WITHIN = 1.6, HIGH = 1.5;                         // m beside its place, and over it
// Hung by an eye beside its middle a piece hangs askew by itself. That much, and 21 degrees more, is upright enough
static float Least(const char* what) {
    const double *e = host::At(what, "eye").at, *m = host::At(what, "middle").at;
    return (float)std::cos(std::min(1.2, std::atan2(std::hypot(e[0] - m[0], e[2] - m[2]), std::max(.1, e[1] - m[1])) + .37));
}
// Where a part of a factory's hookup goes: beside those that stand already, else as it is planned
static bool Planned(plant::Part p, const machine::Part& b, double at[3], double* turned) {
    double best = WITHIN * 1.6;
    bool found = false;
    const auto look_at = [&](const plant::Set& s) {
        const rope::V to = plant::Place(s, p);
        if (const double d = std::hypot(to.x - b.at[0], to.z - b.at[2]); d < best) { best = d; found = true; at[0] = to.x; at[1] = to.y; at[2] = to.z; *turned = s.yaw; }
    };
    for (const plant::Set& s : plants::All()) if (!s.id[p]) look_at(s);
    if (found) return true;
    for (const plan::Wanted& w : plan::Hookups(layout::PLANT)) look_at({ {}, { w.at[0], w.at[1], w.at[2] }, w.yaw });
    return found;
}
constexpr float DAMP = .35f;                                       // as their files have it
static std::set<uint32_t> there;                                   // those that lie at their place, or were just lifted off it: they are not pulled back

void Open() { there.clear(); }
void Tick() {
    if (ticks % 6 != 2) return;
    for (const tags::Thing& t : tags::All()) {
        const station::Piece* p = station::Of(t.item);
        const int part = plant::Of(t.item);
        const bool light = t.item == "lp_road_light";
        const char *const item = p ? p->item : part >= 0 ? plant::PIECES[part].item : light ? "lp_road_light" : nullptr, *const said = p ? p->said : part >= 0 ? plant::PIECES[part].said : lamps::What(lamps::ROAD).said;
        const double kg = p ? p->kg : part >= 0 ? plant::PIECES[part].kg : lamps::ROAD_KG;
        machine::Part b;
        double at[3], turned = 0, eye[3], mid[3];
        game::Chain c;
        if (!item || std::hypot(t.at[0] - me[0], t.at[2] - me[2]) > 200 || !machine::Body(t.m, "thing", &b)) continue;
        const char* what = t.item.c_str() + 3;
        if (!(p || light ? plan::Planned(plan::TypeOf(item), b.at[0], b.at[2], WITHIN * 1.6, at, &turned) || (light && plan::Street(b.at[0], b.at[2], WITHIN * 1.6, at, &turned)) : Planned((plant::Part)part, b, at, &turned))) { there.erase(t.id); continue; }
        const double flat = std::hypot(b.at[0] - at[0], b.at[2] - at[2]), g = game::Ground(site, at[0], at[2]), up = b.at[1] - g;
        if (!std::isfinite(g)) continue;
        if (up > HIGH + .8) { there.erase(t.id); continue; }
        if (there.count(t.id) || flat > WITHIN || up < -1 || up > HIGH || !World(t.m, host::At(what, "eye"), eye) || !game::ChainAt(site, eye, .3, &c)) continue;
        if (b.up[1] < Least(what)) { if (ticks % 240 < 6) SayNear(b.at, "Hold it upright: hook it by its lifting eye", 40); continue; }
        const double s = std::sin(turned), k = std::cos(turned);
        setdown::Place to = { { at[0], g + .03, at[2] }, { { k, 0, -s }, { 0, 1, 0 }, { s, 0, k } } };
        memcpy(mid, host::At(what, "middle").at, sizeof mid);
        game::Lying is, lies;
        if (!setdown::Goal(t.m, mid, (float)kg, DAMP, to, &is, &lies) || !game::Lay(site, t.m, is.at, (float)kg, DAMP, lies)) continue;
        loads::Open();                                             // whoever steadied it lets go
        std::vector<uint32_t> chains;
        loads::Chains(t.m, &chains);
        for (const uint32_t id : chains) if (!game::ChainOff(site, id)) ml->Log(MOD, "a chain of %s did not come off", item);
        there.insert(t.id);
        work::Changed();
        SayNear(to.at, Says("%s stands at its place, and the chain is off", said), 80);
        return;
    }
}
}
