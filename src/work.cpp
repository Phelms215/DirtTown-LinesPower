#include "work.h"
#include "bucket.h"
#include "cables.h"
#include "fit.h"
#include "lamps.h"
#include "loads.h"
#include "mains.h"
#include "meters.h"
#include "pots.h"
#include "pulls.h"
#include "reels.h"
#include "splices.h"
#include "towers.h"
#include "wires.h"
#include <algorithm>
#include <cmath>

using namespace host;
namespace work {
constexpr unsigned MOMENT = 12;                                    // ticks
static unsigned since = 0, last = 0, touched = 0;
static int held_kind = -1;
static uint32_t spot = 0;
static double done = 0;

bool Ready() { return ticks - since >= MOMENT; }
void Changed() { since = ticks; done = 0; }
void Open() { loads::Open(); since = last = touched = 0; held_kind = -1; spot = 0; done = 0; }
void LetGo() { since = ticks; done = 0; }
double Far(const double p[3]) { return std::hypot(p[0] - me[0], p[1] - me[1] - .35, p[2] - me[2]); }
double Off(const double p[3]) {
    const double d[3] = { p[0] - me[0], p[1] - me[1] - .55, p[2] - me[2] }, l = std::max(.05, std::hypot(d[0], d[1], d[2])), c = std::cos(look);
    return std::acos(std::clamp((d[0] * ahead[0] * c + d[1] * std::sin(look) + d[2] * ahead[1] * c) / l, -1., 1.));
}
bool Takes(uint32_t what, double seconds, bool held) {
    if (what != spot) { spot = what; done = 0; }
    touched = ticks;
    done = held ? done + 1 / (60 * seconds) : std::max(0., done - 1 / 30.);
    if (done < 1) return false;
    done = 0; since = ticks;
    return true;
}
double Share() { return done; }

void Held(const goods::Thing& t, HandHeld* h) {
    if (ticks - last > 2 || t.kind != held_kind) since = ticks;
    last = ticks; held_kind = t.kind;
    const bool ready = Ready();
    if (!ready) h->work_pressed = h->work_held = 0;
    if (smooth_pressed && ready && (bucket::Aboard() || bucket::Near() || (bucket::Over() && t.kind != goods::DRILL && t.kind != goods::GUIDE && t.kind != goods::GUIDE_OUT)) && !(t.kind == goods::DRILL && pots::Loosens())) { bucket::Climb(); return; }
    if (t.kind == goods::WIRE_END && wires::Holds()) { wires::Held(h); return; }
    if (t.kind == goods::GUIDE || t.kind == goods::GUIDE_OUT || t.kind == goods::GUIDE_END || t.kind == goods::WIRE_END) {
        if (!pulls::Held(t, h) && ticks - since > 90) goods::UseUp();      // a line that is not there any more
        return;
    }
    if (bucket::Aboard() && bucket::Hangs(t, h->work_pressed != 0)) return;      // who looks down at a hook on the rim means the hook
    if (cables::Held(t, h) || meters::Held(t, h) || lamps::Held(t, h) || fit::Held(t, h)) return;
    if (t.kind == goods::CUTTERS && (wires::Cutters(h) || reels::Cutters(h) || splices::Cutters(h))) return;
    if (t.kind == goods::SPLICE && splices::Held(h)) return;
    if (bucket::Hangs(t, h->work_pressed != 0)) return;
    if (t.kind == goods::REMOTE) { bucket::Remote(h); return; }
    fit::Idle(t);
}
void Tick() {
    if (ticks - touched > 1) done = std::max(0., done - 1 / 30.);
    static bool full = false;
    if (full != (carried >= 0)) since = ticks;
    full = carried >= 0;
    if (!foot) pots::Tells();
    if (!foot || full || window) return;
    const bool pressed = work_pressed && Ready(), other = smooth_pressed && Ready();
    const bool held = work_held && Ready();
    if (held && loads::Holding() && loads::Empty(false, false, true)) return;      // the hands are on it: whatever else one looks at while one turns has to wait
    if (look < -.4 && !bucket::Aboard() && (pulls::Empty(pressed, false, held) || wires::Empty(pressed, held))) {      // what lies at one's feet, when one looks there
        if (other && bucket::Near()) bucket::Climb();
        return;
    }
    if (bucket::Takes(pressed, other)) return;
    if (loads::Empty(pressed, other && !bucket::Near(), held)) { if (other && bucket::Near()) bucket::Climb(); return; }
    if (other && (bucket::Aboard() || bucket::Near())) { bucket::Climb(); return; }
    if (pulls::Empty(pressed, other, held) || wires::Empty(pressed, held) || reels::Empty(held) || pots::Empty(pressed) || cables::Empty(held) || meters::Empty(pressed, held, smooth_held && Ready()) || lamps::Empty(pressed, other, smooth_held && Ready()) || mains::Empty(pressed, held)) return;
    if (fit::Empty(pressed)) return;
    if (towers::Tells()) { if (other && bucket::Over()) bucket::Climb(); return; }
    if (wires::Tells()) { if (other && bucket::Over()) bucket::Climb(); return; }
    if (other && bucket::Over()) bucket::Climb();                  // it says why not
    if (const trucks::Truck* t = bucket::Aboard()) Card(t->rig->crane ? "Bucket and crane truck" : "Bucket", t->boom.Bears() ? t->boom.Slow() ? "Its levers work slow and careful now" : "You work its levers from here" : "It has to stand on its legs before the boom moves", nullptr, "Climb out", bucket::Keys(*t).c_str());
    else if (bucket::Near()) Card("Bucket", "It is low enough", nullptr, "Climb in");
    else if (bucket::Over()) Card("Bucket", "It hangs too high to climb in", nullptr, nullptr, "Let it down from the cab, or with the remote control");
}
}
