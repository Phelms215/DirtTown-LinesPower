#include "lamps.h"
#include <algorithm>
#include <cmath>
#include <functional>
#include <map>
#include <set>

namespace lamps {
// tools/lights.py makes the models and has the same places: test/lamps.cpp compares them
static const Sort ALL[KINDS] = {
    { TRAILER, "light_trailer", "Light trailer", "The light trailer", 4,
        { { { .62, 3.03, -.28 }, { .6660, -.5000, .5536 } }, { { .21, 3.03, -.28 }, { .2250, -.5000, .8363 } }, { { -.21, 3.03, -.28 }, { -.2250, -.5000, .8363 } }, { { -.62, 3.03, -.28 }, { -.6660, -.5000, .5536 } } }, 45, 75, 0, 0 },
    { ROAD, "road_light", "Road light", "The road light", 1, { { { 1.72, 6.66, 0 }, { .1736, -.9848, 0 } } }, 22, 120, 0, 0 },
    { FLOOD, "flood_light", "Flood light", "The flood light", 1, { { { 0, 1.62, .11 }, { 0, -.3420, .9397 } } }, 25, 90, 15, 0 },
    { LANTERN, "wall_lantern", "Wall lantern", "The wall lantern", 1, { { { 0, -.02, .15 }, { 0, -.9063, .4226 } } }, 7, 150, 20, 0 },
    { POST, "post_lamp", "Post lamp", "The post lamp", 1, { { { 0, 2.03, 0 }, { 0, -1, 0 } } }, 9, 160, 30, 15 },
    { PATH, "path_light", "Path light", "The path light", 1, { { { 0, .53, 0 }, { 0, -1, 0 } } }, 3, 140, 30, 8 },
};
const Sort& What(Kind k) { return ALL[k]; }
bool Named(const std::string& name, Kind* k) { for (const Sort& s : ALL) if (name == s.name) { *k = s.kind; return true; } return false; }
static V Turned(const V& at, double yaw, double x, double y, double z) { const double s = std::sin(yaw), c = std::cos(yaw); return { at.x + x * c + z * s, at.y + y, at.z - x * s + z * c }; }
Beam From(const Sort& s, int head, const V& foot, double yaw) {
    const Shine& h = s.head[std::clamp(head, 0, s.heads - 1)];
    return { Turned(foot, yaw, h.at[0], h.at[1], h.at[2]), Turned({ 0, 0, 0 }, yaw, h.to[0], h.to[1], h.to[2]) };
}
bool Good(Beam* b, double reach, double wide) {
    const double l = std::hypot(b->to.x, b->to.y, b->to.z);
    if (!std::isfinite(b->at.x + b->at.y + b->at.z + l) || !(l > .001) || !(reach > 0 && reach <= 1000) || !(wide > 0 && wide <= 360)) return false;
    b->to = { b->to.x / l, b->to.y / l, b->to.z / l };
    return true;
}
V Out(const Lamp& l, double x, double y, double z) { return Turned(l.at, l.yaw, x, y, z); }

// ---- all of them
Lamp* Book::Of(uint32_t id) { for (Lamp& l : all) if (l.id == id) return &l; return nullptr; }
Lamp& Book::Add(Kind k, const V& at, double yaw) { all.push_back({ next++, k, at, yaw, true }); return all.back(); }
void Book::Remove(uint32_t id) { std::erase_if(all, [&](const Lamp& l) { return l.id == id; }); }
void Book::Save(base::Data* d) const { if (next > FIRST) base::Rest::Count(d, "lamp", next); for (const Lamp& l : all) d->Add("lamp").Set("id", (double)l.id).Set("kind", std::string(ALL[l.kind].name)).Set("at", base::Array{ l.at.x, l.at.y, l.at.z }).Set("yaw", l.yaw).Set("on", l.on); }
void Book::Open(const base::Data& d) {
    all.clear(); next = base::Rest::Counted(d, "lamp", FIRST);
    for (const base::Table* t : d.All("lamp")) {
        const double id = t->Number("id"), yaw = t->Number("yaw");
        const std::vector<double> at = t->Numbers("at");
        Lamp l;
        if (!(id >= FIRST && id <= LAST) || !Named(t->Text("kind"), &l.kind) || !Carried(l.kind) || at.size() != 3 || !std::isfinite(at[0] + at[1] + at[2] + yaw) || Of((uint32_t)id)) continue;
        l.id = (uint32_t)id; l.at = { at[0], at[1], at[2] }; l.yaw = yaw; l.on = t->Flag("on");
        all.push_back(l);
        next = std::max(next, l.id + 1);
    }
}

bool OnWall(const mounts::Wall& w, const V& eye, const V& way, double reach, V* at, double* yaw, std::string* why) {
    constexpr double EDGE = .02;
    why->clear();
    const double l = rope::Flat(w.a, w.b);
    if (l < .1) return false;
    const double ux = (w.b.x - w.a.x) / l, uz = (w.b.z - w.a.z) / l, ex = eye.x - w.a.x, ez = eye.z - w.a.z;
    const double side = ex * uz - ez * ux >= 0 ? 1 : -1, nx = uz * side, nz = -ux * side;      // out of the wall, to where one stands
    const double face = w.thick / 2 + w.skin[side < 0], away = ex * nx + ez * nz - face, in = -(way.x * nx + way.z * nz);
    if (away < 0 || in < .05 || away / in > reach) return false;
    const double t = away / in, along = (ex + way.x * t) * ux + (ez + way.z * t) * uz, up = eye.y + way.y * t - w.a.y, hx = WALL_HALF[0] + EDGE, hy = WALL_HALF[1] + EDGE;
    if (along < 0 || along > l || up < -.3 || up > w.high + .3) return false;
    if (l < 2 * hx || w.high < 2 * hy) { *why = "This wall is too small for it"; return false; }
    const double x = std::clamp(along, hx, l - hx), y = std::clamp(std::round(up * 20) / 20, hy, w.high - hy);
    for (const mounts::Hole& h : w.holes) if (x + hx > h.from && x - hx < h.to && y + hy > h.low && y - hy < h.high) { *why = "There is a door or a window in the way"; return false; }
    *at = { w.a.x + ux * x + nx * face, w.a.y + y, w.a.z + uz * x + nz * face };
    *yaw = std::atan2(nx, nz);
    return true;
}

// ---- power
std::vector<uint32_t> Bunch(const std::vector<Lamp>& all, uint32_t id) {
    std::vector<const Lamp*> v;
    for (const Lamp& l : all) if (l.id == id) v.push_back(&l);
    for (size_t i = 0; i < v.size() && v[0]->kind == PATH; i++) for (const Lamp& l : all) if (l.kind == PATH && rope::Far(l.at, v[i]->at) <= ALL[PATH].chain && std::find(v.begin(), v.end(), &l) == v.end()) v.push_back(&l);
    std::vector<uint32_t> out;
    for (const Lamp* l : v) out.push_back(l->id);
    return out;
}
std::vector<Fed> Plug(const std::vector<Lamp>& all, const std::vector<Feeder>& feeders) {
    std::vector<Fed> out(all.size());
    for (const bool live : { true, false }) {                      // those with power are handed out first
        std::vector<size_t> edge;
        for (size_t i = 0; i < all.size(); i++) if (out[i].by < 0) {
            double best = ALL[all[i].kind].cord;
            for (size_t f = 0; f < feeders.size(); f++) if (feeders[f].live == live) if (const double d = rope::Far(all[i].at, feeders[f].at); d <= best) { best = d; out[i] = { (int)f, 0, live, live ? "" : feeders[f].why }; }
            if (out[i].by >= 0) edge.push_back(i);
        }
        for (size_t e = 0; e < edge.size(); e++) {                 // and from light to light
            const size_t k = edge[e];
            for (size_t i = 0; i < all.size(); i++) if (out[i].by < 0 && all[i].kind == all[k].kind && rope::Far(all[i].at, all[k].at) <= ALL[all[i].kind].chain) { out[i] = { out[k].by, all[k].id, live, out[k].why }; edge.push_back(i); }
        }
    }
    for (size_t i = 0; i < all.size(); i++) if (out[i].by < 0) {
        char s[200];
        const Sort& k = ALL[all[i].kind];
        if (k.chain > 0) snprintf(s, sizeof s, "Nothing with power is near. It takes a generator, a power hookup or an outlet within %.0f m, or another %s within %.0f m", k.cord, all[i].kind == POST ? "post lamp" : "path light", k.chain);
        else snprintf(s, sizeof s, "Nothing with power is near. It takes a generator, a power hookup or an outlet within %.0f m", k.cord);
        out[i].why = s;
    }
    return out;
}

std::vector<uint32_t> Row(uint32_t light, const std::vector<uint32_t>& lights, const std::vector<Pair>& cables) {
    const std::set<uint32_t> is(lights.begin(), lights.end());
    std::vector<uint32_t> out;
    if (!is.count(light)) return out;
    out.push_back(light);
    for (size_t i = 0; i < out.size(); i++) for (const auto& [a, b] : cables) {
        const uint32_t to = a == out[i] ? b : b == out[i] ? a : 0;
        if (to && is.count(to) && std::find(out.begin(), out.end(), to) == out.end()) out.push_back(to);
    }
    return out;
}
std::vector<grid::Cable> Through(const std::vector<uint32_t>& lights, const std::vector<Pair>& cables) {
    std::map<uint32_t, uint32_t> up;                               // each points to another of its row, the last to itself
    for (const uint32_t l : lights) up[l] = l;
    const std::function<uint32_t(uint32_t)> head = [&](uint32_t l) { while (up[l] != l) l = up[l] = up[up[l]]; return l; };
    for (const auto& [a, b] : cables) if (up.count(a) && up.count(b)) up[head(a)] = head(b);
    std::set<Pair> feeds;                                          // from what, to which row
    for (const auto& [a, b] : cables) if (up.count(a) != up.count(b)) feeds.insert(up.count(a) ? Pair{ b, head(a) } : Pair{ a, head(b) });
    std::vector<grid::Cable> out;
    for (const uint32_t l : lights) for (const auto& [from, row] : feeds) if (row == head(l)) out.push_back({ from, l });
    return out;
}

// ---- the mast
void Masts::Open(const base::Data& d) { up.clear(); for (const base::Table* t : d.All("light_mast")) if (const double id = t->Number("id"); id >= 1 && id < FIRST && t->Flag("up")) Set((uint32_t)id, true); }
void Masts::Save(base::Data* d, const std::vector<uint32_t>& there) const { for (const uint32_t id : up) if (std::find(there.begin(), there.end(), id) != there.end()) d->Add("light_mast").Set("id", (double)id).Set("up", true); }
bool Masts::Up(uint32_t id) const { return std::find(up.begin(), up.end(), id) != up.end(); }
void Masts::Set(uint32_t id, bool to) { std::erase(up, id); if (to) up.push_back(id); }
void Cranks(bool up, double low, double high, float ask[2]) {
    const auto to = [](double is, double goal) { const double d = goal - is; return std::fabs(d) < .01 ? 0.f : (float)std::clamp(d * 8, -1., 1.); };      // slower over the last bit
    const double goal = up ? STROKE : 0;
    ask[0] = to(low, goal); ask[1] = to(high, goal);
    if (up && std::fabs(goal - low) > .02) ask[1] = 0;             // the lower one goes out first, and comes in last
    if (!up && std::fabs(goal - high) > .02) ask[0] = 0;
}
}
