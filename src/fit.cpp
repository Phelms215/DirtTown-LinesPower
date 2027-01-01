#include "fit.h"
#include "poles.h"
#include "pots.h"
#include "work.h"
#include <algorithm>
#include <cmath>
#include <cstring>

using namespace host;
namespace fit {
constexpr double ARM = 1.8, FAR_OFF = 4, LIFT = .055;                          // m one reaches; m a loose insulator stands out of its hole
static All all;
static int insulator = -1;
void Open(const All& was) { all = was; insulator = Model("lp_insulator.mesh"); }
const All& Ons() { return all; }
bool Ready(uint32_t pole) { const auto i = all.find(pole); return i != all.end() && std::all_of(i->second.pin, i->second.pin + 3, [](int p) { return p == TIGHT; }); }
void Set(uint32_t pole, int pin, int state) { if (pin >= 0 && pin < 3) all[pole].pin[pin] = state; }
void Set(uint32_t pole, int state) { for (int& p : all[pole].pin) p = state; }

static const char* const PINS[3] = { "insulator_1", "insulator_2", "insulator_3" };
struct Spot { const poles::Pole* pole = nullptr; int pin = -1; double at[3] = {}; };
static Spot Find(int state, double arm = ARM) {                    // the hole one looks at, or the nearest one at hand
    static uint32_t on_pole = 0;                                   // it stays with the one it is at: two of them can be as near
    static int on_pin = 0, on_state = 0;
    static unsigned on_at = 0;
    Spot s;
    double best = 9;
    for (const poles::Pole& p : poles::All()) {
        if (std::hypot(p.at[0] - me[0], p.at[1] - me[1], p.at[2] - me[2]) > 14) continue;
        const auto on = all.find(p.id);
        for (int i = 0; i < 3; i++) {
            double at[3];
            if ((on == all.end() ? EMPTY : on->second.pin[i]) != state || !World(p.m, host::At("pole", PINS[i]), at)) continue;
            const double d = work::Far(at), a = work::Off(at);
            const bool same = arm <= ARM && ticks - on_at < 4 && on_pole == p.id && on_pin == i && on_state == state;
            const double score = d + a * .6 - (same ? .5 : 0);
            if (d > arm + (same ? .15 : 0) || a > 1.5 || score >= best) continue;
            best = score;
            s.pole = &p; s.pin = i; memcpy(s.at, at, sizeof at);
        }
    }
    if (s.pole && arm <= ARM) { on_pole = s.pole->id; on_pin = s.pin; on_state = state; on_at = ticks; }
    return s;
}
static void Reach(const HandHeld* h, const double tip[3], const double to[3], double turn) {      // the thing in the hands goes there
    float by[3];
    double d[3], l = 0;
    for (int k = 0; k < 3; k++) {
        d[k] = to[k] - (h->at.at[k] + h->at.x[k] * tip[0] + h->at.y[k] * tip[1] + h->at.z[k] * tip[2]);
        l += d[k] * d[k];
    }
    l = std::sqrt(l);
    for (int k = 0; k < 3; k++) by[k] = (float)(l > .8 ? d[k] * .8 / l : d[k]);
    goods::Shift(by, turn);
}
void Bore(HandHeld* h, const double nut[3]) {
    static double turn = 0;
    turn += .55;
    const double tip[3] = { 0, .067, .159 };
    Reach(h, tip, nut, turn);
}
static bool OutOfReach(const char* title, int state, const char* what) {      // one looks at it, but it is too far: the key must not do something else then
    const Spot s = Find(state, FAR_OFF);
    if (!s.pole || work::Off(s.at) > .45) return false;
    Card(title, what, nullptr, nullptr, "Bring the bucket closer");
    return true;
}
static bool Drill(HandHeld* h) {
    const Spot s = Find(LOOSE);
    if (double off; pots::Drill(nullptr, &off) && (!s.pole || off < work::Off(s.at))) return pots::Drill(h, nullptr);
    if (!s.pole) return pots::Drill(h, nullptr) || OutOfReach("Drill", LOOSE, "The loose insulator is out of reach");
    const bool on = h->work_held != 0;
    double nut[3];
    for (int k = 0; k < 3; k++) nut[k] = s.at[k] - s.pole->up[k] * .12;
    if (on) Bore(h, nut);
    const double done = work::Share();
    Card("Drill", done > 0 ? Says("Tightening the insulator, %.0f%%", done * 100) : "A loose insulator", "Hold to tighten it");
    if (work::Takes(s.pole->id * 8 + (uint32_t)s.pin, 1.4, on)) {
        all[s.pole->id].pin[s.pin] = TIGHT;
        if (Ready(s.pole->id)) ml->Toast("All three insulators are on");
    }
    return true;
}
static bool Insulator(HandHeld* h) {
    const Spot s = Find(EMPTY);
    if (!s.pole) return OutOfReach("Insulator", EMPTY, "The empty hole is out of reach");
    Card("Insulator", "An empty hole in the crossarm", "Set it in", nullptr, "Then tighten it with the drill");
    if (h->work_pressed) { all[s.pole->id].pin[s.pin] = LOOSE; goods::UseUp(); work::Changed(); }
    return true;
}
// Insulators go from the box into the bag, whichever of the two one holds
static bool Fill(const goods::Thing& t, HandHeld* h) {
    const bool bag = t.kind == goods::BAG;
    const goods::Thing other{ bag ? goods::BOX : goods::BAG, -1 };
    size_t rock;
    goods::Thing o;
    double at[3];
    if (!goods::Nearest(&other, 1, 2.4, &rock, &o, at)) return false;
    const int have = bag ? t.n : o.n, box = bag ? o.n : t.n, n = std::min(goods::FULL - have, box);
    if (n <= 0) return false;
    Card(goods::Title(t).c_str(), bag ? Says("The box beside you has %d", box) : "The bag lies beside you", bag ? "Fill the bag" : "Fill the bag from it");
    if (!h->work_pressed) return true;
    if (!game::RemoveRock(site, rock)) return true;
    const goods::Thing full{ goods::BAG, have + n }, left{ goods::BOX, box - n };
    const double low[3] = { at[0], at[1] - .15, at[2] };
    if (bag) { goods::Swap(full); if (left.n > 0) goods::Put(left, low, yaw); }
    else { goods::Put(full, low, yaw); if (left.n > 0) goods::Swap(left); else goods::UseUp(); }
    work::Changed();
    return true;
}
bool Held(const goods::Thing& t, HandHeld* h) {
    switch (t.kind) {
    case goods::DRILL: return Drill(h);
    case goods::INSULATOR: return Insulator(h);
    case goods::BAG: case goods::BOX: return Fill(t, h);
    default: return false;
    }
}
void Idle(const goods::Thing& t) {
    const char* s = nullptr;
    switch (t.kind) {
    case goods::DRILL: s = Find(LOOSE, FAR_OFF).pole ? "The loose insulator is out of reach. Bring the bucket closer" : "It tightens insulators and bolts on transformers"; break;
    case goods::INSULATOR: s = Find(EMPTY, FAR_OFF).pole ? "The empty hole is out of reach. Bring the bucket closer" : "It goes in a hole of a pole's crossarm"; break;
    case goods::BAG: s = t.n ? "Hang it on a bucket and take them out up there" : "Fill it from a box of insulators"; break;
    case goods::BOX: s = "Fill the bag from it"; break;
    case goods::CUTTERS: s = "They cut wire on a pole or on the ground, and the straps of a bundle"; break;
    case goods::SPLICE: s = "It joins two loose ends of wire, or puts a piece from a wire trailer on one. Go to a loose end"; break;
    default: return;
    }
    Card(goods::Title(t).c_str(), s);
}
bool Empty(bool pressed) {
    const goods::Thing boxes[] = { { goods::BOX, -1 }, { goods::BAG, -1 } };
    size_t rock;
    goods::Thing o;
    double at[3];
    if (const Spot s = Find(LOOSE); s.pole) {
        Card("Insulator", "It is still loose", "Take it out again", nullptr, "Tighten it with the drill");
        if (pressed && goods::TakeUp({ goods::INSULATOR, 0 })) { all[s.pole->id].pin[s.pin] = EMPTY; work::Changed(); }
        return true;
    }
    if (!goods::Nearest(boxes, 2, 1.5, &rock, &o, at) || o.n < 1) return false;
    Card(goods::Title(o).c_str(), "It lies beside you", "Take an insulator out", nullptr, "Or pick all of it up");
    if (!pressed || !game::RemoveRock(site, rock)) return true;
    const double low[3] = { at[0], at[1] - .15, at[2] };
    if (o.kind == goods::BAG || o.n > 1) goods::Put({ o.kind, o.n - 1 }, low, yaw);
    goods::Swap({ goods::INSULATOR, 0 });
    work::Changed();
    return true;
}
void Draw() {
    for (const poles::Pole& p : poles::All()) {
        const auto on = all.find(p.id);
        if (on == all.end() || std::hypot(p.at[0] - me[0], p.at[2] - me[2]) > 300) continue;
        for (int i = 0; i < 3; i++) {
            machine::Part b;
            double at[3];
            if (on->second.pin[i] == EMPTY || !World(p.m, host::At("pole", PINS[i]), at, &b)) continue;
            Pose q{};
            const double up = on->second.pin[i] == LOOSE ? LIFT : 0;
            for (int k = 0; k < 3; k++) { q.x[k] = b.left[k]; q.y[k] = b.forward[k]; q.z[k] = -b.up[k]; q.at[k] = at[k] + b.forward[k] * up; }
            q.at[3] = q.at[2];
            game::Draw(site, insulator, q);
        }
    }
}
}
