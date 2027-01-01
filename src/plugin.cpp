// Lines & Power: poles that stand in real holes, wire that is pulled over them, transformers, and who has power from all of it
#include "api.h"
#include "bucket.h"
#include "cables.h"
#include "crew.h"
#include "fit.h"
#include "host.h"
#include "jobs.h"
#include "keep.h"
#include "lamps.h"
#include "loads.h"
#include "mains.h"
#include "meters.h"
#include "plan.h"
#include "plants.h"
#include "poles.h"
#include "pots.h"
#include "pulls.h"
#include "reels.h"
#include "tags.h"
#include "trucks.h"
#include "wires.h"
#include "work.h"
#include "company.h"
#include "towers.h"
#include "yard.h"
#include "off.h"
#include "game/build.h"
#include <windows.h>
#include <algorithm>
#include <map>
#include <string>

using namespace host;
constexpr unsigned SETTLED = 75;                                   // ticks after which everything on a map lies where it lies
static bool on = false, joined = false;

static void OpenMap(uintptr_t s, const std::string& map, const std::string& save) {
    site = s; ticks = 0;
    const float cell = game::CellSize(site);
    land.cell = cell > 0 ? cell : .25f;
    yard::Open();
    keep::Open(map, save);
}
static void CloseMap() {
    keep::Close();
    if (site) { towers::Close(); poles::Close(); }
    plan::Close();
    crew::Close();
    site = 0;
}
// How long one round of ours takes, in the log every ten seconds when the setting for it is on
struct Clock {
    const char* of; double sum = 0, most = 0; int n = 0; LARGE_INTEGER from{}, lap{};
    std::map<std::string, double> parts;                           // the longest each took in one round
    static double Since(LARGE_INTEGER then) { LARGE_INTEGER to, per; QueryPerformanceCounter(&to); QueryPerformanceFrequency(&per); return 1000. * (double)(to.QuadPart - then.QuadPart) / (double)per.QuadPart; }
    void Start() { QueryPerformanceCounter(&from); lap = from; }
    void Lap(const char* part) { double& longest = parts[part]; longest = std::max(longest, Since(lap)); QueryPerformanceCounter(&lap); }
    void Stop() {
        const double ms = Since(from);
        sum += ms; most = std::max(most, ms);
        if (++n < 600) return;
        std::string slow;
        for (const auto& [part, longest] : parts) if (longest > .3) slow += Says(", %s %.1f", part.c_str(), longest);
        if (trucks::Traces()) ml->Log(MOD, "%s: %.3f ms on average, %.3f at most%s", of, sum / n, most, slow.c_str());
        sum = most = 0; n = 0; parts.clear();
    }
};
static Clock tick_clock{ "tick" }, draw_clock{ "draw" };
static void Tick(uintptr_t s) {
    static uintptr_t was = 0;
    static std::string file;
    static unsigned n = 0;
    if (!on) return;
    if (!joined) {
        joined = true;
        if (!Join()) { ml->Log(MOD, "off: it needs the mod Hand Tools"); ml->Toast("Lines & Power is off: it needs the mod Hand Tools"); on = false; api::Offer(false); return; }
        goods::Join();
        keep::Join();
        company::Join();
    }
    if (ml->Session(nullptr)) {                                    // the players' maps would drift apart
        static bool said = false;
        if (!said) { ml->Log(MOD, "it does nothing in multiplayer"); ml->Toast("Lines & Power does nothing in multiplayer"); }
        said = true; site = 0; was = 0;
        keep::Close();
        plan::Close();
        return;
    }
    if (std::string f, save, title; s != was || n++ % 30 == 0) {
        if (!game::SiteFiles(s, &f, &save, &title)) f.clear();
        if (s != was || f != file) {
            CloseMap();
            was = s; file = f;
            if (!f.empty()) OpenMap(s, f, save);
        }
    }
    if (!site) return;
    ticks++;
    tick_clock.Start();
    Look();
    tags::Tick();
    poles::Tick();
    towers::Tick();
    pots::Tick();
    if (ticks < SETTLED) { loads::Wait(); return; }
    static constexpr struct { const char* of; void (*tick)(); } PARTS[] = {
        { "bucket", bucket::Tick }, { "trucks", trucks::Tick }, { "loads", loads::Tick }, { "reels", reels::Tick }, { "flatbeds", towers::Loads }, { "yard", yard::Tick }, { "plants", plants::Tick }, { "pulls", pulls::Tick }, { "wires", wires::Tick }, { "cables", cables::Tick },
        { "mains", mains::Tick }, { "lamps", lamps::Tick }, { "jobs", jobs::Tick }, { "plan", plan::Tick }, { "goods", goods::Tick }, { "work", work::Tick }, { "crew", crew::Tick } };
    tick_clock.Lap("ground");
    for (const auto& part : PARTS) { part.tick(); tick_clock.Lap(part.of); }
    keep::Tick(s); tick_clock.Lap("keep");
    tick_clock.Stop();
    api::Tick();                                                   // last: it calls other mods, and they may change anything
}
static void Draw(uintptr_t s) {
    if (!on || !site || s != site || ticks < SETTLED) return;
    draw_clock.Start();
    trucks::Draw();
    loads::Draw();
    bucket::Draw();
    fit::Draw();
    reels::Draw();
    pulls::Draw();
    wires::Draw();
    pots::Draw();
    cables::Draw();
    mains::Draw();
    meters::Draw();
    lamps::Draw();
    plants::Draw();
    draw_clock.Stop();
}

BOOL WINAPI DllMain(HINSTANCE h, DWORD why, LPVOID) {
    if (why != DLL_PROCESS_ATTACH) return TRUE;
    DisableThreadLibraryCalls(h);
    const MLApi* api = MLBind();
    if (!api) return TRUE;
    if (api->version < 5) { api->Log(MOD, "off: it needs Dirt Town Mod Loader 4.0 or newer"); return TRUE; }
    wchar_t at[MAX_PATH] = L"";
    GetModuleFileNameW(h, at, MAX_PATH);
    if (wchar_t* cut = wcsrchr(at, L'\\')) cut[1] = 0;
    char u[MAX_PATH * 3] = "";
    WideCharToMultiByte(CP_UTF8, 0, at, -1, u, sizeof u, nullptr, nullptr);
    folder = u;
    for (char& c : folder) if (c == '\\') c = '/';
    ml = api;
    if (!game::Init(api, MOD, Draw)) { off::Say(api, MOD, "Lines & Power", FindBuild(api->game_id)); return TRUE; }
    if (!machine::Init(api, MOD)) { ml->Log(MOD, "off: the trucks cannot be reached in this version of the game"); off::Say(api, MOD, "Lines & Power", false); return TRUE; }
    if (!ml->Subscribe(MOD, ML_TICK, (void*)&Tick)) { ml->Log(MOD, "off: the loader does not call it"); return TRUE; }
    on = true;
    api::Offer(true);
    ml->Log(MOD, "ready");
    return TRUE;
}
