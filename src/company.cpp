#include "company.h"
#include "bucket.h"
#include "jobs.h"
#include "reels.h"
#include "tags.h"
#include "../third_party/economy/economy.h"
#include "work.h"
#include <cstring>
#include <sstream>
#include <string>

namespace company {
static const EconomyApi* economy = nullptr;
// What goes with a truck to another map: the tools on its bucket and the wire on its reel. "hook 0 power.drill", "reel 812.5", a line each
static int Take(uintptr_t, const EconomyTruck* t, char* out, int room) {
    const tags::Thing* g = tags::OfMachine(t->machine);
    if (!g) return 0;
    std::ostringstream s;
    const bucket::Rim rim = bucket::Strip(g->id);
    for (int i = 0; i < bucket::HOOKS; i++) if (rim.hook[i].has) s << "hook " << i << ' ' << goods::Id(rim.hook[i].t) << '\n';
    if (reels::Trailer* r = reels::Of(g->id); r && r->metres >= 0) { s << (r->high ? "high_reel " : "reel ") << r->metres << '\n'; r->metres = -1; }
    const std::string text = s.str();
    if (text.empty() || (int)text.size() >= room) return 0;
    memcpy(out, text.c_str(), text.size() + 1);
    return (int)text.size();
}
static void Put(uintptr_t, const EconomyTruck* t, const char* text) {
    const tags::Thing* g = tags::OfMachine(t->machine);
    std::istringstream s(text);
    for (std::string what; g && s >> what;) {
        if (what == "reel" || what == "high_reel") { double metres = 0; if (s >> metres) if (reels::Trailer* r = reels::Of(g->id)) { r->metres = metres; r->high = what == "high_reel"; } }
        else if (what == "hook") { int i = 0; std::string id; goods::Thing k; if (s >> i >> id && goods::Named(id, &k)) bucket::Hang(g->id, i, k); }
        else break;
    }
    work::Changed();
}
void Join() {
    economy = EconomyBind();
    if (!economy) return;
    for (const char* m : jobs::METRICS) economy->Counts(m);
    economy->Lays("power.", jobs::Lay);
    economy->Hauls(host::MOD, Take, Put);
}
bool Playing() { return economy && economy->Founded(); }
bool AtHome() { return !Playing() || economy->AtHome(); }
uint32_t Tag(uintptr_t machine) { return Playing() ? economy->Tag(machine) : 0; }
void Refund(uint32_t tag, const char* item, const char* why) {
    const double price = tag && Playing() ? economy->Price(item) : 0;
    if (price > 0) economy->Pay((std::string("lines_power.back.") + economy->Map() + "." + item + "." + std::to_string(tag)).c_str(), price, why);
}
bool WindowOpen() { return economy && economy->IsOpen(); }
void Paid(uintptr_t machine) { if (economy && machine) economy->Paid(machine); }
void Measure(const char* metric, double have) { if (economy) economy->Measure(metric, have); }
}
