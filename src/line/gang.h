// What a hired worker does with a line truck: sets planned poles, hangs insulators and transformers, or works along with the player. They go by what
// the player goes by: the truck stands on its legs, its auger drills the hole, a chain holds the load, and each insulator comes out of a box.
// No calls into the game: test/gang.cpp has a made-up site with trucks, poles and transformers on it.
#pragma once
#include "reach.h"
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace gang {
using reach::V;                                                    // here in the world
struct Truck {
    const boom::Rig* rig = nullptr;
    boom::Read read;
    bool bears = false, stowed = true, still = true, auger = false, spins = false;      // on its legs; the auger hangs out
    V at{}, left{ 1, 0, 0 }, up{ 0, 1, 0 }, ahead{ 0, 0, 1 };      // its chassis
    bool theirs = false;                                           // the player moves its levers just now
    V In(const V& world) const;                                    // as the truck sees it
};
struct Hole { uint32_t id = 0; V at{}; double yaw = 0, deep = 0; uint32_t pole = 0; bool firm = false; };      // a planned pole. at: on the ground. deep: what is dug. pole: which stands in it
enum Sort { POLE, POT, BUNDLE, OTHER };                            // BUNDLE: poles in their straps
struct Load { uint32_t id = 0; Sort sort = OTHER; std::string title; V eye{}, at{}; bool ready = false, low = false; double yaw = 0; };      // eye: where the chain goes now. ready: it lies there, and nothing holds it. low: on the ground. yaw: along which it lies
struct Stand { bool there = false, in = false, firm = false; V foot{}, up{ 0, 1, 0 }; double yaw = 0, deep = 0; };      // a pole as it is now
struct Arm {                                                       // what a pole that stands carries, and what it should
    uint32_t pole = 0; double yaw = 0;                             // its front: there hangs the transformer
    V foot{}, pin[3]; int state[3] = {};                           // 0 empty, 1 loose, 2 tight
    bool pins = false, pot = false;                                // wanted there by the plan
    uint32_t has = 0;                                              // the transformer that hangs on it, with a bolt or two
    V eye{}, bolt[2]; bool tight[2] = {};                          // where the eye and the bolts of one are, once it is in its place
};
struct Pointed { bool on = false; V at{}; uint32_t load = 0, pole = 0; };      // what the player looks at
enum { GOES, WAITS, THERE, FAILED };
struct Site {
    virtual ~Site() = default;
    virtual bool Look(Truck* t) = 0;                               // false: it is gone
    virtual void Pull(const boom::Wish& w, bool fills) = 0;        // its levers, for this tick. fills: push the dirt back in
    virtual bool Point(reach::What what, V* at) = 0;               // where that is now
    virtual bool Go(double x, double z, double to) = 0;            // drive there
    virtual int Going(std::string* why) = 0;
    virtual void Stand(const V& at, double yaw, bool floats) = 0;  // the worker is out of the cab
    virtual void Leave() = 0;
    virtual void Say(const std::string& s) = 0;
    virtual double Ground(double x, double z) = 0;
    virtual bool Near(const V& at, double within) = 0;             // the player is that near
    virtual V Player() = 0;
    virtual Pointed Points() = 0;
    virtual uint32_t Hung(double* newtons) = 0;                    // what is chained to the truck's hook. 0: nothing
    virtual bool Chain(uint32_t load) = 0;
    virtual bool Unchain() = 0;                                    // false: it is not slack
    virtual void Guide(uint32_t load, const V& to, double yaw) = 0;      // a hand on what hangs
    virtual std::vector<Hole> Holes() = 0;
    virtual std::vector<Load> Loads() = 0;
    virtual gang::Stand Pole(uint32_t id) = 0;
    virtual std::vector<Arm> Arms() = 0;
    virtual bool Drill(bool up) = 0;                               // one hangs on the bucket. up false: or lies near the truck
    virtual int Insulators(bool up) = 0;                           // in the bag on the bucket, or in that and the boxes near the truck
    virtual bool Stock(std::string* why) = 0;                      // hangs drill and bag on the bucket and fills the bag
    virtual bool TakeInsulator() = 0;                              // out of the bag
    virtual bool Cutters() = 0;                                    // there are some at hand
    virtual bool Cut(uint32_t bundle) = 0;                         // its straps
    virtual void Pin(uint32_t pole, int i, int state) = 0;
    virtual bool Fits(uint32_t pot, uint32_t pole) = 0;            // it may be bolted on
    virtual bool Bolt(uint32_t pot, uint32_t pole, int i) = 0;
    virtual bool Lead(uint32_t pole, bool clamp) = 0;              // its lead can be clamped to a wire that is up and not live. clamp: do it
};
struct Line { int choice; std::string text; };

class Gang {
public:
    explicit Gang(double p) : pace(p) {}
    virtual ~Gang() = default;
    void Step(double dt, Site& s);
    virtual std::vector<Line> Orders(Site&) { return {}; }
    virtual void Told(int, Site&) {}
    virtual std::string Keep() const = 0;
    bool over = false, paid = true;
    std::string doing = "gets in", ended;                          // ended: for the player, once it is over
protected:
    enum Done { BUSY, DONE, NO };                                  // NO: why says why not
    struct Aim { reach::What what; V at; double least = 0, hoist = .5, turn = -999; };
    virtual void Work(double dt, Site& s) = 0;
    void To(int next) { step = next; clock = 0; moving = false; pressed = 0; }
    void End(const std::string& text) { over = true; ended = text; }
    bool Reaches(const Aim& a) const;
    // Each is called every tick until it is not BUSY any more
    Done Park(Site& s, const V& round, double toward, const std::function<std::vector<Aim>(const V& truck)>& aims);      // toward: the side to stand on, NaN: any
    Done Legs(Site& s);
    Done Home(Site& s);                                            // the boom stowed and the legs up
    Done Move(Site& s, const Aim& a, bool rough = false);
    Done Hands(Site& s, const V& at, double seconds);              // the worker gets out and does something there
    Done Aloft(Site& s, const V& at, double seconds);              // the same from the bucket
    Done Hook(Site& s, uint32_t load, const V& eye);               // the hook over its eye, and the chain on
    Done Open(Site& s);                                            // the hook lets go of what stands by itself
    void Give(Site& s, boom::Wish w, bool fills = false);
    double Arm(Site& s, const V& at) const;                        // m from the shoulders of whoever stands in the bucket
    Truck t; double pace, clock = 0, rests = 0; int step = 0;      // rests: s since the player let go of the levers
    std::string why;
private:
    void Solve(Site& s, const Aim& a);
    bool moving = false, can = false, asked = false, home = false; Aim aim{}; reach::Pose to{}; V fix{}; int tries = 0, pressed = 0, part = 0; double stuck = 0, stood = 0; reach::Pose was{};
    std::vector<V> places; size_t place = 0; bool parking = false;
};
struct Poles : Gang { using Gang::Gang; void Work(double dt, Site& s) override; std::string Keep() const override { return "poles"; } int set = 0;
private: Hole hole; uint32_t pole = 0; double off_x = 0, off_z = 0, best = 0, since = 0; std::vector<uint32_t> skip; bool bad = false; V aim_{}; int lifts = 0; Load pack; bool Packs(Site& s); void Bundle(Site& s); void Pass(Site& s, const std::string& text); };
struct Gear : Gang { using Gang::Gang; void Work(double dt, Site& s) override; std::string Keep() const override { return "gear"; } int pins = 0, pots = 0;
private: gang::Arm arm; uint32_t pot = 0; V up_{}; double turn_ = 0, down_ = 0; std::vector<uint32_t> skip; void Pass(Site& s, const std::string& text); void Now(Site& s); };
struct With : Gang {
    With(double p, const V& at, uint32_t id) : Gang(p), goal(at), pole(id) {}
    void Work(double dt, Site& s) override; std::vector<Line> Orders(Site& s) override; void Told(int choice, Site& s) override; std::string Keep() const override;
private:
    V goal, spot{}; uint32_t pole, load = 0; bool up = false; const gang::Arm* At(Site& s, uint32_t id); std::vector<gang::Arm> arms; V away_{}; double turn_ = -999, pressing_ = 0; bool low_ = false, alone_ = false; int looks_ = 0; void Ready(Site& s, const std::string& text);
};
V Spot(const Arm& a, const V& truck);                              // where a bucket's floor goes for its insulators
bool Sets(Site& s, std::string* why);                              // there is a planned pole to set, and one that lies ready for it
bool Hangs(const boom::Rig& r, Site& s, std::string* why);         // the same of insulators and transformers
std::unique_ptr<Gang> Again(const std::string& kept, double pace);      // as Keep wrote it. Null: it makes no sense
constexpr double FAR_POLE = 20, ROUND = 120, HOLE = 1.86;          // m a pole may lie from its hole; round the truck it looks for work; deep
}
