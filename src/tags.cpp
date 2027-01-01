#include "tags.h"
#include "host.h"
#include <algorithm>
#include <cmath>
#include <cstring>

using namespace host;
namespace tags {
static const char* const ITEMS[] = { "lp_pole", "lp_pole_bundle", "lp_big_reel", "lp_transformer", "lp_wire_trailer", "lp_house", "lp_workshop", "lp_supply", "lp_generator", "lp_generator_trailer",
    "lp_bucket_truck", "lp_bucket_crane", "lp_crane_digger", "lp_cherry_picker", "lp_tower_base", "lp_tower_middle", "lp_tower_top", "lp_tower_arm", "lp_flatbed",
    "lp_hv_source", "lp_hv_switch", "lp_hv_breaker", "lp_hv_transformer", "lp_hv_frame", "lp_hv_bus", "lp_hv_house", "lp_hv_reel", "lp_plant_switchgear", "lp_plant_transformer", "lp_plant_frame", "lp_light_trailer", "lp_road_light" };
constexpr unsigned WAITS = 240;                                    // ticks: after that what was saved and did not turn up is gone
static std::vector<Thing> all;
static std::vector<Saved> waiting;
static uint32_t next = 1;

const std::vector<Thing>& All() { return all; }
const Thing* Of(uint32_t id) { for (const Thing& t : all) if (t.id == id) return &t; return nullptr; }
const Thing* OfMachine(uintptr_t m) { for (const Thing& t : all) if (t.m == m) return &t; return nullptr; }
uint32_t Next() { return next; }
void Open(const std::vector<Saved>& was, uint32_t from) {
    all.clear(); waiting = was; next = from;
    for (const Saved& s : was) next = std::max(next, s.id + 1);
}
static uint32_t Number(const std::string& item, const double at[3]) {
    double best = 99;
    size_t k = waiting.size();
    for (size_t i = 0; i < waiting.size(); i++) {
        const Saved& s = waiting[i];
        if (s.item != item) continue;
        if (const double d = std::hypot(s.at[0] - at[0], s.at[1] - at[1], s.at[2] - at[2]); d < std::min(best, s.within)) { best = d; k = i; }
    }
    if (k == waiting.size()) return next++;
    const uint32_t id = waiting[k].id;
    waiting.erase(waiting.begin() + (ptrdiff_t)k);
    return id;
}
static void Find() {
    std::vector<Thing> now;
    for (size_t i = 0; i < machine::Count(site); i++) {
        const uintptr_t m = machine::Get(site, i);
        if (!m) continue;
        Thing t;
        if (const Thing* was = OfMachine(m); was && machine::Is(m, was->item.c_str())) t = *was;
        else {
            const char* item = nullptr;
            for (const char* k : ITEMS) if (machine::Is(m, k)) item = k;
            if (!item || !game::Where(m, t.at)) continue;
            t.m = m; t.item = item; t.id = Number(item, t.at);
        }
        now.push_back(t);
    }
    all = std::move(now);
}
void Tick() {
    if (ticks % 15 == 0 || ticks < 60) Find();
    if (ticks == WAITS) waiting.clear();
    for (Thing& t : all) game::Where(t.m, t.at);
}
std::vector<Saved> Keep() {
    std::vector<Saved> v = waiting;
    for (const Thing& t : all) v.push_back({ t.item, t.id, { t.at[0], t.at[1], t.at[2] }, 1.2 });
    return v;
}
size_t Place(uintptr_t m) {
    for (size_t i = 0; i < game::Machines(site); i++) if (game::Machine(site, i) == m) return i;
    return (size_t)-1;
}
}
