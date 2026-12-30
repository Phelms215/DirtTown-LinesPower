#include "poles.h"
#include "game/hold.h"
#include "host.h"
#include "setdown.h"
#include "tags.h"
#include <algorithm>
#include <cmath>
#include <cstring>

using namespace host;
namespace poles {
constexpr float KG = 450, DAMP = .35f;                             // as lp_pole.toml has them; the damping of its turning
static std::vector<Pole> all;

std::vector<Pole>& All() { return all; }
Pole* Of(uint32_t id) { for (Pole& p : all) if (p.id == id) return &p; return nullptr; }
Pole* Near(double x, double z, double within) {
    Pole* best = nullptr;
    for (Pole& p : all) if (const double d = std::hypot(p.at[0] - x, p.at[2] - z); d < within) { within = d; best = &p; }
    return best;
}
static std::vector<uint32_t> half;
static std::vector<Stood> stood;
void Open(const std::vector<uint32_t>& was, std::vector<Stood> firm) { all.clear(); half = was; stood = std::move(firm); game::ForgetHeld(); }
void Close() { all.clear(); game::ForgetHeld(); }

static void Find() {
    std::vector<Pole> now;
    for (const tags::Thing& t : tags::All()) {
        if (t.item != "lp_pole") continue;
        const auto was = std::find_if(all.begin(), all.end(), [&](const Pole& p) { return p.id == t.id; });
        Pole p;
        if (was != all.end()) p = *was;
        p.m = t.m; p.id = t.id;
        now.push_back(p);
    }
    all = std::move(now);
}
static bool Read(Pole& p, pole::Lie* l) {                          // where it is just now
    machine::Part b;
    double top[3];
    if (!World(p.m, host::At("pole", "butt"), p.at, &b) || !World(p.m, host::At("pole", "top"), top)) return false;
    for (int k = 0; k < 3; k++) { p.up[k] = b.forward[k]; p.front[k] = b.up[k]; l->foot[k] = p.at[k]; l->up[k] = p.up[k]; }
    const double* end[2] = { p.at, top };
    l->speed = 0;
    for (int e = 0; e < 2; e++) {
        l->speed = std::max(l->speed, 60 * std::hypot(end[e][0] - p.was[e][0], end[e][1] - p.was[e][1], end[e][2] - p.was[e][2]));
        memcpy(p.was[e], end[e], sizeof p.was[e]);
    }
    return true;
}
constexpr double MASS[3] = { 0, .175, 0 };
static bool Again(Pole& p) {                                       // true: it is not back up yet
    const auto s = std::find_if(stood.begin(), stood.end(), [&](const Stood& k) { return k.id == p.id; });
    if (s == stood.end()) return false;
    double off = 0;
    for (int k = 0; k < 3; k++) off = std::max({ off, std::fabs(p.at[k] - s->at[k]), std::fabs(p.up[k] - s->up[k]) * 2, std::fabs(p.front[k] - s->front[k]) });
    if (off < .01 || ticks > 240) {                                // exactly: a little further over, and the ground would not take it any more
        if (off >= .01) ml->Log(MOD, "pole %u could not be put up again, it is %.2f off", p.id, off);
        stood.erase(s);
        return false;
    }
    const Point& butt = host::At("pole", "butt");
    setdown::Place to{};
    for (int k = 0; k < 3; k++) { to.axis[1][k] = s->front[k]; to.axis[2][k] = s->up[k]; to.axis[0][k] = s->front[(k + 1) % 3] * s->up[(k + 2) % 3] - s->front[(k + 2) % 3] * s->up[(k + 1) % 3]; }
    for (int k = 0; k < 3; k++) to.at[k] = s->at[k] - to.axis[0][k] * butt.at[0] - to.axis[1][k] * butt.at[1] - to.axis[2][k] * butt.at[2];
    game::LetGo(p.m);
    if (setdown::Put(p.m, MASS, KG, DAMP, to) && off > .3) ml->Log(MOD, "pole %u had come down while the mod was off: it stands again", p.id);
    return true;
}
static bool Keep(Pole& p) {
    machine::Part b;
    double mid[3];
    const double middle[3] = { 0, .175, 0 };
    if (!machine::Body(p.m, "thing", &b)) return false;
    machine::Place(b, middle, mid);
    if (game::Hold(site, p.m, mid, KG, DAMP)) return true;
    p.state.firm = p.state.grip = false; p.state.still = 0;
    return false;
}
bool Grip(Pole& p) {
    const bool was = p.state.grip || p.state.firm;
    return p.state.Grip(p.look) && (was || Keep(p));
}
void Knock(const double at[3], double lost) {
    Pole* p = Near(at[0], at[2], 1.2);
    if (!p || !p->state.Hit(lost)) return;
    game::LetGo(p->m);
    SayNear(p->at, "That knocked the pole loose");
}
void Tick() {
    static bool tracing = false;
    if (char s[16]; ticks % 60 == 0) tracing = ml->Setting(MOD, "write the trucks' state into the log", s, sizeof s) && s[0] == 'y';
    if (tracing && ticks % 60 == 0) for (const Pole& p : all) ml->Log(MOD, "pole %u butt %.2f %.2f %.2f lean %.1f firm %d grip %d in %d deep %.2f over %.2f", p.id, p.at[0], p.at[1], p.at[2], std::acos(std::clamp(p.up[1], -1., 1.)) * 180 / base::PI, p.state.firm, p.state.grip, p.look.in, p.look.deep, p.look.over);
    if (ticks % 15 == 0 || ticks < 60) Find();                     // at first at once: one that stood firm when the map was saved is kept before the ground pushes it
    game::KeepHeld(site);
    const pole::Ground high = [](double x, double z) { return (double)game::Ground(site, x, z); };
    for (size_t i = 0; i < all.size(); i++) {
        Pole& p = all[i];
        pole::Lie l;
        if (!Read(p, &l) || Again(p)) continue;
        if (p.state.firm ? (ticks + i) % 30 == 0 : (ticks + i) % 6 == 0 || !p.state.seen) p.look = pole::At(l, high);      // a firm one does not run away
        const bool first = !p.state.seen;
        if (const auto h = std::find(half.begin(), half.end(), p.id); h != half.end()) { half.erase(h); Grip(p); }
        switch (p.state.Tick(l, p.look)) {
            case pole::SAME: break;
            case pole::GRIPPED: Keep(p); break;
            case pole::FIRM: if (Keep(p) && !first) SayNear(p.at, Says("The pole stands firm, %.1f m in the ground", p.look.deep)); break;
            case pole::SLIPPED: game::LetGo(p.m); break;
            case pole::CAME_LOOSE: game::LetGo(p.m); SayNear(p.at, "The pole is loose: the ground round it is gone"); break;
        }
    }
    if (carried >= 0 || !foot) return;
    if (const Pole* p = Near(me[0], me[2], 2.6); p && !p->state.firm && p->look.in) Card("Wood pole", pole::Says(p->look, false));
}
}
