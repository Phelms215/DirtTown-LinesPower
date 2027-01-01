// Transformers on poles. A crane brings one up to its bracket, two bolts hold it there, a lead goes from it to one of the three wires, and
// its fuse is shut by hand. Until both bolts are in it is the hook that holds it
#pragma once
#include "goods.h"
#include <cstdint>
#include <vector>

namespace pots {
struct Pot {
    uint32_t id = 0, pole = 0;                                     // the transformer's own number, and that of its pole
    bool bolt[2] = {}, joined = false;                             // joined: its lead is clamped to a wire
    int wire = 0;                                                  // which of the three
    bool On() const { return bolt[0] && bolt[1]; }
};
void Open(const std::vector<Pot>& was);
const std::vector<Pot>& All();                                     // those with a bolt in them
bool Set(uint32_t id, uint32_t pole, int wire);                    // hangs it there, bolts and lead and all. wire below 0: no lead. false: not yet
const Pot* On(uint32_t pole);
const Pot* Of(uint32_t id);
void Tick();                                                       // also before the map has settled: what hung there is held at once
void Draw();
bool Drill(HandHeld* h, double* off);                              // off: how far one looks away from it, in radians. h null: only that
std::string Where(const double by[3], double within);              // what still keeps the one that hangs at a pole near here from its place. "": none hangs there
void Tells();                                                      // the same to whoever works the crane from its cab
bool Loosens();                                                    // the drill is at a tight bolt that may come out: its second key is for that then
bool Empty(bool pressed);                                          // its fuse, with empty hands
bool Low(const Pot& p, double at[3]);                              // where a cable is connected to it: on its pole, below it
// For a hired worker, by the same rules as by hand
bool Seat(uint32_t pole, double eye[3], double bolt[2][3]);        // where the eye and the bolts of one are, once it hangs there. false: no such pole
bool Could(uint32_t id, uint32_t pole);                            // it hangs at its bracket on the hook, and a bolt would go in
bool Bolt(uint32_t id, uint32_t pole, int i);
bool Lead(uint32_t pole, bool clamp);                              // its lead is still off, a wire is up there, and it is not live. clamp: then it is on
}
