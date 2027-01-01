#include "lamps.h"
#include "api.h"
#include "bucket.h"
#include "cables.h"
#include "mains.h"
#include "meters.h"
#include "net/plant.h"
#include "plan.h"
#include "tags.h"
#include "wires.h"
#include "work.h"
#include "../third_party/builder/builder.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <map>
#include <set>

using namespace host;
namespace lamps {
static_assert(goods::PATH_LIGHT - goods::FLOOD_LIGHT == PATH - FLOOD);
constexpr double REACH = 2.2, WALL = 3.2;                          // m one reaches to one; and to a wall one looks at
constexpr float GLOW = 6;                                          // times the color of its glass
constexpr double SEEN[KINDS] = { 600, 600, 300, 200, 250, 150 };   // m from which it is drawn
constexpr const char *TRAILERS = "lp_light_trailer", *ROADS = "lp_road_light";
static Book book;
static Masts masts;
static int lit[KINDS], stands[KINDS];
static std::map<uint32_t, int> cranked;                            // for how many more ticks the rams of a trailer's mast are asked
static std::set<uint32_t> met;                                     // the trailers whose mast was looked at once
struct Cord { Fed fed; std::vector<V> shape; V from{}; };          // shape: of a flood light's cord, over the ground
static std::map<uint32_t, Cord> cords;
static std::vector<Feeder> feeders, outlets;                       // outlets: those of them that Builder has
static struct Ghost { Lamp l; unsigned when = 0; } ghost;          // where the one in the hands would go
static int still = 0;                                              // for how many ticks the player has been as high as now

// ---- a fault in here puts out the lights, and nothing else
static bool broken = false;
static bool Guarded(void (*f)(void*), void* p) { __try { f(p); return true; } __except (EXCEPTION_EXECUTE_HANDLER) { return false; } }
template <class F> static void Safe(const char* doing, F f) {
    if (broken || Guarded([](void* p) { (*(F*)p)(); }, &f)) return;
    broken = true;
    ml->Log(MOD, "the lights are off until this map is opened again: something went wrong while %s", doing);
}

void Open(const base::Data& d) {
    static const char* const LIT[] = { "trailer", "road", "flood", "lantern", "post", "path" };
    broken = false; still = 0; ghost = {}; cords.clear(); feeders.clear(); outlets.clear(); cranked.clear(); met.clear();
    book.Open(d); masts.Open(d);
    for (int k = 0; k < KINDS; k++) { lit[k] = Model(Says("lp_lit_%s.mesh", LIT[k]).c_str()); stands[k] = k < FLOOD ? -1 : Model(Says("lp_lamp_%s.mesh", LIT[k]).c_str()); }
}
void Save(base::Data* d) {
    book.Save(d);
    std::vector<uint32_t> there;
    for (const tags::Saved& t : tags::Keep()) if (t.item == TRAILERS) there.push_back(t.id);      // also of those not found again yet
    masts.Save(d, there);
}

// ---- road lights
std::vector<uint32_t> Roads() { std::vector<uint32_t> v; for (const tags::Thing& t : tags::All()) if (t.item == ROADS) v.push_back(t.id); return v; }
std::vector<Pair> Cables() {
    const std::vector<uint32_t> all = Roads();
    const auto is = [&](uint32_t id) { return std::find(all.begin(), all.end(), id) != all.end(); };
    std::vector<Pair> v;
    for (const cables::Cable& c : cables::All()) if (c.Up() && (is(c.end[0].id) || is(c.end[1].id))) v.push_back({ c.end[0].id, c.end[1].id });
    return v;
}

// ---- what the others are plugged in to
static std::string Lower(std::string s) { if (!s.empty()) s[0] = (char)std::tolower((unsigned char)s[0]); return s; }
static void Outlets() {                    // of the mod Builder, when it is there
    static const BuilderApi* builder = nullptr;
    static std::vector<BuilderThing> things;
    outlets.clear();
    if (!builder) builder = BuilderBind();
    if (!builder || builder->version < 2) return;
    things.resize((size_t)std::clamp(builder->Things(nullptr, 0), 0, 20000));
    const int n = std::min((int)things.size(), builder->Things(things.data(), (int)things.size()));
    for (int i = 0; i < n; i++) {
        const BuilderThing& o = things[(size_t)i];
        if (!o.in || (strncmp(o.kind, "outlet", sizeof o.kind) && strncmp(o.kind, "outlet.gfci", sizeof o.kind)) || !std::isfinite(o.at[0] + o.at[1] + o.at[2])) continue;      // the 240 V one has another plug
        outlets.push_back({ o.plan, { o.at[0], o.at[1], o.at[2] }, o.works != 0, "outlet", "It is plugged in to an outlet without power" });
    }
}
static void Gather() {
    feeders.clear();
    const auto add = [&](uint32_t id, const V& at, bool live, const std::string& title, const std::string& why) { feeders.push_back({ id, at, live, title, live ? "" : "It is plugged in to the " + title + ". " + why }); };
    for (const tags::Thing& t : tags::All()) {
        mains::Own own;
        const bool gear = t.item == plant::PIECES[plant::SWITCHGEAR].item;
        if (t.item == ROADS || (!gear && (!mains::Ours(t.item, &own) || own.line))) continue;
        double p[3];
        if (!World(t.m, host::At(t.item.c_str() + 3, gear ? "breaker" : own.source ? "plug_1" : "meter"), p)) continue;
        if (own.source) add(t.id, wires::Of(p), mains::On(t.id), "generator", "It does not run");
        else add(t.id, wires::Of(p), mains::Has(t.id), gear ? "factory's switchgear" : Lower(own.title), mains::Why(t.id));
    }
    for (const mounts::Mount& m : meters::All()) add(m.id, m.Meter(), mains::Has(m.id), "power hookup", mains::Why(m.id));
    for (const guests::Thing& g : api::Guests().All()) if (g.here) {
        if (g.kind == guests::BUILDING) add(g.id, g.Hand(), mains::Has(g.id), g.title, mains::Why(g.id));
        else if (g.kind == guests::LOW) add(g.id, g.Hand(), mains::On(g.id), g.title, "It is switched off");
    }
    if (ticks % 60 < 30) { Outlets(); }
    feeders.insert(feeders.end(), outlets.begin(), outlets.end());
}
static std::vector<V> Lies(const V& a, const V& b) {               // along the ground, and up to the plug
    std::vector<V> v;
    const int n = std::max(1, (int)std::ceil(rope::Flat(a, b)));
    const double low = std::min(b.y, wires::High(b.x, b.z) + .02);
    for (int i = 0; i <= n; i++) { const double t = (double)i / n, x = a.x + (b.x - a.x) * t, z = a.z + (b.z - a.z) * t; v.push_back({ x, std::max(wires::High(x, z) + .02, a.y + .02 + (low - a.y - .02) * t), z }); }
    v.push_back(b);
    return v;
}
static void Connect() {
    Gather();
    const std::vector<Fed> now = Plug(book.All(), feeders);
    std::map<uint32_t, Cord> next;
    for (size_t i = 0; i < now.size(); i++) {
        const Lamp& l = book.All()[i];
        Cord& c = next[l.id];
        c.fed = now[i];
        if (l.kind != FLOOD || c.fed.by < 0) continue;
        c.from = feeders[(size_t)c.fed.by].at;
        const auto was = cords.find(l.id);
        c.shape = was != cords.end() && !was->second.shape.empty() && rope::Far(was->second.from, c.from) < .05 && ticks % 600 > 30 ? std::move(was->second.shape) : Lies(l.at, c.from);      // now and then anew: somebody may have dug there
    }
    cords = std::move(next);
}
static const Fed& Of(const Lamp& l) { static const Fed none; const auto i = cords.find(l.id); return i == cords.end() ? none : i->second.fed; }
static bool On(const Lamp& l) { return l.on && Of(l).live; }

// ---- the trailer's mast
static void Raise() {
    for (const tags::Thing& t : tags::All()) if (t.item == TRAILERS) {
        double low = 0, high = 0;
        float ask[2];
        bool there = machine::Joint(t.m, "mast_a", &low) && machine::Joint(t.m, "mast_b", &high);
        if (there) {
            if (met.insert(t.id).second && low + high > STROKE) masts.Set(t.id, true);      // it was up, and no save of ours says so
            Cranks(masts.Up(t.id), low, high, ask);
            int& left = cranked[t.id];
            if (ask[0] != 0 || ask[1] != 0) left = 30;
            if (left <= 0) continue;
            left--;
            there = machine::Ram(t.m, "mast_a_ram", ask[0]) && machine::Ram(t.m, "mast_b_ram", ask[1]);
        }
        static bool said = false;
        if (!there && !said) { said = true; ml->Log(MOD, "the mast of the light trailer cannot be moved in this version of the game"); }
    }
}
static void Towed() {                                              // one drives off with the mast up
    static std::set<uint32_t> told;
    for (const tags::Thing& t : tags::All()) if (t.item == TRAILERS) {
        if (!machine::Occupied(t.m) || !masts.Up(t.id)) told.erase(t.id);
        else if (told.insert(t.id).second) SayNear(t.at, "The mast of the light trailer is still up. Crank it down before you drive", 30);
    }
}
void Tick() {
    static double was = 0;
    still = std::fabs(me[1] - was) < .01 ? still + 1 : 0;
    was = me[1];
    Safe("the mast of a light trailer was moved", Raise);
    if (ticks % 30 != 15) return;
    Safe("a light trailer was looked at", Towed);
    Safe("the lights were plugged in", [] { if (!book.All().empty()) Connect(); else cords.clear(); });
}

std::vector<Lit> Shining() {
    std::vector<Lit> v;
    for (const Lamp& l : book.All()) if (!broken && On(l)) for (int i = 0; i < What(l.kind).heads; i++) v.push_back({ l.id, l.kind, From(What(l.kind), i, l.at, l.yaw) });
    for (const tags::Thing& t : tags::All()) {
        const bool trailer = t.item == TRAILERS;
        machine::Part b;
        if (broken || (!trailer && t.item != ROADS) || !(trailer ? mains::On(t.id) : mains::Has(t.id)) || !machine::Body(t.m, trailer ? "mast_b" : "thing", &b)) continue;
        const Sort& s = What(trailer ? TRAILER : ROAD);
        for (int i = 0; i < s.heads; i++) {
            const Shine& h = s.head[i];
            double p[3], to[3];
            machine::Place(b, h.at, p);
            for (int k = 0; k < 3; k++) to[k] = b.left[k] * h.to[0] + b.up[k] * h.to[1] + b.forward[k] * h.to[2];
            v.push_back({ t.id, s.kind, { wires::Of(p), wires::Of(to) } });
        }
    }
    return v;
}

// ---- one in the hands
static bool Ground(Kind k, Lamp* l, std::string* no) {             // before one's feet, on the ground or on the floor one stands on
    const double feet = me[1] - .95, x = me[0] + ahead[0] * 1.2, z = me[2] + ahead[1] * 1.2, g = game::Ground(site, x, z), own = game::Ground(site, me[0], me[2]);
    if (!std::isfinite(g) || !std::isfinite(own)) { *no = "There is no ground there"; return false; }
    *l = { 0, k, { x, g, z }, std::atan2(ahead[0], ahead[1]), true };
    const double up = feet - own;
    if (bucket::Aboard()) *no = "Climb out of the bucket first";
    else if (up > .7) *no = "Stand on the ground, or on a floor that is low";
    else if (up > .07) { if (still < 10) *no = "Stand still for a moment"; l->at.y = std::max(g, feet); }
    else if (std::fabs(g - own) > .5) *no = "It is too steep there";
    if (no->empty()) for (const Lamp& o : book.All()) if (o.kind != LANTERN && rope::Far(o.at, l->at) < (k == FLOOD || o.kind == FLOOD ? .6 : .3)) *no = "There is a light here already";
    return true;
}
static bool OnWalls(Lamp* l, std::string* no) {
    const double c = std::cos(look), eye[3] = { me[0], me[1] + .55, me[2] };
    double near_ = 99;
    for (const plan::Side& s : plan::Walls()) {
        V at;
        double turned = 0;
        std::string why;
        const bool on = OnWall(s.wall, wires::Of(eye), { ahead[0] * c, std::sin(look), ahead[1] * c }, WALL, &at, &turned, &why);
        if (!on && why.empty()) continue;
        const double d = on ? rope::Flat(at, wires::Of(me)) : 90;
        if (d > near_) continue;
        near_ = d;
        *l = { 0, LANTERN, at, turned, true };
        *no = on && !s.there ? "This wall is not built yet" : why;
        if (!no->empty()) continue;
        for (const Lamp& o : book.All()) if (o.kind == LANTERN && rope::Far(o.at, at) < .4) *no = "There is a light here already";
        for (const mounts::Mount& m : meters::All()) for (const mounts::Part p : mounts::Parts(m.sort)) {
            const mounts::Piece& k = mounts::What(p);
            const V q = m.Middle(p);
            if (rope::Flat(q, at) < k.half[0] + WALL_HALF[0] + k.half[2] && std::fabs(q.y - at.y) < k.half[1] + WALL_HALF[1]) *no = "There is a power hookup in the way";
        }
    }
    return near_ < 99;
}
static bool Hold(Kind k, HandHeld* h) {
    const Sort& s = What(k);
    Lamp l;
    std::string no;
    const std::string plug = Says("It plugs in by itself to a running generator, a power hookup or an outlet within %.0f m", s.cord);
    if (!(k == LANTERN ? OnWalls(&l, &no) : Ground(k, &l, &no))) { Card(s.title, !no.empty() ? no : "It goes on the wall of a building", nullptr, nullptr, no.empty() ? planner ? "Look at a wall that is built" : "It needs the mod Planner: draw a building there, and build it" : nullptr); return true; }
    if (!no.empty()) { Card(s.title, no); return true; }
    ghost = { l, ticks };
    Card(s.title, k == LANTERN ? "It goes on this wall" : "It goes here", k == LANTERN ? "Hang it there" : "Set it up here", nullptr, plug.c_str());
    if (!h->work_pressed) return true;
    book.Add(k, l.at, l.yaw);
    ghost = {};
    goods::UseUp(); work::Changed();
    Connect();
    return true;
}
bool Held(const goods::Thing& t, HandHeld* h) {
    if (t.kind < goods::FLOOD_LIGHT || t.kind > goods::PATH_LIGHT) return false;
    const Kind k = (Kind)(FLOOD + (t.kind - goods::FLOOD_LIGHT));
    Safe("a light was carried to its place", [&] { Hold(k, h); });
    if (broken) Card(What(k).title, "The lights are off until this map is opened again");
    return true;
}

// ---- with empty hands
static bool AtHand(const tags::Thing& t, const char* name, double arm, double off) { double p[3]; return World(t.m, host::At(t.item.c_str() + 3, name), p) && work::Far(p) < arm && work::Off(p) < off; }
static bool Trailer(const tags::Thing& t, bool pressed) {
    const bool on = mains::On(t.id), up = masts.Up(t.id);
    if (AtHand(t, "winch", 1.8, .45)) {
        double low = 0, high = 0;
        machine::Joint(t.m, "mast_a", &low); machine::Joint(t.m, "mast_b", &high);
        const bool there = up ? low + high > 2 * STROKE - .05 : low + high < .05;
        Card("Light trailer", up ? there ? "Its mast is up" : "Its mast goes up" : there ? "Its mast is down" : "Its mast comes down", up ? "Crank the mast down" : "Crank the mast up", nullptr, up ? "Crank it down before you tow the trailer" : "Park it on level ground first");
        if (pressed) { masts.Set(t.id, !up); work::Changed(); }
        return true;
    }
    if (!AtHand(t, "start", 1.8, .5)) return false;
    Card("Light trailer", on ? "Its generator runs, and its four lamps are on" : "It is off", on ? "Switch it off" : "Switch it on", nullptr, up ? nullptr : "Its mast is down. The crank is on the mast");
    if (pressed) mains::Switch(t.id, !on);
    return true;
}
static bool Road(const tags::Thing& t, bool pressed, bool other) {
    if (!AtHand(t, "meter", 2, .5)) return false;
    const std::vector<uint32_t> row = Row(t.id, Roads(), Cables());
    const bool on = mains::On(t.id), many = row.size() > 1;
    std::string why = mains::Why(t.id);
    if (why.empty()) why = "It is lit";
    else if (mains::Live(t.id)) why = "It is switched off";
    else if (many && why == grid::NO_CABLE) why = "This row has no power yet: no cable goes from it to a transformer or a generator";
    const std::string all = Says(on ? "Switch off all %d in this row" : "Switch on all %d in this row", (int)row.size());
    Card("Road light", why, on ? "Switch it off" : "Switch it on", many ? all.c_str() : nullptr);
    if (pressed) mains::Switch(t.id, !on);
    else if (other && many) for (const uint32_t id : row) mains::Switch(id, !on);
    return true;
}
static bool Small(bool pressed, bool smooth) {                     // one of those one carried there
    static const double HAND[KINDS][3] = { {}, {}, { 0, 1.42, 0 }, { 0, 0, .1 }, { 0, 1.10, 0 }, { 0, .45, 0 } };      // where its switch is
    const Lamp* best = nullptr;
    double off = .5;
    for (const Lamp& l : book.All()) {
        if (rope::Flat(l.at, wires::Of(me)) > 4) continue;
        const double* p = HAND[l.kind];
        const V at = Out(l, p[0], p[1], p[2]);
        if (work::Far(&at.x) < REACH + (l.kind == LANTERN ? .4 : 0)) if (const double a = work::Off(&at.x); a < off) { off = a; best = &l; }
    }
    if (!best) return false;
    const Lamp l = *best;
    const Sort& s = What(l.kind);
    if (smooth || work::Share() > 0) {
        if (work::Takes(0xA0000000 + (l.id & 0xFFFFFF), 1, smooth)) {
            if (!goods::TakeUp({ (goods::Kind)(goods::FLOOD_LIGHT + (l.kind - FLOOD)), 0 })) { ml->Toast("Your hands have to be empty"); return true; }
            book.Remove(l.id); cords.erase(l.id); work::Changed();
            return true;
        }
        if (work::Share() > 0) { Card(s.title, Says("Taking it, %.0f%%", work::Share() * 100)); return true; }
    }
    const Fed& f = Of(l);
    const std::vector<uint32_t> same = Bunch(book.All(), l.id);
    const bool many = same.size() > 1;
    const std::string all = Says(l.on ? "Switch off these %d" : "Switch on these %d", (int)same.size());
    Card(s.title, !f.live ? f.why : l.on ? "It is lit" : "It is switched off", many ? all.c_str() : l.on ? "Switch it off" : "Switch it on", "Hold to take it with you");
    if (pressed) for (const uint32_t id : same) if (Lamp* o = book.Of(id)) o->on = !l.on;
    return true;
}
bool Empty(bool pressed, bool other, bool smooth) {
    bool said = false;
    Safe("a light was switched", [&] {
        for (const tags::Thing& t : tags::All()) if (!said && std::hypot(t.at[0] - me[0], t.at[2] - me[2]) < 6) said = t.item == TRAILERS ? Trailer(t, pressed) : t.item == ROADS && Road(t, pressed, other);
        if (!said) said = Small(pressed, smooth);
    });
    return said && !broken;
}

// ---- drawn
static void Paint() {
    const V eye = wires::Of(me);
    if (ghost.when && ticks - ghost.when < 3) game::Draw(site, stands[ghost.l.kind], Upright(ghost.l.at.x, ghost.l.at.y, ghost.l.at.z, ghost.l.yaw), 2);      // brighter than it will be
    for (const Lamp& l : book.All()) {
        const double far_ = rope::Flat(l.at, eye);
        if (far_ > SEEN[l.kind]) continue;
        const Pose p = Upright(l.at.x, l.at.y, l.at.z, l.yaw);
        game::Draw(site, stands[l.kind], p);
        if (On(l)) game::Draw(site, lit[l.kind], p, GLOW);
        if (far_ < 60) if (const auto c = cords.find(l.id); c != cords.end() && c->second.shape.size() > 1) wires::Strand(wires::CABLE, c->second.shape);
    }
    for (const tags::Thing& t : tags::All()) {
        const bool trailer = t.item == TRAILERS;
        machine::Part b;
        if ((!trailer && t.item != ROADS) || std::hypot(t.at[0] - me[0], t.at[2] - me[2]) > SEEN[trailer ? TRAILER : ROAD] || !(trailer ? mains::On(t.id) : mains::Has(t.id)) || !machine::Body(t.m, trailer ? "mast_b" : "thing", &b)) continue;
        Pose p{};
        for (int k = 0; k < 3; k++) { p.x[k] = b.left[k]; p.y[k] = b.up[k]; p.z[k] = b.forward[k]; p.at[k] = b.at[k]; }
        p.at[3] = p.at[2];
        game::Draw(site, lit[trailer ? TRAILER : ROAD], p, GLOW);
    }
}
void Draw() { Safe("the lights were drawn", Paint); }
}
