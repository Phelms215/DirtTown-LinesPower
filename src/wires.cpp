#include "wires.h"
#include "api.h"
#include "bucket.h"
#include "fit.h"
#include "goods.h"
#include "mains.h"
#include "poles.h"
#include "reels.h"
#include "splices.h"
#include "net/station.h"
#include "plants.h"
#include "tags.h"
#include "towers.h"
#include "work.h"
#include <algorithm>
#include <cmath>
#include <cstring>

using namespace host;
namespace wires {
constexpr double REACH = 2.1, NEAR_LINE = 1.4;                     // m to where it is tied on; m to where it lies
static std::vector<Span> all;
static uint32_t next = 1, mine = 0;                                // mine: the one whose end the player holds
static unsigned changes = 0;
static V good{};
static int models[4] = { -1, -1, -1, -1 }, sleeve = -1;

std::vector<Span>& All() { return all; }
unsigned Changes() { return changes; }
uint32_t Number() { return next++; }
void Changed(Span* s) { if (s) { s->moves = true; s->shape.clear(); } changes++; }
static Span* Get(uint32_t id) { for (Span& s : all) if (id && s.id == id) return &s; return nullptr; }
Span* Mine() { return Get(mine); }

// ---- lines, whatever they are
V Of(const double p[3]) { return { p[0], p[1], p[2] }; }
double High(double x, double z) { const double g = game::Ground(site, x, z); return std::isfinite(g) ? g : 0; }

// Over the bucket's rim, on the side that faces along no line and away from the truck: so it hangs clear of both
static V Rim(const trucks::Truck& t, const bucket::Floor& f, const rope::Line& l, int s) {
    static int face = -1;
    const float *lf = f.body.left, *fw = f.body.forward;
    const double n[4][2] = { { lf[0], lf[2] }, { -lf[0], -lf[2] }, { fw[0], fw[2] }, { -fw[0], -fw[2] } };
    const int a = std::max(0, s - 12), b = std::min(l.Len(), s + 12);
    const double ux = l.n[(size_t)b].x - l.n[(size_t)a].x, uz = l.n[(size_t)b].z - l.n[(size_t)a].z, dx = t.at[0] - f.at[0], dz = t.at[2] - f.at[2];
    const double lu = std::max(.1, std::hypot(ux, uz)), ld = std::max(.1, std::hypot(dx, dz));
    double best = -9;
    int to = 0;
    for (int i = 0; i < 4; i++) {
        const double k = -std::fabs(n[i][0] * ux + n[i][1] * uz) / lu - .6 * (n[i][0] * dx + n[i][1] * dz) / ld + (i == face ? .3 : 0);
        if (k > best) { best = k; to = i; }
    }
    face = to;
    const double out = f.half[to < 2 ? 0 : 1] + .15;
    return { f.at[0] + n[to][0] * out, f.at[1] + bucket::RIM, f.at[2] + n[to][1] * out };
}
V Hands(const rope::Line& l) {
    bucket::Floor f;
    if (const trucks::Truck* t = bucket::Aboard(); t && bucket::FloorOf(*t, &f) && l.Len() > 0) {
        int s = 0;
        for (const rope::Hold& h : l.holds) if (h.kind == rope::HAND) s = h.s;
        return Rim(*t, f, l, s);
    }
    return { me[0] + ahead[0] * .35, me[1] + .1, me[2] + ahead[1] * .35 };
}
std::vector<V> Hang(const V& a, const V& b, double metres, int parts) {
    const double d = std::max(rope::Flat(a, b), .5), sag = std::sqrt(3 * d * std::max(0., metres - rope::Far(a, b)) / 8);
    const bool low = std::min(a.y, b.y) - sag < std::max({ High(a.x, a.z), High(b.x, b.z), High((a.x + b.x) / 2, (a.z + b.z) / 2) }) + 2.5;
    std::vector<V> v;
    for (int i = 0; i <= parts; i++) {
        const double t = (double)i / parts;
        V p{ a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t - 4 * sag * t * (1 - t), a.z + (b.z - a.z) * t };
        if (low) p.y = std::max(p.y, High(p.x, p.z) + rope::LIES);
        v.push_back(p);
    }
    return v;
}

// A line that would run through a bucket goes round it in a wide bend, on the side away from the truck. Where it is tied it stays
static double Ease(double k) { k = std::clamp(k, 0., 1.); return k * k * (3 - 2 * k); }
static std::vector<V> Clear(const std::vector<V>& in) {
    std::vector<V> v = in;
    constexpr double TOP = 1.05, GAP = .13, FADE = 1.2;
    for (const trucks::Truck& t : trucks::All()) {
        bucket::Floor k;
        if (v.size() < 2 || std::hypot(t.at[0] - me[0], t.at[2] - me[2]) > 120 || !bucket::FloorOf(t, &k)) continue;
        size_t a = v.size(), b = 0;
        for (size_t i = 0; i + 1 < v.size(); i++) {
            const V &p = v[i], &q = v[i + 1];
            if (std::hypot((p.x + q.x) / 2 - k.at[0], (p.z + q.z) / 2 - k.at[2]) < 2.6 + rope::Flat(p, q) / 2 && std::min(p.y, q.y) < k.at[1] + TOP + 1.1 && std::max(p.y, q.y) > k.at[1] - 3.6) { a = std::min(a, i); b = i; }
        }
        if (a > b) continue;
        b = std::min(b + 1, v.size() - 1);
        std::vector<V> f(v.begin(), v.begin() + (ptrdiff_t)a);
        for (size_t i = a; i < b; i++) {
            const V &p = v[i], &q = v[i + 1];
            const int n = std::clamp((int)(rope::Far(p, q) / .16), 1, 60);
            for (int j = 0; j < n; j++) { const double m = (double)j / n; f.push_back({ p.x + (q.x - p.x) * m, p.y + (q.y - p.y) * m, p.z + (q.z - p.z) * m }); }
        }
        const size_t to = f.size();
        f.insert(f.end(), v.begin() + (ptrdiff_t)b, v.end());
        const double lx = k.body.left[0], lz = k.body.left[2], fx = k.body.forward[0], fz = k.body.forward[2], dx = f[to].x - f[a].x, dz = f[to].z - f[a].z;
        const bool across = std::fabs(dx * lx + dz * lz) > std::fabs(dx * fx + dz * fz);      // it runs along the bucket's width: then it goes round the end
        const double W = k.half[across ? 1 : 0] + .04 + GAP, E = k.half[across ? 0 : 1] + .04 + GAP, ex = t.at[0] - k.at[0], ez = t.at[2] - k.at[2];
        const double away = (across ? ex * fx + ez * fz : ex * lx + ez * lz) > 0 ? -1 : 1;
        for (size_t i = a; i < to; i++) {
            V& p = f[i];
            const double x = p.x - k.at[0], z = p.z - k.at[2], u0 = x * lx + z * lz, w0 = x * fx + z * fz, u = across ? w0 : u0, w = across ? u0 : w0;
            if (std::fabs(u) >= W) continue;
            const double s = Ease(1 - (std::fabs(w) - E) / FADE) * Ease((k.at[1] + TOP + 1 - p.y) / .4) * Ease((p.y - k.at[1] + 3.6) / 3.2) * Ease(std::min(rope::Far(p, in.front()), rope::Far(p, in.back())) / .7), n = (away * W - u) * s;
            p.x += n * (across ? fx : lx); p.z += n * (across ? fz : lz);
        }
        v = std::move(f);
    }
    return v;
}
void Strand(Sort s, const std::vector<V>& line, const std::vector<double>& sleeves) {
    const std::vector<V> v = Clear(rope::Smooth(line, [](const V& p) { return std::hypot(p.x - me[0], p.z - me[2]) < 45; }));
    for (size_t i = 0; i + 1 < v.size();) {
        const double d = std::hypot(v[i].x - me[0], v[i].z - me[2]);
        const size_t j = std::min(v.size() - 1, i + (d < 70 ? 1 : d < 160 ? 3 : 6));
        const double a[3] = { v[i].x, v[i].y, v[i].z }, b[3] = { v[j].x, v[j].y, v[j].z };
        if (d < 500) DrawBar(models[s], a, b, d > 50 ? THICK[s] * std::min(4., d / 50) : THICK[s]);
        i = j;
    }
    for (const double k : sleeves) {
        V w;
        const V p = splice::At(v, k, &w);
        if (rope::Far(p, Of(me)) > 90) continue;
        const double a[3] = { p.x - w.x * .75, p.y - w.y * .75, p.z - w.z * .75 }, b[3] = { p.x + w.x * .75, p.y + w.y * .75, p.z + w.z * .75 };
        DrawBar(sleeve, a, b, THICK[s] * 1.9 / .0165);             // its model has that radius, and 30 cm of length for each metre here
    }
}
void ToHands(Sort s, const V& at) {
    const double a[3] = { at.x, at.y, at.z }, b[3] = { me[0] + ahead[0] * .35, me[1] + .1, me[2] + ahead[1] * .35 };
    if (rope::Far(at, Of(b)) > .05) DrawBar(models[s], a, b, THICK[s]);
}

// ---- the three wires
static bool Triple(uintptr_t m, const char* what, const char* const at[3], V out[3], V* middle) {
    for (int i = 0; i < 3; i++) {
        double p[3];
        if (!World(m, host::At(what, at[i]), p)) return false;
        out[i] = Of(p);
    }
    if (middle) *middle = { (out[0].x + out[1].x + out[2].x) / 3, (out[0].y + out[1].y + out[2].y) / 3, (out[0].z + out[1].z + out[2].z) / 3 };
    return true;
}
static const station::Piece* Piece(uint32_t id) { const tags::Thing* t = tags::Of(id); return t ? station::Of(t->item) : nullptr; }
static bool Steel(uint32_t id) { const tags::Thing* t = tags::Of(id); return t && t->item == "lp_tower_base"; }
bool Strong(uint32_t id) { const station::Piece* p = Piece(id); return p ? p->role != station::HOUSE : Steel(id); }
int Sides(uint32_t id) { const station::Piece* p = Piece(id); return p && p->two ? 2 : 1; }
int SideTo(uint32_t id, uint32_t to) {
    const station::Piece* p = Piece(id);
    const tags::Thing *t = tags::Of(id), *o = tags::Of(to);
    machine::Part b;
    if (!p || !p->two) return 0;
    if (p->role == station::STEP) return !Strong(to);
    return o && machine::Body(t->m, "thing", &b) && (o->at[0] - b.at[0]) * b.forward[0] + (o->at[2] - b.at[2]) * b.forward[2] > 0;
}
uint32_t Place(uint32_t id, int side) { return side ? id | station::BACK : id; }
const char* No(uint32_t a, uint32_t b) {
    const auto step = [](uint32_t id) { const station::Piece* p = Piece(id); return p && p->role == station::STEP; };
    if (Strong(a) == Strong(b)) return nullptr;
    return step(a) || step(b) ? nullptr : "High voltage and the street's wires do not go together. A substation transformer goes between them";
}
bool Pins(uint32_t id, V out[3], V* middle, int side) {
    if (const guests::Thing* g = api::Guests().Of(id); g && g->kind == guests::LINE) {      // also one whose mod has not come back yet: its line stays up
        for (int i = 0; i < 3; i++) out[i] = g->End(i);
        if (middle) *middle = { (out[0].x + out[1].x + out[2].x) / 3, (out[0].y + out[1].y + out[2].y) / 3, (out[0].z + out[1].z + out[2].z) / 3 };
        return true;
    }
    const tags::Thing* t = tags::Of(id);
    if (!t) return false;
    if (t->item == "lp_tower_base") {
        static const char* const ARM[] = { "pin_1", "pin_2", "pin_3" };
        const uintptr_t m = towers::Arm(id);
        return m && Triple(m, "tower_arm", ARM, out, middle);
    }
    if (const station::Piece* p = station::Of(t->item)) {
        static const char* const ENDS[2][3] = { { "a_1", "a_2", "a_3" }, { "b_1", "b_2", "b_3" } };
        return p->role != station::HOUSE && Triple(t->m, t->item.c_str() + 3, ENDS[side && p->two], out, middle);
    }
    static const char* const HIGH[] = { "high_1", "high_2", "high_3" };
    if (t->item == plant::PIECES[plant::FRAME].item) return Triple(t->m, "plant_frame", HIGH, out, middle);
    const bool pole = t->item == "lp_pole";
    if (!pole && t->item != "lp_supply") return false;
    static const char* const ON[2][3] = { { "high_1", "high_2", "high_3" }, { "insulator_1", "insulator_2", "insulator_3" } };
    const double high = pole ? host::At("insulator", "groove").at[1] : 0;
    for (int i = 0; i < 3; i++) {
        double p[3];
        machine::Part b;
        if (!World(t->m, host::At(pole ? "pole" : "supply", ON[pole][i]), p, &b)) return false;
        for (int k = 0; k < 3; k++) p[k] += b.forward[k] * high;      // a pole lies along z: that is its up
        out[i] = Of(p);
    }
    if (middle) *middle = { (out[0].x + out[1].x + out[2].x) / 3, (out[0].y + out[1].y + out[2].y) / 3, (out[0].z + out[1].z + out[2].z) / 3 };
    return true;
}
bool Ready(uint32_t id) {
    if (const poles::Pole* p = poles::Of(id)) return p->state.firm && fit::Ready(id);
    if (const guests::Thing* g = api::Guests().Of(id)) return g->here && g->kind == guests::LINE;
    if (towers::Arm(id)) return true;
    const tags::Thing* t = tags::Of(id);
    machine::Part b;
    if (t && Strong(id) && !Steel(id)) return machine::Body(t->m, "thing", &b) && b.up[1] > .96f;      // it stands, and is not on its side
    if (t && t->item == plant::PIECES[plant::FRAME].item) return plants::Upright(*t);
    return t && t->item == "lp_supply";
}
static bool Flipped(const V p[3], const V q[3]) { return (p[2].x - p[0].x) * (q[2].x - q[0].x) + (p[2].z - p[0].z) * (q[2].z - q[0].z) < 0; }
bool Flipped(uint32_t a, uint32_t b) {
    V p[3], q[3];
    return Pins(a, p) && Pins(b, q) && Flipped(p, q);
}
std::vector<V> Wire(const Span& s, const V a[3], const V b[3], int j) {
    const V &from = a[j], &to = b[Flipped(a, b) ? 2 - j : j];
    return Hang(from, to, s.metres + rope::Far(from, to) - rope::Far(a[1], b[1]), std::clamp((int)(s.metres / 2.5), 3, 26));
}
uint32_t Next() { return next; }
void Open(std::vector<Span> was, uint32_t from) {
    all = std::move(was); next = from; mine = 0; changes++;
    for (const Span& s : all) next = std::max(next, s.id + 1);
    static const char* const FILES[] = { "lp_guide_line.mesh", "lp_wire.mesh", "lp_cable.mesh", "lp_hv_wire.mesh" };
    for (int i = 0; i < 4; i++) models[i] = Model(FILES[i]);
    sleeve = Model("lp_splice.mesh");
}
bool Heavy(const Span& s) { return Strong(s.end[0]) && Strong(s.end[1]); }
bool Between(uint32_t a, uint32_t b) { return std::any_of(all.begin(), all.end(), [&](const Span& s) { return (s.tied[0] || s.tied[1]) && ((s.end[0] == a && s.end[1] == b) || (s.end[0] == b && s.end[1] == a)); }); }
void Add(uint32_t a, uint32_t b, double metres) {
    Span s;
    s.id = next++; s.end[0] = a; s.end[1] = b; s.metres = metres;
    s.side[0] = SideTo(a, b); s.side[1] = SideTo(b, a);
    all.push_back(s);
    changes++;
}
constexpr double SLIPS = 1.5;                                      // m: coming down it draws that much through the ties beyond, so that a new pole need not stand to the centimetre where the old one was
static void Loosen(Span& s, int end, const V& there, const V* other) {      // it comes off there. other: where it is tied yet
    if (s.Up()) { s.metres += SLIPS; if (!end) for (double& k : s.sleeves) k += SLIPS; }
    s.tied[end] = false; changes++; s.moves = true;
    if (!other) {                                                  // it lies on the ground altogether, as it did or right under where it hung
        std::erase_if(s.loose.holds, [](const rope::Hold& h) { return h.kind == rope::TIED; });
        return;
    }
    s.first = 1 - end;
    rope::Line& l = s.loose;
    l = {};
    const int n = std::max(2, (int)std::ceil(s.metres));
    for (int i = 0; i <= n; i++) { const double t = (double)i / n; l.n.push_back({ other->x + (there.x - other->x) * t, other->z + (there.z - other->z) * t }); }
    l.most = n;
    l.holds = { { 0, rope::TIED, s.end[1 - end], *other } };
}
void Fallen(uint32_t on, uint32_t off, bool tied, const V& from, const V& to, double metres) {
    Add(on, off, metres);
    Span& s = all.back();
    Loosen(s, 1, to, &from);
    if (!tied) { s.tied[0] = false; s.loose.holds.clear(); }
}
void Cut(Span& s, int end) {
    V p[3], here{}, other{};
    if (!s.tied[end]) return;
    const bool both = s.Up();
    if (both && !(Pins(s.end[end], p, &here, s.side[end]) && Pins(s.end[1 - end], p, &other, s.side[1 - end]))) return;
    Loosen(s, end, here, both ? &other : nullptr);
}

// ---- what comes down by itself, and how the loose ones lie
void LetGo() { if (Span* s = Get(mine)) { s->loose.Release(); s->moves = true; } mine = 0; }
bool Holds() { return mine != 0; }
void Tick() {
    if (ticks % 10 == 0 && !towers::Waits()) for (Span& s : all) for (int e = 0; e < 2; e++) {
        if (!s.tied[e]) continue;
        V p[3], here{}, there{};
        const bool is = Pins(s.end[e], p, &here, s.side[e]);
        if (s.Up()) {
            const bool other = Pins(s.end[1 - e], p, &there, s.side[1 - e]);
            if (is && other && rope::Far(here, there) < s.metres + .6) continue;
            if (!other) continue;                                  // its turn comes with the other end
            if (is) SayNear(&here.x, "The wire tore off its insulators", 120);
            Loosen(s, e, is ? here : V{ s.shape.empty() ? there.x : s.shape.back().x, 0, s.shape.empty() ? there.z + s.metres : s.shape.back().z }, &there);
        } else if (!is) Loosen(s, e, {}, nullptr);
        else if (!s.loose.holds.empty() && rope::Far(s.loose.holds[0].at, here) > .02) { s.loose.holds[0].at = here; s.loose.Settle(); s.moves = true; }
    }
    if (Span* s = Get(mine)) {
        static int without = 0;
        goods::Thing t;
        without = goods::Swapping() || (goods::Held(&t) && t.kind == goods::WIRE_END) ? 0 : without + 1;
        if (without > 5) { without = 0; LetGo(); }
        s->moves = true;
    }
    for (Span& s : all) if (!s.Up() && (s.moves || ticks % 120 == s.id % 120)) { s.loose.Fall(High); s.shape = s.loose.Shape(High); s.moves = false; }
        else if (s.Up() && ticks % 120 == s.id % 120) { V p[3], a, b; if (Pins(s.end[0], p, &a, s.side[0]) && Pins(s.end[1], p, &b, s.side[1])) s.shape = { a, b }; }
}

// ---- drawn
void Draw() {
    for (const Span& s : all) {
        if (s.Up()) {
            V a[3], b[3];
            if (!Pins(s.end[0], a, nullptr, s.side[0]) || !Pins(s.end[1], b, nullptr, s.side[1])) continue;
            const double far_ = std::min(rope::Flat(a[1], Of(me)), rope::Flat(b[1], Of(me)));
            if (far_ > 600) continue;
            for (int j = 0; j < 3; j++) Strand(Heavy(s) ? HEAVY : WIRE, Wire(s, a, b, j), splices::Shares(s, j));
            continue;
        }
        const std::vector<V>& v = s.shape;
        if (v.size() < 2 || (rope::Flat(v.front(), Of(me)) > 500 && rope::Flat(v.back(), Of(me)) > 500)) continue;
        V p[3], mid{};
        const bool tied = s.tied[s.first] && Pins(s.end[s.first], p, &mid, s.side[s.first]);
        const rope::Hold* hand = nullptr;
        for (const rope::Hold& h : s.loose.holds) if (h.kind == rope::HAND) hand = &h;
        for (int j = 0; j < 3; j++) {
            std::vector<V> l;
            for (size_t i = 0; i < v.size(); i++) {
                const V &c = v[i], &n = v[std::min(i + 1, v.size() - 1)], &o = v[i ? i - 1 : 0];
                const double dx = n.x - o.x, dz = n.z - o.z, d = std::max(.01, std::hypot(dx, dz)), k = tied ? std::clamp(1 - (double)i / 6, 0., 1.) : 0;
                const double h = hand ? std::clamp(std::fabs((double)i - hand->s) / 5, .12, 1.) : 1, side = (j - 1) * .22 * h * (1 - k);
                V q{ c.x - dz / d * side + (tied ? (p[j].x - mid.x) * k : 0), c.y + (tied ? (p[j].y - mid.y) * k : 0), c.z + dx / d * side + (tied ? (p[j].z - mid.z) * k : 0) };
                l.push_back(q);
            }
            Strand(Heavy(s) ? HEAVY : WIRE, l, splices::Shares(s, j));
        }
        if (hand && s.id == mine) ToHands(Heavy(s) ? HEAVY : WIRE, hand->at);
    }
}

// ---- by hand
static uint32_t PoleHere(V* at, int* side, uint32_t to = 0) {      // whose wires are at hand. to: where the one goes that is in the hands
    *side = 0;
    uint32_t best = 0;
    double d = REACH;
    V p[3], m;
    for (const poles::Pole& k : poles::All()) if (std::hypot(k.at[0] - me[0], k.at[2] - me[2]) < 6 && Pins(k.id, p, &m)) for (const V& q : { p[0], p[1], p[2], m }) if (const double f = work::Far(&q.x); f < d) { d = f; best = k.id; *at = m; }
    for (const tags::Thing& t : tags::All()) if (t.item == "lp_supply" && Pins(t.id, p, &m)) if (const double f = work::Far(&m.x); f < d + 1) { d = f; best = t.id; *at = m; }
    const auto near_ = [&](uint32_t id, int s) { if (Pins(id, p, &m, s)) for (const V& q : { p[0], p[1], p[2], m }) if (const double f = work::Far(&q.x); f < d) { d = f; best = id; *at = m; *side = s; } };
    for (const towers::Tower& t : towers::All()) if (std::hypot(t.foot[0] - me[0], t.foot[2] - me[2]) < 9) near_(t.id, 0);
    for (const tags::Thing& t : tags::All()) if (Strong(t.id) && !Steel(t.id) && std::hypot(t.at[0] - me[0], t.at[2] - me[2]) < 9) for (int s = 0; s < Sides(t.id); s++) if (!to || SideTo(t.id, to) == s) near_(t.id, s);
    for (const tags::Thing& t : tags::All()) if (t.item == plant::PIECES[plant::FRAME].item && std::hypot(t.at[0] - me[0], t.at[2] - me[2]) < 9) near_(t.id, 0);
    for (const guests::Thing& g : api::Guests().All()) if (g.here && g.kind == guests::LINE && Pins(g.id, p, &m)) if (const double f = work::Far(&m.x); f < d + 1) { d = f; best = g.id; *at = m; }
    return best;
}
bool Held(HandHeld* h) {
    Span* s = Get(mine);
    if (!s) return false;
    const pull::Grip g = pull::Follow(s->loose, Hands(s->loose), &good);
    if (g == pull::SLIPPED) { LetGo(); goods::UseUp(); work::Changed(); ml->Toast("It is tight: it slipped out of your hands"); return true; }
    V at{};
    int side = 0;
    const uint32_t other = s->end[s->first], pole = PoleHere(&at, &side, other);
    const char* const what = Heavy(*s) ? "High-voltage wire" : "Power wire";
    if ((!pole || pole == other) && splices::End(h, false)) return true;
    if (g == pull::TIGHT && (!pole || pole == other)) { Card(what, "It is tight", nullptr, nullptr, "It is not long enough to go any farther"); return true; }      // beside the insulators it is drawn tight anyway
    if (!pole || pole == other) {
        Card(what, Says("%.0f m of it, tied at the other end", s->metres), nullptr, bucket::Near() && !bucket::Aboard() ? "Climb into the bucket" : nullptr, bucket::Aboard() ? "Bring the bucket up to the crossarm it goes to" : "Take it to the supply, or up in a bucket to the pole it goes to");
        return true;
    }
    V p[3], there{};
    if (!Ready(pole)) { Card("Power wire", poles::Of(pole) ? "This pole has to stand firm and have its three insulators first" : "This does not stand upright"); return true; }
    if (Between(pole, other) && s->end[1 - s->first] != pole) { Card(what, "There is a wire between these two already"); return true; }
    if (!Pins(other, p, &there, s->side[s->first])) return true;
    if (const char* no = No(pole, other)) { Card(what, no); return true; }
    if (SideTo(other, pole) != s->side[s->first]) { Card(what, "Its other end is tied on the far side there", nullptr, nullptr, "Cut it loose there, and tie it on the side that looks here"); return true; }
    const double d = rope::Far(at, there);
    if (d * 1.0005 > s->metres) { if (!splices::End(h, true)) Card(what, "It is too short to reach this pole", nullptr, nullptr, "A splice kit puts a piece on it. It has to hang on the bucket or lie beside you, with a wire trailer no farther than 14 m"); return true; }
    const bool hot = mains::Live(Place(pole, side));
    if (mains::Live(Place(other, s->side[s->first])) && !hot) { Card("Power wire", "The line at its other end is live", nullptr, nullptr, "Switch the supply off first"); return true; }
    if (hot && Strong(pole)) { Card(what, "The wires here are live", nullptr, nullptr, "Switch the off-map power source off first, or open the breaker before it"); return true; }
    if (hot) { const poles::Pole* on = poles::Of(pole); const bool box = !on && tags::Of(pole) && plant::Of(tags::Of(pole)->item) >= 0; Card("Power wire", on ? "The line on this pole is live" : box ? "The wires on this frame are live" : "The supply is on", nullptr, nullptr, on || box ? "Switch the supply off first" : "Switch its breaker off first"); return true; }
    Card(what, work::Share() > 0 ? Says("Tying the wires on, %.0f%%", work::Share() * 100) : "Beside its insulators", "Hold to tie on the three wires");
    if (!work::Takes(0x10000 + pole, 3, h->work_held != 0)) return true;
    s->end[1 - s->first] = pole; s->side[1 - s->first] = side; s->tied[1 - s->first] = true; s->loose = {};
    const double c = pull::SAG_HIGH * .9, was = s->metres;         // it is drawn as tight as it should be, and the rest is cut off
    s->metres = std::min(s->metres, d + 8. / 3 * c * c * d * d * d);
    s->sleeves = splice::Trim(s->sleeves, was, s->metres, s->first == 1);
    mine = 0; changes++;
    goods::UseUp(); work::Changed();
    ml->Toast("The wire is up again");
    return true;
}
bool Cutters(HandHeld* h) {
    V at{};
    int side = 0;
    const uint32_t pole = PoleHere(&at, &side);
    if (!pole) return false;
    Span* best = nullptr;
    int end = 0;
    double off = 9;
    for (Span& s : all) for (int e = 0; e < 2; e++) {
        if (s.end[e] != pole || s.side[e] != side || !s.tied[e]) continue;
        V p[3], o = s.shape.size() > 3 ? s.shape[3] : at;
        if (s.Up()) Pins(s.end[1 - e], p, &o, s.side[1 - e]);
        const double d = std::max(.1, rope::Flat(at, o)), to[3] = { at.x + (o.x - at.x) / d * 1.5, at.y, at.z + (o.z - at.z) / d * 1.5 };
        if (const double a = work::Off(to); a < off) { off = a; best = &s; end = e; }
    }
    if (!best) return false;
    if (mains::Live(Place(pole, side))) { Card("Wire cutters", "The line is live", nullptr, nullptr, Strong(pole) ? "Switch the off-map power source off first, or open the breaker before it" : "Switch the supply off first"); return true; }
    Card("Wire cutters", work::Share() > 0 ? Says("Cutting, %.0f%%", work::Share() * 100) : Says("The wire you look along, %.0f m of it", best->metres), "Hold to cut its three strands", nullptr, best->Up() ? "It falls down on this side, and stays tied at the other" : "It falls down altogether");
    if (work::Takes(0x20000 + best->id * 2 + (uint32_t)end, 1.2, h->work_held != 0)) { Cut(*best, end); ml->Toast("The wire is down on this side"); }
    return true;
}
bool Tells() {                                                     // one stands at a fallen wire, not at its end
    for (const Span& s : all) {
        if (s.Up() || s.shape.size() < 2 || !s.tied[s.first] || s.loose.Near(Of(me), NEAR_LINE, s.shape) < 0) continue;
        Card("Power wire", Says("Its loose end lies %.0f m from here", std::max(2., rope::Flat(s.shape.back(), Of(me)))));
        return true;
    }
    return false;
}
bool Empty(bool pressed, bool held) {
    for (size_t i = 0; i < all.size(); i++) {
        Span& s = all[i];
        if (s.Up() || s.shape.size() < 2) continue;
        const bool tied = s.tied[s.first];
        const V& e = s.shape.back();
        if (tied) {
            if (rope::Flat(e, Of(me)) > NEAR_LINE + .4 || std::fabs(e.y - (me[1] - .9)) > 1.8) continue;
            Card("Power wire", "Its loose end lies here", "Pick it up", nullptr, "Take it back up to a pole, or cut it at its other end and wind it up");
            if (!pressed) return true;
            good = Hands(s.loose);                                 // one takes it where it lies, then it comes along
            if (!s.loose.Grab(s.loose.Len(), e)) { ml->Toast("It does not come along"); return true; }
            if (!goods::TakeUp({ goods::WIRE_END, 0 })) s.loose.Release(); else { mine = s.id; work::Changed(); }
            return true;
        }
        if (s.loose.Near(Of(me), NEAR_LINE, s.shape) < 0) continue;
        double at[3] = { me[0], me[1], me[2] };
        reels::Trailer* t = reels::Near(at, 12);
        if (t && t->high != Heavy(s)) t = nullptr;
        Card("Power wire", work::Share() > 0 ? Says("Winding it up, %.0f%%", work::Share() * 100) : Says("%.0f m of it lie here", s.metres), "Hold to wind it up", nullptr, t && t->metres >= 0 ? "It goes on the reel of the trailer beside you" : "With a wire trailer beside you it would go back on its reel");
        if (work::Takes(0x30000 + s.id, 2.5, held)) { if (t && t->metres >= 0) reels::Use(t->id, -std::max(0., s.metres - SLIPS)); all.erase(all.begin() + (ptrdiff_t)i); changes++; }
        return true;
    }
    return false;
}
}
