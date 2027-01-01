#include "plants.h"
#include "host.h"
#include "loads.h"
#include "wires.h"
#include <algorithm>
#include <cmath>

using namespace host;
namespace plants {
static std::vector<plant::Set> all;
void Open() { all.clear(); }
const std::vector<plant::Set>& All() { return all; }
const plant::Set* With(uint32_t id) { for (const plant::Set& s : all) for (const uint32_t i : s.id) if (id && i == id) return &s; return nullptr; }
bool Upright(const tags::Thing& t) { machine::Part b; return machine::Body(t.m, "thing", &b) && b.up[1] > .96f; }
void Tick() {
    if (ticks % 10 && !all.empty()) return;
    std::vector<plant::Stood> stood;
    for (const tags::Thing& t : tags::All()) if (const int p = plant::Of(t.item); p >= 0) {
        machine::Part b;
        if (!machine::Body(t.m, "thing", &b) || b.up[1] < .96f || loads::PullOn(t.m) > 500) continue;
        const double g = game::Ground(site, b.at[0], b.at[2]);
        if (std::isfinite(g) && std::fabs(b.at[1] - g) < .8) stood.push_back({ t.id, (plant::Part)p, { b.at[0], b.at[1], b.at[2] }, std::atan2(b.forward[0], b.forward[2]) });
    }
    std::sort(stood.begin(), stood.end(), [](const plant::Stood& a, const plant::Stood& b) { return a.id < b.id; });
    all = plant::Together(stood);
}
void Draw() {
    for (const plant::Set& s : all) {
        const tags::Thing *f = tags::Of(s.id[plant::FRAME]), *t = tags::Of(s.id[plant::TRANSFORMER]);
        if (!f || !t || std::hypot(f->at[0] - me[0], f->at[2] - me[2]) > 200) continue;
        for (int i = 1; i <= 3; i++) {
            double a[3], b[3];
            machine::Part p;
            if (!World(f->m, host::At("plant_frame", Says("high_%d", i).c_str()), a, &p) || !World(t->m, host::At("plant_transformer", Says("bush_%d", i).c_str()), b)) continue;
            const auto before = [&](const double q[3], double up) { return rope::V{ q[0] + p.forward[0] * .17, q[1] + up, q[2] + p.forward[2] * .17 }; };      // clear of the beam
            const rope::V way[] = { wires::Of(a), before(a, .02), before(a, -.75), { before(b, 0).x, b[1] + .5, before(b, 0).z }, wires::Of(b) };
            for (int k = 0; k < 4; k++) wires::Strand(wires::WIRE, { way[k], way[k + 1] });
        }
    }
}
}
