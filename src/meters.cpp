#include "meters.h"
#include "cables.h"
#include "mains.h"
#include "net/hookups.h"
#include "plan.h"
#include "work.h"
#include <algorithm>
#include <cctype>
#include <cmath>

using namespace host;
using mounts::Mount;
using mounts::Next;
using mounts::Part;
using mounts::Place;
using rope::V;
namespace meters {
constexpr double REACH = 2.6, WALL = 3.2;                          // m one reaches to where a part goes; and to a wall one looks at
static mounts::Book book;
static int models[mounts::PARTS], pipe = -1, cap = -1, strap = -1, bolt = -1, lever = -1, cage = -1;
static struct Ghost { bool on = false; mounts::Sort sort = mounts::HOUSE; Place at; Part part = mounts::PARTS; unsigned when = 0; } ghost;      // where the part in the hands would go

void Open(const base::Data& d) {
    static const char* const FILES[] = { "lp_wall_house.mesh", "lp_wall_shop.mesh", "lp_wall_meter.mesh", "lp_wall_main.mesh", "lp_wall_gutter.mesh" };
    static_assert(goods::HOOKUP_GUTTER - goods::HOOKUP_HOUSE + 1 == mounts::PARTS && std::size(FILES) == mounts::PARTS);
    book.Open(d); ghost = {};
    for (int i = 0; i < mounts::PARTS; i++) models[i] = Model(FILES[i]);
    pipe = Model("lp_wall_pipe.mesh"); cap = Model("lp_wall_cap.mesh"); strap = Model("lp_wall_strap.mesh"); bolt = Model("lp_bolt.mesh"); lever = Model("lp_breaker.mesh"); cage = Model("lp_guide_line.mesh");
}
void Save(base::Data* d) { book.Save(d); }
const std::vector<Mount>& All() { return book.All(); }
const Mount* Of(uint32_t id) { return std::as_const(book).Of(id); }
const char* Name(mounts::Sort s) { static const char* const N[] = { "house", "shop", "warehouse" }; return N[s]; }
static std::string Title(const Mount& m) { return hookups::Of(mounts::KindOf(m.sort))->title; }
static size_t Nth(Part p) { const std::vector<Part> v = mounts::Parts(mounts::What(p).sort); return (size_t)(std::find(v.begin(), v.end(), p) - v.begin()); }
static goods::Thing Good(Part p) { return { (goods::Kind)(goods::HOOKUP_HOUSE + (int)p), 0 }; }

// ---- where the part in the hands goes
struct Goal { bool found = false; Mount* on = nullptr; Place at; double mast = 0; std::string no; };
static Goal Find(Part part) {
    const mounts::Sort sort = mounts::What(part).sort;
    Goal best;
    double off = 1.1;
    const auto look_at = [&](Mount* on, const Place& at, double mast, const std::string& no) {
        Mount m;
        m.sort = sort; m.on = at;
        const V p = m.Middle(part);
        const double a = work::Off(&p.x);
        if (work::Far(&p.x) > REACH || a >= off) return;
        off = a; best = { true, on, at, mast, no };
    };
    for (const Mount& m : book.All()) if (m.sort == sort) look_at(book.Of(m.id), m.on, 0, m.Has(part) ? std::string(mounts::What(part).said) + " is on already" : "");
    for (const plan::Wanted& w : plan::Hookups(mounts::KindOf(sort))) {
        Place at = mounts::Real(sort, { w.at[0], w.at[1], w.at[2] }, w.yaw);
        std::string no;
        for (const plan::Side& s : plan::Walls()) if (mounts::Behind(s.wall, at)) {
            if (!s.there) no = "The wall it goes on is not built yet";
            const double up = at.at.y - s.wall.a.y;
            at.over = std::max(at.over, s.wall.high - up);
            const double out = mounts::Skin(s.wall, at);           // brick and the like: it goes on that
            at.at.x += std::sin(at.yaw) * out; at.at.z += std::cos(at.yaw) * out;
            break;
        }
        if (!book.Near(sort, at)) look_at(nullptr, at, w.mast, no);
    }
    if (best.found) return best;
    const double c = std::cos(look), eye[3] = { me[0], me[1] + .55, me[2] };
    double near_ = 99;
    for (const plan::Side& s : plan::Walls()) {                    // no plan for it: on whichever wall one looks at
        Place at;
        std::string no;
        const bool on = mounts::At(s.wall, sort, wires::Of(eye), { ahead[0] * c, std::sin(look), ahead[1] * c }, WALL, &at, &no);
        if (!on && no.empty()) continue;
        const double d = on ? std::hypot(at.at.x - me[0], at.at.z - me[2]) : 90;
        if (d > near_) continue;
        near_ = d;
        if (on && !s.there) no = "This wall is not built yet";
        if (on && no.empty()) for (const Mount& m : book.All()) if (mounts::Clash(m, sort, at)) no = "There is a power hookup in the way";
        best = { on, nullptr, at, 0, no };
    }
    return best;
}
bool Held(const goods::Thing& t, HandHeld* h) {
    if (t.kind < goods::HOOKUP_HOUSE || t.kind > goods::HOOKUP_GUTTER) return false;
    const Part part = (Part)(t.kind - goods::HOOKUP_HOUSE);
    const mounts::Piece& p = mounts::What(part);
    const Goal g = Find(part);
    if (g.found && !(g.on && g.on->Has(part))) ghost = { true, p.sort, g.at, part, ticks };
    if (!g.found) {
        Card(p.title, !g.no.empty() ? g.no : Says("It goes on the outside wall of a %s", p.sort == mounts::HOUSE ? "house" : p.sort == mounts::SHOP ? "big house, a garage or a shop" : "warehouse"), nullptr, nullptr,
            !g.no.empty() ? nullptr : planner ? "Look at a wall that is built, or draw a power hookup on one with Planner and take it there" : "It needs the mod Planner: draw a building there, and a power hookup on its wall");
        return true;
    }
    if (!g.no.empty()) { Card(p.title, g.no); return true; }
    Card(p.title, g.on ? "It goes here" : "It goes on this wall", "Hang it there");
    if (!h->work_pressed) return true;
    Mount& m = g.on ? *g.on : book.Add(p.sort, g.at, g.mast);
    m.screws[Nth(part)] = 0;
    goods::UseUp(); work::Changed();
    ghost = {};
    return true;
}

// ---- with empty hands
static bool Cabled(uint32_t id) { return std::any_of(cables::All().begin(), cables::All().end(), [&](const cables::Cable& c) { return c.end[0].id == id || c.end[1].id == id; }); }
static void TakeOff(uint32_t id) {                                 // the first part into the hands, the others at one's feet
    const Mount* on = Of(id);
    if (!on) return;
    const Mount m = *on;
    book.Remove(id); mains::Goes(id);
    bool hands_full = false;
    int n = 0;
    for (const Part p : mounts::Parts(m.sort)) if (m.Has(p)) {
        if (!hands_full && goods::TakeUp(Good(p))) { hands_full = true; continue; }
        const mounts::Piece& k = mounts::What(p);
        const V at = m.Out(k.at[0], 0, 1.0 + .45 * n++);           // before where it hung, one behind the other
        const double g = game::Ground(site, at.x, at.z), low[3] = { at.x, std::isfinite(g) && me[1] - g < 2 ? g : me[1] - .95, at.z };
        goods::Put(Good(p), low, m.on.yaw);
    }
    work::Changed();
    ml->Toast((Title(m) + ": taken off").c_str());
}
bool Empty(bool pressed, bool held, bool smooth) {
    Mount* m = nullptr;
    double off = .75;
    for (const Mount& k : book.All()) {
        if (std::hypot(k.on.at.x - me[0], k.on.at.z - me[2]) > 5) continue;
        const Next n = mounts::After(k);
        V spots[2] = { k.Meter(), k.Lever() };
        if (n.what == Next::SCREW) spots[0] = spots[1] = k.Middle(n.part);
        else if (!k.up) for (const Part p : mounts::Parts(k.sort)) if (k.Has(p)) { spots[0] = spots[1] = k.Middle(p); break; }
        for (const V& p : spots) if (work::Far(&p.x) < REACH - .2) if (const double a = work::Off(&p.x); a < off) { off = a; m = book.Of(k.id); }
    }
    if (!m) return false;
    const std::string title = Title(*m);
    const bool tied = Cabled(m->id);
    if (!tied && (smooth || (work::Share() > 0 && !held))) {
        if (work::Takes(0xF0000000 + (m->id & 0xFFFFFF), 3, smooth)) { TakeOff(m->id); return true; }
        if (work::Share() > 0) { Card(title.c_str(), Says("Taking it off, %.0f%%", work::Share() * 100)); return true; }
    }
    const char* const away = tied ? nullptr : "Hold to take it off the wall";
    if (!m->up) {
        const Next n = mounts::After(*m);
        const std::string wants = mounts::Wants(*m);
        Card(title.c_str(), wants, n.what == Next::SCREW ? n.screw ? "Turn the second screw in" : "Turn the first screw in" : n.what == Next::PIPE ? "Put its pipe up" : nullptr, away, n.what == Next::PART ? "Bring it here and hang it beside this" : nullptr);
        if (!pressed) return true;
        if (n.what == Next::SCREW) m->screws[Nth(n.part)]++;
        else if (n.what == Next::PIPE) { m->up = true; ml->Toast("The power hookup is up. A service cable goes to the top of its pipe"); }
        return true;
    }
    const bool on = mains::On(m->id);
    const std::string why = mains::Why(m->id);
    Card(title.c_str(), why.empty() ? "It gives power to the building" : why, on ? "Switch its main breaker off" : "Switch its main breaker on", away, tied ? "To take it off the wall, take its cable off first" : nullptr);
    if (pressed) mains::Switch(m->id, !on);
    return true;
}

// ---- drawn
static Pose Lies(const Mount& m, const V& at, double k = 1) {       // upright, its front out of the wall
    Pose p = Upright(at.x, at.y, at.z, m.on.yaw);
    for (int i = 0; i < 3; i++) { p.x[i] *= (float)k; p.y[i] *= (float)k; p.z[i] *= (float)k; }
    return p;
}
static void Cage(const Mount& m, const mounts::Piece& k) {         // its edges, in a bright color
    const auto at = [&](int x, int y, int z) { return m.Out(k.at[0] + k.half[0] * x, k.at[1] + k.half[1] * y, k.at[2] + k.half[2] * z); };
    const auto bar = [&](const V& a, const V& b) { DrawBar(cage, &a.x, &b.x, .008); };
    for (const int a : { -1, 1 }) for (const int b : { -1, 1 }) { bar(at(-1, a, b), at(1, a, b)); bar(at(a, -1, b), at(a, 1, b)); bar(at(a, b, -1), at(a, b, 1)); }
}
void Draw() {
    if (ghost.on && ticks - ghost.when < 3) { Mount m; m.sort = ghost.sort; m.on = ghost.at; Cage(m, mounts::What(ghost.part)); }
    const double off = Number("panel", "off_deg", -110) * base::PI / 180;
    for (const Mount& m : book.All()) {
        const double far_ = std::hypot(m.on.at.x - me[0], m.on.at.z - me[2]);
        if (far_ > 300) continue;
        const std::vector<Part> parts = mounts::Parts(m.sort);
        for (size_t i = 0; i < parts.size(); i++) if (m.screws[i] >= 0) {
            const mounts::Piece& k = mounts::What(parts[i]);
            game::Draw(site, models[parts[i]], Lies(m, m.Middle(parts[i])));
            if (far_ < 25) for (int s = 0; s < std::min(m.screws[i], mounts::SCREWS); s++) game::Draw(site, bolt, Lies(m, m.Out(k.screw[s][0], k.screw[s][1], .013), .8));
        }
        if (far_ < 120 && m.Has(parts.size() > 1 ? mounts::MAIN : parts[0])) {      // the lever's own +x comes out of what it is on
            const Pose p = Lies(m, m.Lever(), m.sort == mounts::HOUSE ? .7 : m.sort == mounts::SHOP ? 1 : 1.4);
            const double turn = mains::On(m.id) || !m.up ? 0 : off;
            const float c = (float)std::cos(turn), s = (float)std::sin(turn);
            Pose q = p;
            for (int i = 0; i < 3; i++) { const float x = p.z[i], y = p.y[i]; q.x[i] = x * c + y * s; q.y[i] = y * c - x * s; q.z[i] = -p.x[i]; }
            game::Draw(site, lever, q);
        }
        if (!m.up) continue;
        for (const auto& t : hookups::Of(mounts::KindOf(m.sort))->mast) if (t[1] > 0) {
            const double r = t[1] / 2, z = hookups::FROM_WALL;
            const auto at = [&](double y, double out) { return m.Out(t[0], y, out); };
            const auto bar = [&](int model, const V& a, const V& b, double thick) { DrawBar(model, &a.x, &b.x, thick); };
            bar(pipe, at(t[2] - .02, z), at(m.top, z), r);
            game::Draw(site, cap, Lies(m, at(m.top, z), r));
            if (far_ > 60) continue;
            const double from = t[2] + .15, to = std::max(from, m.top - .2);
            const int n = std::max(1, (int)std::ceil((to - from) / 1.4));
            for (int i = 0; i <= n; i++) { const double y = from + (to - from) * i / n; bar(strap, at(y - .018, z), at(y + .018, z), r * 1.15); bar(strap, at(y, 0), at(y, z - r), .012); }
        }
        if (m.sort == mounts::WAREHOUSE) for (const double x : { -.45, .5 }) {      // from the two boxes up into the gutter
            const V a = m.Out(x, x > 0 ? 1.28 : 1.38, hookups::FROM_WALL), b = m.Out(x, 1.46, hookups::FROM_WALL);
            DrawBar(pipe, &a.x, &b.x, .05);
        }
    }
}
}
