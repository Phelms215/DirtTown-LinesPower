#include "bucket.h"
#include "pots.h"
#include "tags.h"
#include "game/hold.h"
#include "work.h"
#include <algorithm>
#include <cmath>
#include <cstring>

using namespace host;
namespace bucket {
constexpr double CHEST = .95;                                      // m the player's place is over the feet
constexpr double UP = 3.3, DOWN = 3, REMOTE = 45;                 // m one climbs up over the steps of a truck, and down: less, so that who got out also gets in again; m the remote control reaches
static All rims;
static uint32_t aboard = 0, near_ = 0, over = 0, remote = 0;      // over: its bucket hangs over the player, too high to climb in
static unsigned remote_at = 0, moved = 0;

const All& Rims() { return rims; }
Rim Strip(uint32_t truck) {
    const auto i = rims.find(truck);
    if (i == rims.end()) return {};
    const Rim r = i->second;
    rims.erase(i);
    work::Changed();
    return r;
}
void Free(uint32_t truck, int hook) { if (const auto r = rims.find(truck); r != rims.end() && hook >= 0 && hook < HOOKS) r->second.hook[hook] = {}; }
void Hang(uint32_t truck, int hook, const goods::Thing& t) { if (truck && hook >= 0 && hook < HOOKS) rims[truck].hook[hook] = { true, t }; }
struct Rests { size_t rock; double at[3]; };
static std::map<uint32_t, std::pair<Floor, std::vector<Rests>>> lying;      // what lies in each bucket, and where the bucket was then
void Open(const All& was) { rims = was; lying.clear(); aboard = near_ = over = remote = 0; moved = 0; }
static trucks::Truck* Of(uint32_t id) { for (trucks::Truck& t : trucks::All()) if (id && t.id == id) return &t; return nullptr; }
trucks::Truck* Aboard() { return Of(aboard); }
trucks::Truck* Near() { return Of(near_); }
trucks::Truck* Over() { return Of(over); }
static bool Has(const trucks::Truck& t) { return host::At(t.figures, "bucket_floor").there; }

bool FloorOf(const trucks::Truck& t, Floor* f) {
    if (!Has(t) || !World(t.m, host::At(t.figures, "bucket_floor"), f->at, &f->body)) return false;
    const Point& in = host::At(t.figures, "bucket_inside");
    f->half[0] = in.at[0] / 2; f->half[1] = in.at[2] / 2;
    return true;
}
static double Dot(const double d[3], const float a[3]) { return d[0] * a[0] + d[1] * a[1] + d[2] * a[2]; }
static bool Inside(const Floor& f) {
    const double d[3] = { me[0] - f.at[0], me[1] - f.at[1], me[2] - f.at[2] };
    return std::fabs(Dot(d, f.body.left)) < f.half[0] + .12 && std::fabs(Dot(d, f.body.forward)) < f.half[1] + .12 && Dot(d, f.body.up) > .3 && Dot(d, f.body.up) < 2.2;
}

// ---- in and out
static bool Clear(const trucks::Truck& t, double x, double z) {    // not on the truck, and in no pole
    machine::Part c;
    if (machine::Body(t.m, "chassis", &c)) {
        const double d[3] = { x - c.at[0], 0, z - c.at[2] };
        if (std::fabs(Dot(d, c.left)) < 1.8 && Dot(d, c.forward) > -7.1 && Dot(d, c.forward) < 6.1) return false;
    }
    return true;
}
static bool Out(const trucks::Truck& t, const Floor& f) {
    double best = 1e9, to[3] = {};
    bool high = false;
    for (double r : { .95, 1.5, 2.4, 3.2 }) for (int i = 0; i < 12; i++) {
        const double a = i * base::PI / 6, x = f.at[0] + std::sin(a) * r, z = f.at[2] + std::cos(a) * r, g = game::Ground(site, x, z);
        if (!std::isfinite(g) || !Clear(t, x, z)) continue;
        if (f.at[1] - g > DOWN) { high = true; continue; }
        const double d = r - .5 * (std::sin(a) * ahead[0] + std::cos(a) * ahead[1]);      // to the side one looks at, if that is free
        if (d < best) { best = d; to[0] = x; to[1] = g; to[2] = z; }
    }
    if (best > 1e8) { ml->Toast(high ? t.rig->crane && std::fabs(t.boom.Turned()) < 42 ? "It is too high to climb out. Turn the boom out beside the truck, there it comes lower" : "It is too high to climb out. Let the bucket down first" : "There is no room to climb out here"); return false; }
    to[1] += .08;
    return goods::Go(to);
}
void Climb() {
    if (ticks < moved + 20) return;
    Floor f;
    if (const trucks::Truck* t = Aboard()) { if (FloorOf(*t, &f) && Out(*t, f)) moved = ticks; return; }
    const trucks::Truck* t = Near();
    if (!t && over) ml->Toast("The bucket hangs too high to climb in. Let it down from the cab, or with the remote control");
    if (!t || !FloorOf(*t, &f)) return;
    const double feet[3] = { f.at[0], f.at[1] + .06, f.at[2] };
    if (goods::Go(feet)) moved = ticks;
}

// ---- the hooks on its rim
static bool HookAt(const trucks::Truck& t, int i, const Floor& f, double at[3], double out[3]) {
    double p[3];
    const Point& h = host::At(t.figures, Says("tool_hook_%d", i + 1).c_str());
    if (!World(t.m, h, p)) return false;
    const double d[3] = { p[0] - f.at[0], p[1] - f.at[1], p[2] - f.at[2] }, x = Dot(d, f.body.left), z = Dot(d, f.body.forward);
    const bool side = std::fabs(x) - f.half[0] > std::fabs(z) - f.half[1];
    for (int k = 0; k < 3; k++) { at[k] = p[k]; out[k] = side ? f.body.left[k] * (x > 0 ? 1 : -1) : f.body.forward[k] * (z > 0 ? 1 : -1); }
    return true;
}
static int LookedAt(const trucks::Truck& t, bool with) {
    Floor f;
    if (aboard && look > -.35) return -1;                          // they hang below the rim: who looks level works at something else
    if (!FloorOf(t, &f)) return -1;
    const auto rim = rims.find(t.id);
    int best = -1;
    double off = aboard ? .75 : 1.5;                                 // from the ground one reaches up to any of them, best to the one looked at
    for (int i = 0; i < HOOKS; i++) {
        double p[3], out[3];
        if ((rim != rims.end() && rim->second.hook[i].has) != with || !HookAt(t, i, f, p, out) || work::Far(p) > (aboard ? 2.1 : 3.2)) continue;
        if (const double a = work::Off(p); a < off) { off = a; best = i; }
    }
    return best;
}
static const trucks::Truck* Beside() { const trucks::Truck* t = Aboard(); return t ? t : Near(); }
bool Hangs(goods::Thing g, bool pressed) {
    const trucks::Truck* t = Beside();
    if (t && g.kind == goods::BOX) if (const int i = LookedAt(*t, true); i >= 0) {      // a box is emptied into the bag that hangs there
        goods::Thing& bag = rims[t->id].hook[i].t;
        const int n = bag.kind == goods::BAG ? std::min(goods::FULL - bag.n, g.n) : 0;
        if (n <= 0) return false;
        Card(goods::Title(g).c_str(), bag.n ? Says("The bag on the bucket has %d", bag.n) : "An empty bag hangs on the bucket", "Fill the bag from it", aboard ? nullptr : "Climb into the bucket");
        if (!pressed) return true;
        bag.n += n;
        if (g.n > n) goods::Swap({ goods::BOX, g.n - n }); else goods::UseUp();
        work::Changed();
        return true;
    }
    if (!t || (g.kind != goods::DRILL && g.kind != goods::CUTTERS && g.kind != goods::REMOTE && g.kind != goods::BAG && g.kind != goods::SPLICE)) return false;
    const int i = LookedAt(*t, false);
    if (i < 0) return false;
    Card(goods::Title(g).c_str(), "A free hook on the bucket", "Hang it there", aboard ? nullptr : "Climb into the bucket");
    if (pressed) { rims[t->id].hook[i] = { true, g }; goods::UseUp(); work::Changed(); }
    return true;
}
bool Takes(bool pressed, bool other) {
    const trucks::Truck* t = Beside();
    if (!t) return false;
    const int i = LookedAt(*t, true);
    if (i < 0) return false;
    Hook& h = rims[t->id].hook[i];
    const bool full = aboard && h.t.kind == goods::BAG && h.t.n > 0;      // from the ground one takes the whole bag, and R always climbs in
    Card(goods::Title(h.t).c_str(), "It hangs on the bucket", full ? "Take an insulator out" : "Take it", aboard ? "Climb out" : "Climb into the bucket");      // R is only ever that
    if (full && pressed) { if (goods::TakeUp({ goods::INSULATOR, 0 })) { h.t.n--; work::Changed(); } }
    else if (pressed) { if (goods::TakeUp(h.t)) { h = {}; work::Changed(); } }
    else if (other) Climb();
    return true;
}

// ---- its levers
bool Lever(const char* name) { return !window && ml->KeyHeld(MOD, name) != 0; }
bool Works(const trucks::Truck& t) { return foot && t.id && t.id == (ticks - remote_at < 3 ? remote : aboard); }      // with the remote in hand the levers of one's own bucket rest
static const char *const OUTWARD = "upper boom up, bucket out", *const BACKWARD = "upper boom down, bucket back";
std::string Keys(const trucks::Truck& t) {
    const auto two = [](const char* a, const char* b, const char* does) { return Key(a) + " " + Key(b) + does; };
    std::string s = two("boom left", "boom right", " turn, ") + two("boom up", "boom down", " boom, ") + two("boom longer", "boom shorter", " length, ");
    s += two(OUTWARD, BACKWARD, t.rig->upper ? " second boom, " : t.rig->turn ? " bucket, " : "");
    if (!t.rig->upper && !t.rig->turn) s = s.substr(0, s.size() - two(OUTWARD, BACKWARD, "").size());
    if (t.rig->crane) s += two("hook up", "hook down", t.line ? " winch, " : " hook, ") + Key("open the hook") + " opens it, ";
    return s + Key("stow everything") + " stows";
}
boom::Wish Levers(const trucks::Truck& t) {
    boom::Wish w;
    if (window) return w;
    const auto axis = [](const char* more, const char* less) { return (double)(Lever(more) - Lever(less)); };
    const bool by_hand = t.id != aboard;
    w.slew = axis("boom left", "boom right"); w.lower = axis("boom up", "boom down"); w.reach = axis("boom longer", "boom shorter");
    if (t.rig->upper) w.upper = axis(OUTWARD, BACKWARD);
    if (t.rig->turn) w.turn = axis(OUTWARD, BACKWARD);
    if (by_hand) w.legs = axis("legs down", "legs up");
    w.fine = slow_pressed; w.stow = stow_pressed;
    if (t.rig->crane) (t.line ? w.winch : w.hoist) = t.line ? axis("hook up", "hook down") : axis("hook down", "hook up");      // with a line on it these keys are the winch's
    return w;
}
static const char* Called(const trucks::Truck& t) {
    const std::string i = t.rig->item;
    return i == "lp_bucket_truck" ? "Bucket truck" : i == "lp_bucket_crane" ? "Bucket and crane truck" : t.rig->crane ? "Crane truck" : "Cherry picker";
}
void Remote(HandHeld* h) {                                         // it stays with the truck it works until one switches it over
    std::vector<trucks::Truck*> near_by;
    for (trucks::Truck& t : trucks::All()) if (std::hypot(t.at[0] - me[0], t.at[2] - me[2]) < REMOTE) near_by.push_back(&t);
    const auto far_ = [](const trucks::Truck* t) { return std::hypot(t->at[0] - me[0], t->at[2] - me[2]); };
    std::sort(near_by.begin(), near_by.end(), [&](const auto* a, const auto* b) { return far_(a) < far_(b); });
    trucks::Truck* best = nullptr;
    for (trucks::Truck* t : near_by) if (t->id == remote) best = t;
    if (!best) best = Aboard();
    if (!best && !near_by.empty()) best = near_by[0];
    if (!best) { Card("Remote control", "There is no truck with a boom within 45 m"); return; }
    const bool more = near_by.size() > 1;
    if (more && h->work_pressed) {                                 // the next in the order they were bought, so that each has its turn
        trucks::Truck *next = nullptr, *first = near_by[0];
        for (trucks::Truck* t : near_by) { if (t->id < first->id) first = t; if (t->id > best->id && (!next || t->id < next->id)) next = t; }
        best = next ? next : first;
    }
    remote = best->id; remote_at = ticks;
    const std::string hangs = pots::Where(best->at, 16);
    Card("Remote control", (best->id == aboard ? std::string("The one you stand in") : Says("%s, %.0f m away", Called(*best), far_(best))) + (hangs.empty() ? "" : ". " + hangs), more ? "Next truck" : nullptr, near_ && !aboard ? "Climb into the bucket" : nullptr,
        best->boom.Bears() ? Keys(*best).c_str() : (Key("legs down") + " puts its legs down").c_str());
}

// What lies in a bucket sleeps there, and the game would leave it hanging in the air when the bucket goes away under it. So it is woken with
// the bucket's own speed: then it comes along
static void Along() {
    constexpr unsigned ROUND = 20;                                 // ticks for all the rocks there are, or it would be felt
    static std::vector<size_t> close;                              // those near a bucket
    const bool look_again = ticks % ROUND == 0;
    if (!lying.empty()) for (size_t n = game::Rocks(site), i = n * (ticks % ROUND) / ROUND, end = n * (ticks % ROUND + 1) / ROUND; i < end; i++) {
        Pose p;
        if (!game::RockAt(site, i, &p)) continue;
        for (const auto& [id, b] : lying) if (const double* at = b.first.at; std::fabs(p.at[0] - at[0]) + std::fabs(p.at[1] - at[1]) + std::fabs(p.at[2] - at[2]) < 5) { close.push_back(i); break; }
    }
    std::vector<Rests> all;
    if (look_again) {
        const int hand = game::Carried(site);
        for (const size_t i : close) if (Pose p; (int)i != hand && game::RockAt(site, i, &p)) all.push_back({ i, { p.at[0], p.at[1], p.at[2] } });
        close.clear();
    }
    std::map<uint32_t, std::pair<Floor, std::vector<Rests>>> now;
    for (const trucks::Truck& t : trucks::All()) {
        Floor f;
        if (std::hypot(t.at[0] - me[0], t.at[2] - me[2]) > 150 || !FloorOf(t, &f)) continue;
        const auto was = lying.find(t.id);
        if (was != lying.end()) {
            const Floor& o = was->second.first;
            const double d[3] = { f.at[0] - o.at[0], f.at[1] - o.at[1], f.at[2] - o.at[2] };
            if (!look_again && std::hypot(d[0], d[1], d[2]) < .008) { now[t.id] = std::move(was->second); continue; }
            for (const Rests& r : was->second.second) {
                Pose p;
                if (std::hypot(d[0], d[1], d[2]) < .004 || !game::RockAt(site, r.rock, &p) || std::hypot(p.at[0] - r.at[0], p.at[1] - r.at[1], p.at[2] - r.at[2]) > .0005) continue;
                const float v[3] = { (float)std::clamp(d[0] * 30, -1.5, 1.5), (float)std::clamp(d[1] * 30, -1.5, 1.5) + .02f, (float)std::clamp(d[2] * 30, -1.5, 1.5) };
                game::RockGo(site, r.rock, v);
            }
        }
        std::vector<Rests> some;
        if (!look_again && was != lying.end()) {                   // it moves: only those that were in it
            for (const Rests& r : was->second.second) if (Pose p; game::RockAt(site, r.rock, &p)) some.push_back({ r.rock, { p.at[0], p.at[1], p.at[2] } });
        }
        std::vector<Rests> in;
        for (const Rests& r : !look_again && was != lying.end() ? some : all) {
            const double d[3] = { r.at[0] - f.at[0], r.at[1] - f.at[1], r.at[2] - f.at[2] }, up = Dot(d, f.body.up);
            if (std::fabs(Dot(d, f.body.left)) < f.half[0] + .1 && std::fabs(Dot(d, f.body.forward)) < f.half[1] + .1 && up > -.1 && up < 1.6) in.push_back(r);
        }
        now[t.id] = { f, std::move(in) };
    }
    lying = std::move(now);
}

void Tick() {
    if (ticks % 60 == 0 && ticks > 300) std::erase_if(rims, [](const auto& r) { return !tags::Of(r.first); });
    Along();
    const uint32_t was = aboard;
    aboard = near_ = over = 0;
    if (!foot) return;
    double best = 2.7;
    for (const trucks::Truck& t : trucks::All()) {
        Floor f;
        if (!FloorOf(t, &f)) continue;
        if (Inside(f)) { if (was != t.id) remote = t.id; aboard = t.id; near_ = over = 0; return; }
        const double feet = me[1] - CHEST, d = std::hypot(f.at[0] - me[0], f.at[2] - me[2]);
        const double up = f.at[1] - feet;
        if (d < best && up < UP && up > -1) { best = d; near_ = t.id; }
        if (d < 2 && up >= UP && up < 6) over = t.id;
    }
}
void Draw() {
    for (const trucks::Truck& t : trucks::All()) {
        const auto rim = rims.find(t.id);
        Floor f;
        if (rim == rims.end() || std::hypot(t.at[0] - me[0], t.at[2] - me[2]) > 120 || !FloorOf(t, &f)) continue;
        for (int i = 0; i < HOOKS; i++) {
            const Hook& h = rim->second.hook[i];
            double p[3], o[3];
            if (!h.has || !HookAt(t, i, f, p, o)) continue;
            const float* u = f.body.up;
            const double s[3] = { u[1] * o[2] - u[2] * o[1], u[2] * o[0] - u[0] * o[2], u[0] * o[1] - u[1] * o[0] };      // to the left of what looks out
            Pose q{};
            // hang: the point on the hook; its up and its out are the model's directions of figures.toml
            double at[3] = { 0, 0, 0 };
            const auto set = [&](float* a, const double* v, double k) { for (int j = 0; j < 3; j++) a[j] = (float)(v[j] * k); };
            const double ud[3] = { u[0], u[1], u[2] };
            switch (h.t.kind) {
            case goods::CUTTERS: set(q.z, ud, 1); set(q.y, o, 1); set(q.x, s, -1); at[2] = .262; break;      // head up, flat against the wall
            case goods::REMOTE: set(q.y, ud, 1); set(q.z, o, 1); set(q.x, s, 1); at[1] = .082; at[2] = -.092; break;
            case goods::SPLICE: set(q.y, ud, 1); set(q.z, o, 1); set(q.x, s, 1); at[1] = .098; at[2] = -.03; break;
            case goods::BAG: set(q.y, ud, 1); set(q.x, o, 1); set(q.z, s, -1); at[1] = -.012; break;
            default: set(q.y, ud, 1); set(q.x, o, 1); set(q.z, s, -1); at[1] = .141; at[2] = -.025; break;
            }
            for (int j = 0; j < 3; j++) q.at[j] = p[j] - q.x[j] * at[0] - q.y[j] * at[1] - q.z[j] * at[2];
            q.at[3] = q.at[2];
            goods::Draw(h.t, q);
        }
    }
}
}
