#include "mounts.h"
#include "hookups.h"
#include <algorithm>
#include <cmath>

namespace mounts {
constexpr double PI = 3.14159265358979, EDGE = .02;                // m a box stays away from a wall's end and from a hole in it
// tools/goods.py makes them in these sizes
static const Piece ALL[PARTS] = {
    { HOUSE_BOX, HOUSE, "House power hookup, 200 A", "The house power hookup", { 0, .225, .10 }, { .15, .225, .10 }, { { -.1, .435 }, { .1, .015 } } },
    { SHOP_BOX, SHOP, "Shop power hookup, 400 A", "The shop power hookup", { 0, .45, .14 }, { .30, .45, .14 }, { { .2, .885 }, { -.2, .015 } } },
    { METER, WAREHOUSE, "Meter cabinet, 1200 A", "The meter cabinet", { -.35, .70, .195 }, { .45, .70, .195 }, { { -.65, 1.385 }, { -.05, .015 } } },
    { MAIN, WAREHOUSE, "Main switch, 1200 A", "The main switch", { .50, .725, .1475 }, { .30, .575, .1475 }, { { .3, 1.285 }, { .7, .165 } } },
    { GUTTER, WAREHOUSE, "Wire gutter", "The wire gutter", { 0, 1.55, .10 }, { .80, .10, .10 }, { { -.78, 1.55 }, { .78, 1.55 } } },
};
static const struct { double meter[3], lever[3]; } HANDS[SORTS] = { { { 0, .28, .15 }, { -.03, .115, .13 } }, { { -.14, .64, .24 }, { .15, .40, .208 } }, { { -.56, .98, .35 }, { .50, .72, .294 } } };
const Piece& What(Part p) { return ALL[p]; }
std::vector<Part> Parts(Sort s) { std::vector<Part> v; for (const Piece& p : ALL) if (p.sort == s) v.push_back(p.part); return v; }
layout::Kind KindOf(Sort s) { return (layout::Kind)(layout::HOOKUP_HOUSE + (int)s); }
bool Is(layout::Kind k, Sort* s) { if (!layout::Hooks(k)) return false; *s = (Sort)(k - layout::HOOKUP_HOUSE); return true; }
static const hookups::Hookup& Looks(Sort s) { return *hookups::Of(KindOf(s)); }
static double Deep(Sort s) { float w, l, h; looks::Sizes(Looks(s).look, &w, &l, &h); return l / 4; }
double Top(Sort s, double mast) { return hookups::Top(Looks(s), mast); }

static V Out(const Place& p, double x, double y, double z) { const double s = std::sin(p.yaw), c = std::cos(p.yaw); return { p.at.x + x * c + z * s, p.at.y + y, p.at.z - x * s + z * c }; }
static V In(const Place& p, const V& v) { const double s = std::sin(p.yaw), c = std::cos(p.yaw), x = v.x - p.at.x, z = v.z - p.at.z; return { x * c - z * s, v.y - p.at.y, x * s + z * c }; }
V Planned(Sort s, const Place& p) { return Out(p, 0, 0, Deep(s)); }
Place Real(Sort s, const V& at, double yaw) { Place p{ at, yaw, 0 }; p.at = Out(p, 0, 0, -Deep(s)); return p; }
V Mount::Out(double x, double y, double z) const { return mounts::Out(on, x, y, z + GAP); }
V Mount::Tie() const { return mounts::Out(on, Looks(sort).mast[0][0], top, hookups::FROM_WALL + .1); }
V Mount::Meter() const { const double* p = HANDS[sort].meter; return Out(p[0], p[1], p[2]); }
V Mount::Lever() const { const double* p = HANDS[sort].lever; return Out(p[0], p[1], p[2]); }
V Mount::Middle(Part p) const { const double* a = ALL[p].at; return Out(a[0], a[1], a[2]); }
static int Place_(Part p) { int n = 0; for (const Piece& k : ALL) { if (k.part == p) break; n += k.sort == ALL[p].sort; } return n; }
bool Mount::Has(Part p) const { return ALL[p].sort == sort && screws[Place_(p)] >= 0; }

Next After(const Mount& m) {
    if (m.up) return {};
    const std::vector<Part> all = Parts(m.sort);
    for (const Part p : all) if (const int n = m.screws[Place_(p)]; n >= 0 && n < SCREWS) return { Next::SCREW, p, n };      // what hangs there is made fast first
    for (const Part p : all) if (!m.Has(p)) return { Next::PART, p, 0 };
    return { Next::PIPE, PARTS, 0 };
}
static std::string Lower(std::string s) { if (!s.empty() && s[0] >= 'A' && s[0] <= 'Z') s[0] += 32; return s; }
std::string Wants(const Mount& m) {
    const Next n = After(m);
    if (n.what == Next::NOTHING) return "";
    if (n.what == Next::SCREW) return std::string(ALL[n.part].said) + " is not screwed on yet";
    if (n.what == Next::PIPE) return "Its pipe is not up yet";
    std::string s;
    for (const Part p : Parts(m.sort)) if (!m.Has(p)) s += (s.empty() ? "" : " and ") + Lower(ALL[p].said);
    s[0] -= 32;
    return s + (s.find(" and ") == std::string::npos ? " is missing" : " are missing");
}

// ---- walls
struct Box { double x0, x1, y0, y1; };
static Box Around(Sort s) {
    Box b{ 9, -9, 9, -9 };
    for (const Piece& p : ALL) if (p.sort == s) { b.x0 = std::min(b.x0, p.at[0] - p.half[0]); b.x1 = std::max(b.x1, p.at[0] + p.half[0]); b.y0 = std::min(b.y0, p.at[1] - p.half[1]); b.y1 = std::max(b.y1, p.at[1] + p.half[1]); }
    return b;
}
static bool Cross(const Box& a, const Box& b) { return a.x0 < b.x1 && b.x0 < a.x1 && a.y0 < b.y1 && b.y0 < a.y1; }
bool At(const Wall& w, Sort s, const V& eye, const V& way, double reach, Place* out, std::string* why) {
    why->clear();
    const double l = rope::Flat(w.a, w.b);
    if (l < .1) return false;
    const double ux = (w.b.x - w.a.x) / l, uz = (w.b.z - w.a.z) / l, ex = eye.x - w.a.x, ez = eye.z - w.a.z;
    const double side = ex * uz - ez * ux >= 0 ? 1 : -1, nx = uz * side, nz = -ux * side;      // out of the wall, to where one stands
    const double face = w.thick / 2 + w.skin[side < 0], away = ex * nx + ez * nz - face, in = -(way.x * nx + way.z * nz);
    if (away < 0 || in < .05 || away / in > reach) return false;
    const double t = away / in, along = (ex + way.x * t) * ux + (ez + way.z * t) * uz, high = eye.y + way.y * t - w.a.y;
    if (along < 0 || along > l || high < -.3 || high > w.high + .3) return false;
    const double left = ux * nz - uz * nx;                         // +1: its left goes along the wall, -1: against it
    const Box b = Around(s);
    const double x0 = left > 0 ? b.x0 : -b.x1, x1 = left > 0 ? b.x1 : -b.x0;
    if (l < x1 - x0 + 2 * EDGE || w.high < b.y1 - b.y0 + 2 * EDGE) { *why = "This wall is too small for it"; return false; }
    const double at = std::clamp(along - (x0 + x1) / 2, EDGE - x0, l - EDGE - x1);
    const double foot = std::clamp(std::round((high - (b.y0 + b.y1) / 2) * 20) / 20, EDGE - b.y0, w.high - EDGE - b.y1);
    for (const Hole& h : w.holes) {
        const Box hole{ h.from - EDGE, h.to + EDGE, h.low - EDGE, h.high + EDGE };
        if (Cross({ at + x0, at + x1, foot + b.y0, foot + b.y1 }, hole)) { *why = "There is a door or a window in the way"; return false; }
        for (const auto& m : Looks(s).mast) if (m[1] > 0) if (const double x = at + m[0] * left; Cross({ x - m[1], x + m[1], foot + m[2], foot + Top(s, 0) }, hole)) { *why = "Its pipe would go over a door or a window"; return false; }
    }
    *out = { { w.a.x + ux * at + nx * face, w.a.y + foot, w.a.z + uz * at + nz * face }, std::atan2(nx, nz), w.high - foot };
    return true;
}
static bool Same(const Place& a, const Place& b, double* x, double* y) {      // on one wall: how far b is from a on it
    if (std::fabs(std::remainder(a.yaw - b.yaw, 2 * PI)) > .1) return false;
    const V v = In(a, b.at);
    *x = v.x; *y = v.y;
    return std::fabs(v.z) < .15;
}
bool Clash(const Mount& m, Sort s, const Place& p) {
    double x, y;
    if (!Same(m.on, p, &x, &y)) return false;
    const Box a = Around(m.sort), b = Around(s);
    return Cross(a, { b.x0 + x, b.x1 + x, b.y0 + y, b.y1 + y });
}
bool Behind(const Wall& w, const Place& p) {
    const double l = rope::Flat(w.a, w.b);
    if (l < .1) return false;
    const double ux = (w.b.x - w.a.x) / l, uz = (w.b.z - w.a.z) / l, dx = p.at.x - w.a.x, dz = p.at.z - w.a.z, along = dx * ux + dz * uz, off = dx * uz - dz * ux, y = p.at.y - w.a.y;
    if (std::fabs(std::sin(p.yaw) * ux + std::cos(p.yaw) * uz) > .1 || (std::sin(p.yaw) * uz - std::cos(p.yaw) * ux) * off < 0) return false;      // it looks out of the wall
    return along > -.05 && along < l + .05 && y > -.1 && y < w.high && std::fabs(std::fabs(off) - w.thick / 2) < .35;      // brick may be on it
}
double Skin(const Wall& w, const Place& p) { return w.skin[(p.at.x - w.a.x) * (w.b.z - w.a.z) - (p.at.z - w.a.z) * (w.b.x - w.a.x) < 0]; }
bool Through(const Mount& m, const V& from) { return m.on.over > 0 && m.top < m.on.over + .1 && In(m.on, from).z < 0; }

// ---- all of them
Mount* Book::Of(uint32_t id) { for (Mount& m : all) if (m.id == id) return &m; return nullptr; }
const Mount* Book::Of(uint32_t id) const { for (const Mount& m : all) if (m.id == id) return &m; return nullptr; }
Mount* Book::Near(Sort s, const Place& p) {
    for (Mount& m : all) if (double x, y; m.sort == s && Same(m.on, p, &x, &y) && std::hypot(x, y) < .3) return &m;
    return nullptr;
}
Mount& Book::Add(Sort s, const Place& p, double mast) {
    Mount m;
    m.id = next++; m.sort = s; m.on = p; m.top = Top(s, mast);
    all.push_back(m);
    return all.back();
}
void Book::Remove(uint32_t id) { std::erase_if(all, [&](const Mount& m) { return m.id == id; }); }
void Book::Save(base::Data* d) const {
    if (next > FIRST) base::Rest::Count(d, "hookup", next);
    for (const Mount& m : all) {
        base::Array n;
        for (size_t i = 0; i < Parts(m.sort).size(); i++) n.push_back(m.screws[i]);
        d->Add("hookup").Set("id", (double)m.id).Set("sort", (int)m.sort).Set("at", base::Array{ m.on.at.x, m.on.at.y, m.on.at.z }).Set("yaw", m.on.yaw).Set("over", m.on.over).Set("top", m.top).Set("screws", n).Set("up", m.up);
    }
}
void Book::Open(const base::Data& d) {
    all.clear(); next = base::Rest::Counted(d, "hookup", FIRST);
    for (const base::Table* t : d.All("hookup")) {
        const double id = t->Number("id"), sort = t->Number("sort", -1);
        const std::vector<double> at = t->Numbers("at"), n = t->Numbers("screws");
        if (!(id >= FIRST && id <= LAST) || !(sort >= 0 && sort < (int)SORTS) || at.size() != 3 || !std::isfinite(at[0] + at[1] + at[2])) continue;
        Mount m;
        m.id = (uint32_t)id; m.sort = (Sort)(int)sort; m.on = { { at[0], at[1], at[2] }, t->Number("yaw"), std::max(0., t->Number("over")) }; m.top = Top(m.sort, t->Number("top"));
        if (Of(m.id)) continue;
        int there = 0;
        for (size_t i = 0; i < std::min(n.size(), Parts(m.sort).size()); i++) { m.screws[i] = (int)std::clamp(n[i], -1., (double)SCREWS); there += m.screws[i] >= 0; }
        if (!there) continue;
        m.up = t->Flag("up") && After(m).what == Next::PIPE;      // only with all that is below it
        all.push_back(m);
        next = std::max(next, m.id + 1);
    }
}
}
