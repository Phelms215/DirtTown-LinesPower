// Builder SDK. This one header is all a code mod needs.
//
// Builder takes the walls, floors and roofs of a plan apart into the pieces they are built from: studs, plates, rafters, sheets, doors. The player
// carries each to its place, sets it there and nails it. With this header your mod can
//   - see every piece there is to set, where it goes, what has to be in before it, and where its nails go
//   - set one and nail it, as a worker of yours would
//   - put lumber and sheets down on the ground, and see what is in the player's tool belt
//
// Call BuilderBind() from your first tick, not from DllMain. It returns null when Builder is not installed, or is off.
// Call everything here from the game's main thread.
#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define BUILDER_API 2

typedef struct BuilderPiece {
    char kind[16];       // "2x4", "2x6", "2x8", "2x10", "2x12", "osb", "drywall", "shingles", "door", "window", "garage", "box_wall", "outlet", "wire" and so on: docs/sdk.md has them all
    double at[3];        // its middle, meters on the map
    float x[3], y[3], z[3];      // its axes: how thick, how wide, how long it runs
    float thick, wide, lng;      // meters. Lumber and sheets are cut to this
    uint32_t plan;       // the piece of the plan it belongs to: Planner's id
    int in;              // 1: it is set
    int ready;           // 1: all that has to be in before it is in
    int nails, driven;   // how many it takes, and how many are in
} BuilderPiece;

// One thing of the trades: an outlet, a lamp, a breaker box, a sink
typedef struct BuilderThing {
    char kind[32];       // "outlet", "light.shop", "panel"
    uint32_t plan;
    double at[3];
    int in;              // 1: it is in and fastened
    int on;              // 1: it is switched on
    int works;           // 1: all it takes gets to it. What it takes comes from outside through what the player has put in
    char why[96];        // works is 0: what is missing, in a sentence for the player
} BuilderThing;

typedef struct BuilderApi {
    int version;         // the one Builder has: ask it before you use what came later
    unsigned (*Changes)(void);                                    // goes up when a piece is set, nailed or taken off, and when the plan changes: indexes count only until then
    int (*Pieces)(BuilderPiece* out, int most);                   // everything of the plan. Returns how many there are
    int (*Set)(int index);                                        // sets it, without taking any lumber from anybody. 0: something else has to be in first, or it is in
    int (*Drive)(int index);                                      // drives its next nail. 0: it is not set, or all are in
    int (*TakeOff)(int index);                                    // takes it off again, it is gone. 0: something rests on it
    // Puts a loose one on the ground, uncut when wide and lng are 0. 0: there is no such kind
    int (*Put)(const char* kind, double wide, double lng, const double at[3], float yaw);
    void (*Belt)(int* nails, int* screws);
    void (*Give)(int nails, int screws);                          // into the belt. Below 0 takes some out

    // ---- since version 2
    int (*Things)(BuilderThing* out, int most);                   // every one on the plan. Returns how many there are
    int (*Switch)(uint32_t plan, int on);                         // a switch, a breaker box, a valve, a faucet. 0: it is not in, or has nothing to switch
    int (*Drill)(int index);                                      // drills the next hole that this wire or pipe needs. 0: it needs none
} BuilderApi;

typedef const BuilderApi* (*BuilderGetFn)(int version);
#ifdef __cplusplus
}
#endif
#ifdef _WIN32
#include <windows.h>
static inline const BuilderApi* BuilderBind(void) {
    HMODULE h = GetModuleHandleA("dirttown_builder.dll");
    BuilderGetFn get = h ? (BuilderGetFn)(void*)GetProcAddress(h, "BuilderGet") : 0;
    return get ? get(1) : 0;
}
#endif
