#include "yard.h"
#include "game/chain.h"
#include "game/hold.h"
#include "host.h"
#include "loads.h"
#include "net/station.h"
#include "plan.h"
#include "setdown.h"
#include "tags.h"
#include "work.h"
#include <cmath>
#include <cstring>
#include <set>

using namespace host;
namespace yard {
constexpr double WITHIN = 1.6, HIGH = 1.5;                         // m beside its place, and over it
constexpr float DAMP = .35f;                                       // as their files have it
static std::set<uint32_t> there;                                   // those that lie at their place, or were just lifted off it: they are not pulled back

void Open() { there.clear(); }
void Tick() {
    if (ticks % 6 != 2) return;
    for (const tags::Thing& t : tags::All()) {
        const station::Piece* p = station::Of(t.item);
        machine::Part b;
        double at[3], turned = 0, eye[3], mid[3];
        game::Chain c;
        if (!p || std::hypot(t.at[0] - me[0], t.at[2] - me[2]) > 200 || !machine::Body(t.m, "thing", &b)) continue;
        const char* what = t.item.c_str() + 3;
        if (!plan::Planned(plan::TypeOf(p->item), b.at[0], b.at[2], WITHIN * 1.6, at, &turned)) { there.erase(t.id); continue; }
        const double flat = std::hypot(b.at[0] - at[0], b.at[2] - at[2]), g = game::Ground(site, at[0], at[2]), up = b.at[1] - g;
        if (!std::isfinite(g)) continue;
        if (up > HIGH + .8) { there.erase(t.id); continue; }
        if (there.count(t.id) || flat > WITHIN || up < -1 || up > HIGH || !World(t.m, host::At(what, "eye"), eye) || !game::ChainAt(site, eye, .3, &c)) continue;
        if (b.up[1] < .93f) { if (ticks % 240 < 6) SayNear(b.at, "Hold it upright: hook it by its lifting eye", 40); continue; }
        const double s = std::sin(turned), k = std::cos(turned);
        setdown::Place to = { { at[0], g + .03, at[2] }, { { k, 0, -s }, { 0, 1, 0 }, { s, 0, k } } };
        memcpy(mid, host::At(what, "middle").at, sizeof mid);
        game::Lying is, lies;
        if (!setdown::Goal(t.m, mid, (float)p->kg, DAMP, to, &is, &lies) || !game::Lay(site, t.m, is.at, (float)p->kg, DAMP, lies)) continue;
        loads::Open();                                             // whoever steadied it lets go
        std::vector<uint32_t> chains;
        loads::Chains(t.m, &chains);
        for (const uint32_t id : chains) if (!game::ChainOff(site, id)) ml->Log(MOD, "a chain of %s did not come off", p->item);
        there.insert(t.id);
        work::Changed();
        SayNear(to.at, Says("%s stands at its place, and the chain is off", p->said), 80);
        return;
    }
}
}
