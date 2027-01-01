#include "goods.h"
#include "bucket.h"
#include "game/hold.h"
#include "tags.h"
#include "work.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <utility>
#include <vector>

using namespace host;
namespace goods {
static_assert(sizeof(HandPose) == sizeof(Pose));
constexpr int BAGS = BAG, BOXES = BAGS + FULL + 1, ALL = BOXES + FULL;      // one tool for each: the plain ones, bags with 0 to 12, boxes with 1 to 12
static Thing Of(int i) { return i < BAGS ? Thing{ (Kind)i, 0 } : i < BOXES ? Thing{ BAG, i - BAGS } : Thing{ BOX, i - BOXES + 1 }; }

// To the game each is a box of this size, and no two are alike. It takes none under 10 cm or 13.5 litres
static HandHalf Half(const Thing& t) {
    switch (t.kind) {
    case DRILL: return { .0637f, .1413f, .1913f };
    case CUTTERS: return { .1613f, .0527f, .2713f };
    case REMOTE: return { .1813f, .1053f, .0957f };
    case INSULATOR: return { .0813f, .0813f, .2613f };
    case GUIDE: return { .2703f, .2703f, .1893f };
    case CABLE: return { .2703f, .2703f, .1943f };
    case GUIDE_OUT: return { .2703f, .2703f, .1853f };
    case CABLE_OUT: return { .2703f, .2703f, .1983f };
    case CABLE_END: return { .1713f, .0913f, .1719f };
    case GUIDE_END: return { .1713f, .0713f, .1719f };
    case WIRE_END: return { .2013f, .0913f, .2027f };
    case HOOKUP_HOUSE: return { .1503f, .2253f, .1003f };
    case HOOKUP_SHOP: return { .3003f, .4503f, .1403f };
    case HOOKUP_METER: return { .4503f, .7003f, .1953f };
    case HOOKUP_MAIN: return { .3003f, .5753f, .1478f };
    case HOOKUP_GUTTER: return { .8003f, .1003f, .1003f };
    case SPLICE: return { .1923f, .1113f, .0853f };
    case FLOOD_LIGHT: return { .5203f, .1553f, .1403f };
    case WALL_LANTERN: return { .1153f, .1953f, .1403f };
    case POST_LAMP: return { 1.1053f, .1103f, .1103f };
    case PATH_LIGHT: return { .1153f, .3153f, .1153f };
    case BAG: return { .0953f, .1413f, .1313f + .0021f * (float)t.n };
    default: return { .2713f, .1513f, .2013f + .0021f * (float)t.n };
    }
}
static float Kg(const Thing& t) {
    static const float KG[] = { 2.2f, 3, 2.5f, 1.6f, 24, 38, 3, 22, 20, 30, 6, 11, 26, 27, 27, 20, 6, 14, 3, 24, 2.5f };
    return t.kind < BAG ? KG[t.kind] : (t.kind == BAG ? 5.f : 4.f) + 1.6f * (float)t.n;
}
// Where the model's own origin is in that box, and which way the model lies in it
struct Lie { float at[3]; bool on_its_side; };
static Lie Lies(Kind k) {
    switch (k) {
    case DRILL: return { { 0, -.0213f, -.076f }, false };
    case CUTTERS: return { { 0, -.034f, -.14f }, false };
    case REMOTE: return { { 0, -.05f, 0 }, false };
    case INSULATOR: return { { 0, -.015f, -.03f }, true };
    case BAG: return { { 0, .129f, 0 }, false };
    case BOX: return { { 0, -.1513f, 0 }, false };
    default: return { { 0, 0, 0 }, false };
    }
}
std::string Id(const Thing& t) {
    static const char* const IDS[] = { "drill", "cutters", "remote", "insulator", "guide_reel", "cable_reel", "guide_end", "wire_end", "guide_out", "cable_out", "cable_end", "hookup_house", "hookup_shop", "hookup_meter", "hookup_main", "hookup_gutter", "splice_kit", "flood_light", "wall_lantern", "post_lamp", "path_light" };
    return "power." + (t.kind < BAG ? std::string(IDS[t.kind]) : (t.kind == BAG ? "bag_" : "box_") + std::to_string(t.n));
}
const char* Title(Kind k) {
    static const char* const T[] = { "Drill", "Wire cutters", "Remote control", "Insulator", "Guide line", "Service cable", "Guide line", "Power wire", "Guide line", "Service cable", "Service cable", "House power hookup, 200 A", "Shop power hookup, 400 A", "Meter cabinet, 1200 A", "Main switch, 1200 A", "Wire gutter", "Splice kit", "Flood light", "Wall lantern", "Post lamp", "Path light", "Bag", "Box of insulators" };
    return T[k];
}
std::string Title(const Thing& t) { return t.kind == BAG ? t.n ? Says("Bag, %d insulators in it", t.n) : "Bag, empty" : t.kind == BOX ? Says("Box, %d insulators in it", t.n) : Title(t.kind); }

static HandGrip Grip(Kind k) {                                     // the left hand first
    constexpr float Q = .7071068f;
    switch (k) {
    case DRILL: return { { 0, 0, 0, 1 }, { { .035f, .045f, .03f, 0 }, { -.01f, -.02f, -.076f, 0 } }, { { -1, 0, 0, 0 }, { 1, 0, 0, 0 } } };
    case CUTTERS: return { { 0, 0, 0, 1 }, { { .088f, -.03f, -.20f, 0 }, { -.088f, -.03f, -.20f, 0 } }, { { -1, 0, 0, 0 }, { 1, 0, 0, 0 } } };
    case REMOTE: return { { 0, 0, 0, 1 }, { { .168f, -.08f, 0, 0 }, { -.168f, -.08f, 0, 0 } }, { { -1, 0, 0, 0 }, { 1, 0, 0, 0 } } };
    case INSULATOR: return { { -Q, 0, 0, Q }, { { .05f, 0, -.05f, 0 }, { -.05f, 0, -.05f, 0 } }, { { -1, 0, 0, 0 }, { 1, 0, 0, 0 } } };
    case GUIDE: case CABLE: case GUIDE_OUT: case CABLE_OUT: return { { 0, Q, 0, Q }, { { 0, 0, .25f, 0 }, { 0, 0, -.25f, 0 } }, { { 0, 1, 0, 0 }, { 0, 1, 0, 0 } } };
    case BAG: return { { 0, Q, 0, Q }, { { 0, .129f, .05f, 0 }, { 0, .129f, -.05f, 0 } }, { { 1, 0, 0, 0 }, { 1, 0, 0, 0 } } };
    // they lean before the chest, their front to whoever carries them, so that their backs go to the wall
    case HOOKUP_HOUSE: return { { 0, 1, 0, 0 }, { { -.15f, .02f, 0, 0 }, { .15f, .02f, 0, 0 } }, { { 1, 0, 0, 0 }, { -1, 0, 0, 0 } } };
    case HOOKUP_SHOP: return { { 0, 1, 0, 0 }, { { -.30f, .16f, 0, 0 }, { .30f, .16f, 0, 0 } }, { { 1, 0, 0, 0 }, { -1, 0, 0, 0 } } };
    case HOOKUP_METER: return { { 0, 1, 0, 0 }, { { -.45f, .36f, .05f, 0 }, { .45f, .36f, .05f, 0 } }, { { 1, 0, 0, 0 }, { -1, 0, 0, 0 } } };
    case HOOKUP_MAIN: return { { 0, 1, 0, 0 }, { { -.30f, .28f, 0, 0 }, { .30f, .28f, 0, 0 } }, { { 1, 0, 0, 0 }, { -1, 0, 0, 0 } } };
    case HOOKUP_GUTTER: return { { 0, 1, 0, 0 }, { { -.35f, -.10f, 0, 0 }, { .35f, -.10f, 0, 0 } }, { { 0, 1, 0, 0 }, { 0, 1, 0, 0 } } };
    case FLOOD_LIGHT: return { { 0, 1, 0, 0 }, { { .12f, -.07f, -.05f, 0 }, { .46f, -.07f, -.05f, 0 } }, { { 0, 1, 0, 0 }, { 0, 1, 0, 0 } } };
    case WALL_LANTERN: return { { 0, 1, 0, 0 }, { { -.09f, -.02f, .02f, 0 }, { .09f, -.02f, .02f, 0 } }, { { 1, 0, 0, 0 }, { -1, 0, 0, 0 } } };
    case POST_LAMP: return { { 0, 1, 0, 0 }, { { -.35f, -.04f, 0, 0 }, { .35f, -.04f, 0, 0 } }, { { 0, 1, 0, 0 }, { 0, 1, 0, 0 } } };
    case PATH_LIGHT: return { { 0, 0, 0, 1 }, { { .02f, .05f, 0, 0 }, { -.02f, -.08f, 0, 0 } }, { { -1, 0, 0, 0 }, { 1, 0, 0, 0 } } };
    case SPLICE: return { { 0, 0, 0, 1 }, { { .045f, .098f, 0, 0 }, { -.045f, .098f, 0, 0 } }, { { -1, 0, 0, 0 }, { 1, 0, 0, 0 } } };
    case BOX: return { { 0, 0, 0, 1 }, { { .27f, .03f, 0, 0 }, { -.27f, .03f, 0, 0 } }, { { -1, 0, 0, 0 }, { 1, 0, 0, 0 } } };
    default: return { { 0, 0, 0, 1 }, { { .12f, 0, 0, 0 }, { -.12f, 0, 0, 0 } }, { { 0, 1, 0, 0 }, { 0, 1, 0, 0 } } };
    }
}

// ---- drawn
static int models[KINDS], bit = -1, guide_line = -1, wire = -1, cable = -1;
static float out[3];
static double bit_turn = 0;
void Shift(const float by[3], double turn) { memcpy(out, by, sizeof out); bit_turn = turn; }
static void Coil(const Pose& p, int model, double r, double thick) {      // some turns of line, as one holds them
    for (int ring = 0; ring < 4; ring++) {
        double was[3] = {};
        for (int i = 0; i <= 14; i++) {
            const double a = i * 2 * base::PI / 14, x = (r - ring * .012) * std::cos(a), z = (r - ring * .012) * std::sin(a) * .8, y = (ring - 1.5) * thick * 1.7;
            double now[3];
            for (int k = 0; k < 3; k++) now[k] = p.at[k] + p.x[k] * x + p.y[k] * y + p.z[k] * z;
            if (i) DrawBar(model, was, now, thick);
            memcpy(was, now, sizeof was);
        }
    }
}
void Draw(const Thing& t, const Pose& p) {
    if (t.kind == GUIDE_END) { Coil(p, guide_line, .15, .011); return; }
    if (t.kind == CABLE_END) { Coil(p, cable, .15, .015); return; }
    if (t.kind == WIRE_END) { Coil(p, wire, .18, .02); return; }
    game::Draw(site, models[t.kind], p);
    if (t.kind == DRILL) {
        Pose b = p;
        const float c = (float)std::cos(bit_turn), s = (float)std::sin(bit_turn);
        for (int i = 0; i < 3; i++) {
            b.x[i] = p.x[i] * c + p.y[i] * s; b.y[i] = p.y[i] * c - p.x[i] * s;
            b.at[i] = p.at[i] + .088 * (p.y[i] - b.y[i]);
        }
        b.at[3] = b.at[2];
        game::Draw(site, bit, b);
    }
}
static void DrawIt(const Thing& t, const HandPose* at, int held) {
    Pose p;
    memcpy(&p, at, sizeof p);
    const Lie l = Lies(t.kind);
    for (int i = 0; i < 3; i++) p.at[i] += p.x[i] * l.at[0] + p.y[i] * l.at[1] + p.z[i] * l.at[2] + (held ? out[i] : 0);
    if (l.on_its_side) for (int i = 0; i < 3; i++) { const float y = p.y[i]; p.y[i] = p.z[i]; p.z[i] = -y; }
    p.at[3] = p.at[2];
    if (!held) { const double was = bit_turn; bit_turn = 0; Draw(t, p); bit_turn = was; } else Draw(t, p);
}

// ---- telling Hand Tools of them
static int now_held = -1;
static unsigned held_at = 0;
bool Held(Thing* t) {
    if (now_held < 0 || ticks - held_at > 2) return false;
    *t = Of(now_held);
    return true;
}
template <int I> static void HeldOne(HandHeld* h) {
    if (h->site != site || !ticks) return;
    now_held = I; held_at = ticks;
    out[0] = out[1] = out[2] = 0;
    work::Held(Of(I), h);
}
template <int I> static void DrawOne(uintptr_t s, const HandPose* at, int held) { if (s == site && ticks) DrawIt(Of(I), at, held); }
static void LetGo(uintptr_t) { now_held = -1; work::LetGo(); }
template <int... I> static void Tell(std::integer_sequence<int, I...>) {
    static void (*const held[])(HandHeld*) = { HeldOne<I>... };
    static void (*const draw[])(uintptr_t, const HandPose*, int) = { DrawOne<I>... };
    static const char* const WORDS[] = { "tool", "tool", "tool", "insulator", "reel", "reel", "line", "wire", "reel", "reel", "wire", "box ", "box ", "box ", "box ", "duct", "box ", "lamp", "lamp", "lamp", "lamp", "bag ", "box " };
    for (int i = 0; i < ALL; i++) {
        const Thing g = Of(i);
        const std::string id = Id(g);
        HandTool t{};
        t.id = id.c_str();
        t.word = g.kind == INSULATOR ? "item" : WORDS[g.kind];
        t.half = Half(g); t.kg = Kg(g); t.grip = Grip(g.kind);
        t.held = held[i]; t.draw = draw[i]; t.let_go = LetGo;
        if (!hands->AddTool(&t)) ml->Log(MOD, "Hand Tools did not take %s", id.c_str());
    }
}
void Join() { Tell(std::make_integer_sequence<int, ALL>{}); }

// ---- in and out of the hands
static struct { bool on = false; Thing t; int tries = 0; } swap;
bool TakeUp(const Thing& t) { return hands->TakeUp(site, Id(t).c_str()) != 0; }
static unsigned ours = 0;                                          // when this mod last put something in or out of the hands
void UseUp() { ours = ticks; if (const int c = game::Carried(site); c >= 0) game::RemoveRock(site, (size_t)c); now_held = -1; }
void Swap(const Thing& t) { UseUp(); swap = { true, t, 0 }; if (TakeUp(t)) swap.on = false; }
bool Swapping() { return swap.on; }

bool Go(const double feet[3]) {
    Thing t;
    const bool has = Held(&t);
    if (!game::SetPlayer(site, feet, (float)std::atan2(ahead[0], ahead[1]))) return false;
    if (has) { UseUp(); swap = { true, t, 0 }; }                   // the game takes it out of the hands: a tick later they have it again
    return true;
}

struct Waiting { Thing t; double at[3]; float yaw; int tries; };
static std::vector<Waiting> waiting;
static bool Try(Waiting& w) {
    const HandHalf h = Half(w.t);
    const double at[3] = { w.at[0], w.at[1] + h.y + .01 + .05 * w.tries, w.at[2] };
    if (game::AddPiece(site, { h.x, h.y, h.z }, Kg(w.t), at, w.yaw)) return true;
    w.tries = std::min(w.tries + 1, 40);
    return false;
}
bool Put(const Thing& t, const double at[3], double yaw_) {
    Waiting w{ t, { at[0], at[1], at[2] }, (float)yaw_, 0 };
    if (Try(w)) return true;
    waiting.push_back(w);
    return false;
}
static int KindOf(size_t rock);
// A bucket that moves briskly carries its rider along, but what they hold drags behind, goes through its floor, and the game takes it
// for lost. It is put back into their hands. Who drops it themselves has it right before them
static void KeepAboard() {
    static int had = -1;
    static unsigned at = 0;
    if (carried >= 0) { had = now_held; at = ticks; return; }
    if (had < 0) return;
    const Thing t = Of(had);
    had = -1;
    if (ticks - at > 3 || ticks - ours <= 4 || swap.on || !bucket::Aboard()) return;
    size_t rock;
    Thing found;
    double p[3];
    if (!Nearest(&t, 1, 4, &rock, &found, p) || std::hypot(p[0] - me[0], p[1] - me[1], p[2] - me[2]) < .95) return;
    game::RemoveRock(site, rock);
    swap = { true, t, 0 };
}
static int KindOf(size_t rock) {
    for (int i = 0; i < ALL; i++) { const HandHalf h = Half(Of(i)); if (game::IsPiece(site, rock, { h.x, h.y, h.z })) return i; }
    return -1;
}
// A map has ten thousand loose rocks and a handful of these. So the rocks are gone through once a tick, for all who ask, and again when there
// are more or fewer of them. Whoever uses one looks at it with KindOf first
static const std::vector<size_t>& Pieces() {
    static std::vector<size_t> v;
    static uintptr_t of = 0;
    static unsigned at = 0;
    static size_t n = 0;
    if (of == site && at == ticks && n == game::Rocks(site)) return v;
    of = site; at = ticks; n = game::Rocks(site);
    game::Pieces(site, &v);
    return v;
}
std::vector<Lying> All(Kind k) {
    std::vector<Lying> v;
    const std::vector<size_t>& pieces = Pieces();
    for (size_t at = pieces.size(); at-- > 0;) {
        const size_t i = pieces[at];
        Pose p;
        if ((int)i == carried) continue;
        if (const int n = KindOf(i); n < 0 || Of(n).kind != k || !game::RockAt(site, i, &p)) continue;
        v.push_back({ i, { p.at[0], p.at[1], p.at[2] }, (float)std::atan2(p.z[0], p.z[2]) });
    }
    return v;
}
void Take(size_t rock) { game::RemoveRock(site, rock); }
bool What(size_t rock, Thing* t) { const int n = KindOf(rock); if (n < 0) return false; *t = Of(n); return true; }
bool Named(const std::string& id, Thing* t) {
    for (int i = 0; i < ALL; i++) if (Id(Of(i)) == id) { *t = Of(i); return true; }
    return false;
}
bool Nearest(const Thing* sorts, int n, double within, size_t* rock, Thing* out_, double at[3]) {
    bool found = false;
    for (const size_t i : Pieces()) {
        Pose p;
        if ((int)i == carried || !game::RockAt(site, i, &p)) continue;
        const double d = std::hypot(p.at[0] - me[0], p.at[1] - (me[1] - .5), p.at[2] - me[2]);
        if (!(d < within)) continue;
        const int k = KindOf(i);
        if (k < 0) continue;
        const Thing t = Of(k);
        for (int s = 0; s < n; s++) if (sorts[s].kind == t.kind && (sorts[s].n < 0 || sorts[s].n == t.n)) { within = d; *rock = i; *out_ = t; for (int j = 0; j < 3; j++) at[j] = p.at[j]; found = true; break; }
    }
    return found;
}

// ---- what is delivered: a crate that lies still is set down as what is in it
static void Unpack() {
    static const struct { const char* item; struct { Thing t; const char* point; } in[4]; int n; } CRATES[] = {
        { "lp_reels", { { { GUIDE, 0 }, "piece_1" }, { { GUIDE, 0 }, "piece_2" } }, 2 },
        { "lp_cables", { { { CABLE, 0 }, "piece_1" }, { { CABLE, 0 }, "piece_2" } }, 2 },
        { "lp_insulators", { { { BOX, FULL }, "piece_1" }, { { BOX, FULL }, "piece_2" } }, 2 },
        { "lp_splices", { { { SPLICE, 0 }, "piece_1" }, { { SPLICE, 0 }, "piece_2" }, { { SPLICE, 0 }, "piece_3" }, { { SPLICE, 0 }, "piece_4" } }, 4 },
        { "lp_tools", { { { DRILL, 0 }, "drill" }, { { CUTTERS, 0 }, "cutters" }, { { BAG, 0 }, "bag" }, { { REMOTE, 0 }, "remote" } }, 4 },
        { "lp_hookup_house", { { { HOOKUP_HOUSE, 0 }, "piece_house" } }, 1 }, { "lp_hookup_shop", { { { HOOKUP_SHOP, 0 }, "piece_shop" } }, 1 },
        { "lp_hookup_warehouse", { { { HOOKUP_METER, 0 }, "piece_meter" }, { { HOOKUP_MAIN, 0 }, "piece_main" }, { { HOOKUP_GUTTER, 0 }, "piece_gutter" } }, 3 },
        { "lp_flood_lights", { { { FLOOD_LIGHT, 0 }, "piece_1" }, { { FLOOD_LIGHT, 0 }, "piece_2" } }, 2 }, { "lp_wall_lanterns", { { { WALL_LANTERN, 0 }, "piece_1" }, { { WALL_LANTERN, 0 }, "piece_2" } }, 2 },
        { "lp_post_lamps", { { { POST_LAMP, 0 }, "piece_1" }, { { POST_LAMP, 0 }, "piece_2" } }, 2 }, { "lp_path_lights", { { { PATH_LIGHT, 0 }, "piece_1" }, { { PATH_LIGHT, 0 }, "piece_2" }, { { PATH_LIGHT, 0 }, "piece_3" }, { { PATH_LIGHT, 0 }, "piece_4" } }, 4 } };
    static uintptr_t was = 0;
    static double p0[3];
    static int still = 0;
    for (size_t i = 0; i < game::Machines(site); i++) {
        const uintptr_t m = game::Machine(site, i);
        const auto* crate = &CRATES[0];
        double at[3];
        for (; crate != std::end(CRATES); crate++) if (machine::Is(m, crate->item)) break;
        if (crate == std::end(CRATES) || !game::Where(m, at)) continue;
        const double moved = std::fabs(at[0] - p0[0]) + std::fabs(at[1] - p0[1]) + std::fabs(at[2] - p0[2]);
        if (m != was || !(moved <= .02)) { was = m; memcpy(p0, at, sizeof p0); still = 0; return; }
        if (++still < 4) return;
        was = 0;
        double to[4][3];
        float turn = 0;
        game::Yaw(site, i, &turn);
        for (int k = 0; k < crate->n; k++) {
            if (!World(m, host::At(crate->item + 3, crate->in[k].point), to[k])) memcpy(to[k], at, sizeof at);
            // apart from each other, and not on the ground under a truck's bed when the crate lies on one
            const double x = to[k][0] - at[0], z = to[k][2] - at[2], g = game::Ground(site, to[k][0], to[k][2]);
            to[k][0] = at[0] + x * 1.35; to[k][2] = at[2] + z * 1.35;
            to[k][1] = std::isfinite(g) && at[1] - g < .7 ? g : at[1] - .05;
        }
        if (!game::SendBack(site, i)) return;
        for (int k = 0; k < crate->n; k++) Put(crate->in[k].t, to[k], turn);
        return;
    }
    was = 0;
}
void Open() {
    now_held = -1; swap = {}; waiting.clear(); bit_turn = 0;
    static const char* const FILES[] = { "lp_drill", "lp_cutters", "lp_remote", "lp_insulator", "lp_guide_reel", "lp_reel", nullptr, nullptr, "lp_guide_reel", "lp_reel", nullptr, "lp_wall_house", "lp_wall_shop", "lp_wall_meter", "lp_wall_main", "lp_wall_gutter", "lp_splice_kit", "lp_lamp_flood_carried", "lp_lamp_lantern_carried", "lp_lamp_post_carried", "lp_lamp_path_carried", "lp_bag", "lp_insulator_box" };
    for (int k = 0; k < KINDS; k++) models[k] = FILES[k] ? Model((std::string(FILES[k]) + ".mesh").c_str()) : -1;
    bit = Model("lp_drill_bit.mesh"); guide_line = Model("lp_guide_line.mesh"); wire = Model("lp_wire.mesh"); cable = Model("lp_cable.mesh");
}
void Tick() {
    KeepAboard();
    if (swap.on && (TakeUp(swap.t) || ++swap.tries > 40)) {
        if (swap.tries > 40) { const double at[3] = { me[0], me[1] - .6, me[2] }; Put(swap.t, at, yaw); }
        swap.on = false;
    }
    if (ticks % 15) return;
    Unpack();
    std::erase_if(waiting, Try);
}
}
