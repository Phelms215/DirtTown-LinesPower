// An example of a mod that works with Lines & Power: a pump house that takes power and says whether it has it, and a clamp on a pole. Neither
// is drawn: what your things look like is up to your mod. Without Lines & Power the mod still loads, and says so.
#include "../power.h"
#include "modloader.h"
#include <cstdio>
#include <cstring>

static const char* const MOD = "lines_power_example";
static constexpr double RUNS = 7.5, RESTS = .2;                    // kW: the pump, and a lamp
static const MLApi* ml;
static const PowerApi* power;
static uint32_t house = 0, spot = 0;
static bool runs = true, lit = false;

static bool Place(uintptr_t site, const double at[3], float yaw) {
    PowerBuilding b{};
    b.mod = MOD; b.key = "pump_house"; b.title = "Pump house";
    memcpy(b.at, at, sizeof b.at);
    b.yaw = yaw;
    b.cable[1] = 3.2; b.hand[1] = 1.4;                             // straight over its place: on a real house, at its wall
    b.kw = runs ? RUNS : RESTS;
    house = power->Building(site, &b);                             // the same key again moves it
    if (!house) ml->Toast(power->Why());
    return house != 0;
}
// Called when something happened. Anything may be called from here
static void Told(uintptr_t, const PowerNews* n) {
    char t[96] = "";
    switch (n->what) {
        case POWER_ON: lit = true; snprintf(t, sizeof t, "The pump house has power"); break;
        case POWER_OFF: lit = false; snprintf(t, sizeof t, "The pump house is dark"); break;
        case POWER_TRIPPED: snprintf(t, sizeof t, "The breaker of the pump house went at %.0f A", n->amps); break;
        case POWER_CLAMP_GONE: spot = 0; snprintf(t, sizeof t, "The pole with the clamp is gone"); break;
        case POWER_POLE_LOOSE:
            if (PowerSpot s; spot && power->Spot(spot, &s) && s.pole == n->id) snprintf(t, sizeof t, "The pole with the clamp came loose");
            break;
    }
    if (*t) ml->Toast(t);
}
// A map was opened. What was there when it was saved waits for us, with its cables on it: it says where it stood. A mod that keeps its own
// notes about its buildings does not need to ask
static void Return(uintptr_t site) {
    house = spot = 0; lit = false; runs = true;
    PowerState s;
    if (const uint32_t id = power->Id(MOD, "pump_house"); id && power->State(id, &s)) Place(site, s.at, s.yaw);
    spot = power->Id(MOD, "clamp");
}
static void Clamp(uintptr_t site, const double me[3]) {
    PowerPole p;
    char t[96];
    if (!power->Nearest(me[0], me[2], 5, &p)) { ml->Toast("There is no pole within 5 m"); return; }
    PowerClamp c{};
    c.mod = MOD; c.key = "clamp"; c.pole = p.id; c.up = 7; c.tall = .2;
    PowerSpot s;
    if (const uint32_t id = power->Clamp(site, &c); !id) ml->Toast(power->Why());
    else if (spot = id; power->Spot(id, &s)) { snprintf(t, sizeof t, "The clamp hangs at %.1f, %.1f, %.1f", s.at[0], s.at[1], s.at[2]); ml->Toast(t); }
}
static void Tick(uintptr_t site) {
    static bool asked = false;
    static unsigned opened = 0;
    if (!asked) {                                                  // from the first tick, so it does not matter which mod loads first
        asked = true;
        power = PowerBind();
        if (power) power->Tell(MOD, Told); else ml->Log(MOD, "Lines & Power is not installed: nothing to do");
    }
    if (!power) return;
    if (const unsigned now = power->Opened(); now != opened) { opened = now; if (now) Return(site); }
    double me[3];
    if (!opened || !ml->PlayerPos(site, me)) return;
    if (ml->KeyPressed(MOD, "pump house")) {
        const double at[3] = { me[0], me[1] - .95, me[2] };        // PlayerPos is at chest height
        if (Place(site, at, 0)) ml->Toast(lit ? "The pump house stands here now" : "The pump house stands here. Lead a service cable to it");
    }
    if (ml->KeyPressed(MOD, "pump") && house) {
        runs = !runs;
        power->SetKw(house, runs ? RUNS : RESTS);
        ml->Toast(!runs ? "The pump stands still" : lit ? "The pump runs" : "The pump would run if it had power");
    }
    if (ml->KeyPressed(MOD, "clamp")) Clamp(site, me);
    if (ml->KeyPressed(MOD, "clear")) { power->Remove(house); power->Remove(spot); house = spot = 0; lit = false; }
}
BOOL WINAPI DllMain(HINSTANCE h, DWORD why, LPVOID) {
    if (why != DLL_PROCESS_ATTACH || (ml = MLBind()) == nullptr) return TRUE;
    DisableThreadLibraryCalls(h);
    ml->Subscribe(MOD, ML_TICK, (void*)&Tick);
    return TRUE;
}
