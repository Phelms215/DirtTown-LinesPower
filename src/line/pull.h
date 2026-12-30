// Getting a power line up, as crews do. A light guide line is walked past the poles and laid in a roller on each. The heavy wire comes
// off its trailer and is coupled to it at the first pole. A winch at the far end draws it over all the rollers, then sets the sag, and
// the wire is clamped on every pole. Only then is it a line.
//
// Each such job is a Job, and any number go on side by side. No calls into the game: test/pull.cpp strings lines with it.
#pragma once
#include "../net/rope.h"
#include <cstdint>
#include <string>
#include <vector>

namespace pull {
using rope::V;
constexpr int GUIDE = 500;                                         // m of guide line on a reel
constexpr int COUPLED = 400;                                       // m of wire one can pull off the trailer by hand
constexpr double SAG_LOW = .00042, SAG_HIGH = .00072;              // m for each m x m of the span: between these it may be clamped
constexpr double SAG_LEAST = .00028, SAG_MOST = .0022;
constexpr double FULL = 2.1;                                       // m/s the winch draws with its lever all the way

// What there is on the map just now. Ids are the caller's, and never 0
struct Pole { uint32_t id; V roller; bool ready; };                // roller: where one goes on its crossarm. ready: it stands firm and has its insulators
struct Reel { uint32_t id; V mouth; double metres; };              // of heavy wire, and where that leaves it
struct Winch { uint32_t id; V tip; double lever; bool steady; };   // lever: 1 draws in, -1 lets out. steady: the truck stands on its legs, or has its brake on
struct World {
    std::vector<Pole> poles;
    std::vector<Reel> reels;
    std::vector<Winch> winches;
    const Pole* PoleOf(uint32_t id) const;
    const Reel* ReelOf(uint32_t id) const;
    const Winch* WinchOf(uint32_t id) const;
};

enum Stage { LAY, DRAW, SAG };
enum Grip { HOLDS, TIGHT, SLIPPED };
struct Strung { uint32_t a, b; double metres, sag; };              // one span that is up

// A line follows the hand that holds it. good: the last place it could be held at
Grip Follow(rope::Line& l, const V& hand, V* good);

struct Job {
    uint32_t id = 0;
    Stage stage = LAY;
    rope::Line guide, wire;                                        // while they are laid out; the wire only once its end is off the reel
    bool out = false, coupled = false;
    uint32_t reel = 0, winch = 0;                                  // 0: none yet
    rope::Through run;                                             // from the first draw on
    std::vector<uint32_t> poles;                                   // that it runs over, from then on
    std::vector<char> clamped;
    double sag = rope::Through::RUN, paid = 0, speed = 0;          // paid: m of wire that have left the reel
    std::string says, hint;                                        // for whoever works the winch
    V good{};                                                      // the last place a hand could hold it at

    // ---- by hand. A text is the reason why not, null: it is done
    void Begin(uint32_t pole, const V& knot);                      // the end of the guide line, tied to the first pole's foot
    bool Carry(double x, double z) { return guide.Carry(x, z); }   // the reel goes along. false: it is all off
    const char* Grab(bool heavy, int metre, const V& hand);
    Grip Hold(bool heavy, const V& hand);                          // each tick while one holds it
    void LetGo() { guide.Release(); wire.Release(); }
    bool Held() const;
    int Rollers() const;
    uint32_t First() const;                                        // the pole of the first roller. 0: none
    const char* Lay(const Pole& p);                                // what the hand holds, in a roller there
    const char* PullOff(const Reel& r, const V& hand);             // the wire's end, off the trailer
    const char* Couple(const Pole& p);
    const char* Hook(const Winch& w);                              // the guide line's far end
    const char* Clamp(size_t i, bool* all);                        // i: of poles
    const char* SetRight(size_t i);                                // the coupling, back into its roller
    std::vector<Strung> Spans() const;                             // once all of it is clamped

    // ---- by itself: the winch, and what goes away. Gives what everybody near should be told, or null
    const char* Tick(const World& w, double dt);
    const char* Missing(const World& w) const;                     // why the winch cannot draw yet
    const char* Drop(size_t i);                                    // a pole it runs over is gone: there it lies on the ground
    double Back() const { return paid; }                           // m that go back on the reel when the job is given up

    std::string Save() const;
    bool Load(const std::string& text);
};
}
