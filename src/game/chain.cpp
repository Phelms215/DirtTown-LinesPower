#include "chain.h"
#include "inside.h"
#include <cmath>
#include <cstddef>
#include <cstring>

namespace game {
struct ChainBuild {
    const char* id;
    uint32_t list, player;                                         // of the site: its chains, the number of its own player
    uint32_t size, number, end, body, at, pull;                    // of a chain: from one end to the other; of an end: the body it is on, where it is when it is on none. Its pulls, 16 bytes each
    Routine off, place;                                            // does what an order for a chain says; where an end that is on a body is
    Routine seen[7];
};
static const ChainBuild kBuilds[] = {
    { "8bc760ee0dcf", 0x10F70, 0x15C14, 0x420, 0xD0, 0x60, 0x30, 0x40, 0xE0,
      { 0xE42050, "4157415641554154555756534881ecc8030000c5" }, { 0xE147E0, "5756534881ec90000000488d5c243f4c89c7458b" },
      { { 0xE43B61, "4c69a3780f010020040000488bb3700f0100" },      // the list and how long one of it is
        { 0xE43BAB, "448bbed0000000" },
        { 0xE43C02, "8b83145c01004531c04889d9c64424300489542434488d542430c7442438" },      // the order to put one away
        { 0xE4291D, "c4c17d106540" }, { 0xE4292E, "c4c17d108da00000" },      // its two ends
        { 0xE42F51, "4183bd90000000ff" },                          // the second one's body
        { 0xE42900, "0fb6471048c1e004c4a178109428e0000000" } } },            // its pull
};
static const ChainBuild* Build() {
    static const ChainBuild* b = nullptr;
    static bool looked = false;
    if (looked || !B) return b;
    looked = true;
    for (const ChainBuild& k : kBuilds) {
        const uint8_t* g = (const uint8_t*)ml->game;
        bool fits = !strcmp(k.id, B->id) && Matches(g, k.off) && Matches(g, k.place);
        for (const Routine& r : k.seen) fits = fits && Matches(g, r);
        if (fits) b = &k;
    }
    if (!b) ml->Log(mod, "the hook cannot be opened from the cab in this version of the game");
    return b;
}
bool ChainAt(uintptr_t site, const double at[3], double within, Chain* c) {
    const ChainBuild* b = Build();
    if (!b) return false;
    __try {
        const uintptr_t list = At<uintptr_t>(site + b->list);
        const uint64_t n = At<uint64_t>(site + b->list + 8);
        if (!list || n > 1000) return false;
        bool found = false;
        for (uint64_t i = 0; i < n; i++) for (int e = 0; e < 2; e++) {
            const uintptr_t one = list + i * b->size;
            const uintptr_t end = one + (uintptr_t)e * b->end;
            alignas(32) double p[4] = {};
            if (At<uint8_t>(end) == 2 && At<uint32_t>(end + b->body) != 0xFFFFFFFF) Fn<double* (*)(double*, uintptr_t, uintptr_t)>(b->place)(p, site, end);
            else memcpy(p, (void*)(end + b->at), 24);
            const double d = std::sqrt((p[0] - at[0]) * (p[0] - at[0]) + (p[1] - at[1]) * (p[1] - at[1]) + (p[2] - at[2]) * (p[2] - at[2]));
            if (!(d < within)) continue;
            const float* f = &At<float>(one + b->pull + (uintptr_t)e * 16);
            within = d; found = true;
            c->id = At<uint32_t>(one + b->number);
            c->pull = std::sqrt(f[0] * f[0] + f[1] * f[1] + f[2] * f[2]);
        }
        return found;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
struct Order {                                                     // as the game fills it in itself, 0x68 bytes
    uint8_t what = 4; uint32_t chain = 0, zero = 0, player = 0;
    uint8_t end = 0, pad[7] = {};
    struct Hook { uint32_t none = 0; int32_t machine = -1, eye = -1; uint32_t gap = 0; uint64_t a = 0; uint32_t b = 0, c = 0; } hook[2];
    float length = 0; uint8_t flag = 0; uint32_t last = 0, more = 0;
};
static_assert(sizeof(Order) == 0x68 && offsetof(Order, chain) == 4 && offsetof(Order, player) == 0xC && offsetof(Order, hook) == 0x18 && offsetof(Order, length) == 0x58);
bool ChainOff(uintptr_t site, uint32_t id) {
    const ChainBuild* b = Build();
    if (!b) return false;
    __try {
        Order o;
        o.chain = id; o.player = At<uint32_t>(site + b->player);
        return Fn<char (*)(uintptr_t, Order*, void*)>(b->off)(site, &o, nullptr) != 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
}
