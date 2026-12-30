// Lines & Power: poles that stand in real holes, wire that is pulled over them, transformers, and who has power from all of it
#include "api.h"
#include "bucket.h"
#include "cables.h"
#include "fit.h"
#include "host.h"
#include "jobs.h"
#include "keep.h"
#include "loads.h"
#include "mains.h"
#include "plan.h"
#include "poles.h"
#include "pots.h"
#include "pulls.h"
#include "reels.h"
#include "tags.h"
#include "trucks.h"
#include "wires.h"
#include "work.h"
#include "company.h"
#include <windows.h>
#include <algorithm>

using namespace host;
constexpr unsigned SETTLED = 75;                                   // ticks after which everything on a map lies where it lies
static bool on = false, joined = false;

static void OpenMap(uintptr_t s, const std::string& map, const std::string& save) {
    site = s; ticks = 0;
    const float cell = game::CellSize(site);
    land.cell = cell > 0 ? cell : .25f;
    keep::Open(map, save);
}
static void CloseMap() {
    keep::Close();
    if (site) poles::Close();
    plan::Close();
    site = 0;
}
// How long one round of ours takes, in the log every ten seconds when the setting for it is on
struct Clock {
    const char* of; double sum = 0, most = 0; int n = 0; LARGE_INTEGER from{};
    void Start() { QueryPerformanceCounter(&from); }
    void Stop() {
        LARGE_INTEGER to, per; QueryPerformanceCounter(&to); QueryPerformanceFrequency(&per);
        const double ms = 1000. * (double)(to.QuadPart - from.QuadPart) / (double)per.QuadPart;
        sum += ms; most = std::max(most, ms);
        if (++n < 600) return;
        if (trucks::Traces()) ml->Log(MOD, "%s: %.3f ms on average, %.3f at most", of, sum / n, most);
        sum = most = 0; n = 0;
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
        if (!Join()) { ml->Log(MOD, "off: it needs the mod Hand Tools"); on = false; api::Offer(false); return; }
        goods::Join();
        keep::Join();
        company::Join();
    }
    if (ml->Session(nullptr)) {                                    // the players' maps would drift apart
        static bool said = false;
        if (!said) ml->Log(MOD, "it does nothing in multiplayer");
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
    pots::Tick();
    if (ticks < SETTLED) { loads::Wait(); return; }
    bucket::Tick();
    trucks::Tick();
    loads::Tick();
    reels::Tick();
    pulls::Tick();
    wires::Tick();
    cables::Tick();
    mains::Tick();
    jobs::Tick();
    plan::Tick();
    goods::Tick();
    work::Tick();
    keep::Tick(s);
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
    if (!game::Init(api, MOD, Draw)) return TRUE;
    if (!machine::Init(api, MOD)) { ml->Log(MOD, "off: the trucks cannot be reached in this version of the game"); return TRUE; }
    if (!ml->Subscribe(MOD, ML_TICK, (void*)&Tick)) { ml->Log(MOD, "off: the loader does not call it"); return TRUE; }
    on = true;
    api::Offer(true);
    ml->Log(MOD, "ready");
    return TRUE;
}
