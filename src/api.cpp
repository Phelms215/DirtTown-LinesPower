#include "api.h"
#include "cables.h"
#include "host.h"
#include "lamps.h"
#include "line/pole.h"
#include "mains.h"
#include "meters.h"
#include "net/hookups.h"
#include "net/news.h"
#include "plan.h"
#include "plants.h"
#include "poles.h"
#include "pots.h"
#include "tags.h"
#include "wires.h"
#include "../sdk/power.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <map>
#include <windows.h>

using namespace host;
namespace api {
constexpr unsigned SETTLES = 300, RETURNS = 1200;                  // ticks after which everything is where it was; until when a clamp of a mod that has not come back keeps its place
using Told = void (*)(uintptr_t site, const PowerNews* news);
static bool offered = false;
static guests::Book book;
static news::Post post;
static news::Watch watch;
static unsigned opened = 0, changes = 0;
static uint64_t looked = 0;                                        // what everything was like when it was last looked at
static std::string why;

const guests::Book& Guests() { return book; }
void Offer(bool on) { offered = on; }

static void Copy(char* to, size_t n, const std::string& s) {
    size_t k = std::min(n - 1, s.size());
    while (k < s.size() && k && ((unsigned char)s[k] & 0xC0) == 0x80) k--;      // not in the middle of a letter
    memcpy(to, s.data(), k);
    to[k] = 0;
}
static void Three(double to[3], const double from[3]) { memcpy(to, from, 3 * sizeof(double)); }
static void Three(double to[3], const rope::V& v) { to[0] = v.x; to[1] = v.y; to[2] = v.z; }
static int No(const std::string& s) { why = s; return 0; }
static int Yes(int v = 1) { why.clear(); return v; }
static bool Shut() { if (site) return false; No("No map is open"); return true; }
static bool Shut(uintptr_t s) {                                    // s: the map they mean. Ours is still the last one, when their tick comes first on a new one
    if (site && s == site) return false;
    No("This map is not open yet. Try again in the next tick");
    return true;
}
template <class F> static void Safely(const std::string& who, F f) {      // a mod that fails is named in the log
    const char* const name = who.c_str();
    __try { f(); } __except (EXCEPTION_EXECUTE_HANDLER) { ml->Log(MOD, "the mod %s failed when it was told something", name); }
}

// ---- buildings and sources
static bool Uses(uint32_t id) {                                    // a cable or a wire is on it
    return std::any_of(cables::All().begin(), cables::All().end(), [&](const cables::Cable& c) { return c.end[0].id == id || c.end[1].id == id; })
        || std::any_of(wires::All().begin(), wires::All().end(), [&](const wires::Span& s) { return (s.end[0] == id && s.tied[0]) || (s.end[1] == id && s.tied[1]); });
}
static uint32_t Put(guests::Thing t, bool on) {
    static std::string last;                                       // whoever tries again each tick is in the log once
    std::string no;
    bool fresh = false;
    const std::string who = t.mod + ", " + t.key;
    const uint32_t id = book.Put(std::move(t), &no, &fresh);
    if (!id) {
        if (const std::string line = who + ": " + no; line != last) { last = line; ml->Log(MOD, "refused from the mod %s", line.c_str()); }
        No(no);
        return 0;
    }
    if (fresh) mains::Switch(id, on);
    Yes();
    return id;
}
template <class T> static guests::Thing Of(const T& b, guests::Kind kind) {      // what both of them have
    guests::Thing t;
    t.kind = kind; t.yaw = b.yaw; t.no_card = b.no_card != 0;
    t.mod = b.mod ? b.mod : ""; t.key = b.key ? b.key : ""; t.title = b.title ? b.title : "";
    Three(t.at, b.at); Three(t.size, b.size); Three(t.hand, b.hand);
    return t;
}
static uint32_t Building(uintptr_t s, const PowerBuilding* b) {
    if (Shut(s)) return 0;
    if (!b) return (uint32_t)No("There is no building");
    guests::Thing t = Of(*b, guests::BUILDING);
    Three(t.ends[0], b->cable);
    return Put(std::move(t), !b->off);
}
static uint32_t Source(uintptr_t s, const PowerSource* b) {
    if (Shut(s)) return 0;
    if (!b) return (uint32_t)No("There is no source");
    guests::Thing t = Of(*b, b->line ? guests::LINE : guests::LOW);
    memcpy(t.ends, b->ends, sizeof t.ends);
    t.end_count = b->end_count;
    return Put(std::move(t), b->on != 0);
}
static uint32_t Id(const char* mod, const char* key) {
    if (Shut()) return 0;
    const guests::Thing* t = mod && key ? book.Named(mod, key) : nullptr;
    return t ? (uint32_t)(Yes(), t->id) : (uint32_t)No("There is no such thing");
}
static int Switch(uint32_t id, int on) {
    if (Shut()) return 0;
    const guests::Thing* t = book.Of(id);
    if (!t || t->kind == guests::CLAMP || !t->here) return No("There is no such building or source");
    mains::Switch(id, on != 0);
    return Yes();
}
// ---- the player's own hookups
static void Fill(uint32_t id, layout::Kind kind, const rope::V& at, double yaw_, bool set, PowerHookup* o) {
    *o = {};
    o->id = id; o->plan = plan::Of(id); o->sort = kind == layout::PLANT ? POWER_FACTORY : (int)kind - (int)layout::HOOKUP_HOUSE; o->yaw = (float)yaw_; o->set = set; o->has = set && mains::Has(id);
    if (!set) for (const plan::Wanted& w : plan::Hookups(kind)) if (rope::Far({ w.at[0], w.at[1], w.at[2] }, at) < .6) o->plan = w.id;      // it is only marked as built once it is whole
    Three(o->at, at);
    Copy(o->title, sizeof o->title, hookups::Of(kind)->title);
    if (!o->has) { const std::string no = mains::Why(id); Copy(o->why, sizeof o->why, no.empty() ? "It was just put up" : no); }      // who has power is worked out twice a second
}
static std::vector<PowerHookup> Ours() {
    std::vector<PowerHookup> v;
    for (const mounts::Mount& m : meters::All()) Fill(m.id, mounts::KindOf(m.sort), m.on.at, m.on.yaw, m.up, &v.emplace_back());
    for (const plant::Set& s : plants::All()) if (const uint32_t id = s.id[plant::SWITCHGEAR]) Fill(id, layout::PLANT, s.at, s.yaw, s.Whole(), &v.emplace_back());
    return v;
}
static bool Hookup(uint32_t id, PowerHookup* out) {
    if (!meters::Of(id)) { const plant::Set* s = plants::With(id); if (!s || s->id[plant::SWITCHGEAR] != id) return false; }
    for (const PowerHookup& h : Ours()) if (h.id == id) { *out = h; return true; }
    return false;
}
static int Hookups(PowerHookup* out, int most) {
    if (Shut()) return 0;
    const std::vector<PowerHookup> all = Ours();
    for (int i = 0; out && i < std::min(most, (int)all.size()); i++) out[i] = all[(size_t)i];
    return Yes((int)all.size());
}
static int State(uint32_t id, PowerState* out) {
    if (!out) return No("There is nowhere to write it");
    *out = {};
    if (Shut()) return 0;
    if (PowerHookup h; Hookup(id, &h)) {
        out->on = mains::On(id); out->live = mains::Live(id); out->has = h.has; out->yaw = h.yaw;
        const plant::Set* s = plants::With(id);
        out->connected = Uses(s ? s->id[plant::FRAME] : id);
        Three(out->at, h.at); Copy(out->title, sizeof out->title, h.title); Copy(out->why, sizeof out->why, h.why);
        return Yes();
    }
    const guests::Thing* g = book.Of(id);
    const tags::Thing* t = tags::Of(id);
    mains::Own own;
    if (g ? g->kind == guests::CLAMP : !t || !mains::Ours(t->item, &own)) return No("There is no such building or source");
    const bool source = g ? g->Source() : own.source;
    out->on = mains::On(id);
    out->live = mains::Live(id);
    out->connected = Uses(id);
    out->waits = g && !g->here;
    out->has = source ? out->on && !out->waits : mains::Has(id);
    Three(out->at, g ? g->at : t->at);
    float yaw_ = g ? (float)g->yaw : 0;
    if (machine::Part b; !g && machine::Body(t->m, "thing", &b)) yaw_ = std::atan2(b.forward[0], b.forward[2]);
    out->yaw = yaw_;
    Copy(out->title, sizeof out->title, g ? g->title : own.title);
    if (!out->has) Copy(out->why, sizeof out->why, out->waits ? "Its mod has not added it again" : !source ? mains::Why(id) : "Its breaker is off");
    return Yes();
}
static int Remove(uint32_t id) {
    if (Shut()) return 0;
    if (!book.Remove(id)) return No("There is no such thing");
    mains::Goes(id);
    return Yes();
}

// ---- poles, and what hangs on them
static double Up(const char* point) { return host::At("pole", point).at[2] - host::At("pole", "butt").at[2]; }      // from its foot. A pole lies along z
static guests::Body BodyOf(const poles::Pole& p) {
    const double ring = Number("pole", "balance", 5.2), low = Up("service");      // whether there is a transformer or not: one may come
    guests::Body b;
    b.low = (p.look.known && p.look.in ? p.look.deep : pole::RIGHT_DEPTH) + .2;
    b.high = low - guests::GAP;
    b.parts = { { ring - .12, ring + .12, "the pole's middle ring" }, { low, Number("pole", "length", pole::LONG), "the place of the transformer, its cables and the line", true } };
    return b;
}
static bool Where(const poles::Pole& p, double up, double turn, guests::Spot* s, rope::V* along) {      // just now, not a tick ago
    machine::Part b;
    double butt[3];
    if (!World(p.m, host::At("pole", "butt"), butt, &b)) return false;
    const double r0 = Number("pole", "radius_butt", pole::THICK), r1 = Number("pole", "radius_top", .115);
    *along = { b.forward[0], b.forward[1], b.forward[2] };
    *s = guests::Face(wires::Of(butt), *along, { b.up[0], b.up[1], b.up[2] }, up, turn, r0 + (r1 - r0) * up / Number("pole", "length", pole::LONG));
    return true;
}
static bool Passes(const poles::Pole& p, double up, double tall) { // a wire or cable of others comes too close there
    if (p.up[1] < .9) return false;
    rope::V at[3];
    for (int i = 0; i < 3; i++) { const double h = up + (i - 1) * tall / 2; at[i] = { p.at[0] + p.up[0] * h, p.at[1] + p.up[1] * h, p.at[2] + p.up[2] * h }; }
    const auto close = [&](const std::vector<rope::V>& line) { return std::any_of(at, at + 3, [&](const rope::V& v) { return guests::Apart(v, line) < guests::GAP; }); };
    for (const wires::Span& s : wires::All()) {
        rope::V a[3], b[3];
        if (!s.Up() || s.end[0] == p.id || s.end[1] == p.id || !wires::Pins(s.end[0], a) || !wires::Pins(s.end[1], b)) continue;
        if (guests::Apart({ at[1].x, 0, at[1].z }, { { a[1].x, 0, a[1].z }, { b[1].x, 0, b[1].z } }) > 4) continue;      // seen from above, it is nowhere near
        for (int j = 0; j < 3; j++) if (close(wires::Wire(s, a, b, j))) return true;
    }
    for (const cables::Cable& c : cables::All()) {
        const pots::Pot *a = pots::Of(c.end[0].id), *b = pots::Of(c.end[1].id);
        if (!(a && a->pole == p.id) && !(b && b->pole == p.id) && close(c.shape)) return true;
    }
    return false;
}
static std::string Taken(uint32_t pole, double up, double tall, uint32_t besides) {
    const poles::Pole* p = poles::Of(pole);
    if (!p) return "There is no such pole";
    std::string no = book.Room(pole, up, tall, besides, BodyOf(*p), ticks < RETURNS);
    if (no.empty() && Passes(*p, up, tall)) no = "It has to stay 1.0 m away from a wire that passes here";
    return no;
}
static int Room(uint32_t pole, double up, double tall, uint32_t besides) {
    if (Shut()) return 0;
    const std::string no = Taken(pole, up, tall, besides);
    return no.empty() ? Yes() : No(no);
}
static uint32_t Clamp(uintptr_t s, const PowerClamp* c) {
    if (Shut(s)) return 0;
    if (!c) return (uint32_t)No("There is no clamp");
    guests::Thing t;
    t.kind = guests::CLAMP; t.mod = c->mod ? c->mod : ""; t.key = c->key ? c->key : "";
    t.pole = c->pole; t.up = c->up; t.tall = c->tall; t.turn = c->turn;
    const guests::Thing* was = book.Named(t.mod, t.key);
    const bool same = was && was->kind == guests::CLAMP && was->pole == t.pole && was->up == t.up && was->tall == t.tall;      // it has that place: after loading it gets it back whatever has come near
    if (!same) if (const std::string no = Taken(t.pole, t.up, t.tall, was ? was->id : 0); !no.empty()) return (uint32_t)No(no);
    std::string no;
    const uint32_t id = book.Put(std::move(t), &no);
    if (!id) return (uint32_t)No(no);
    if (const guests::Thing* now = book.Of(id)) book.Clear(guests::Thing(*now));
    Yes();
    return id;
}
static int Spot(uint32_t id, PowerSpot* out) {
    if (!out) return No("There is nowhere to write it");
    *out = {};
    if (Shut()) return 0;
    const guests::Thing* t = book.Of(id);
    if (!t || t->kind != guests::CLAMP) return No("There is no such clamp");
    const poles::Pole* p = poles::Of(t->pole);
    guests::Spot s;
    rope::V along;
    if (!p || !Where(*p, t->up, t->turn, &s, &along)) return No("Its pole is not there");
    out->pole = t->pole; out->firm = p->state.firm;
    Three(out->at, s.at); Three(out->out, s.out); Three(out->up, along);
    return Yes();
}

// ---- the network
static void Fill(const poles::Pole& p, PowerPole* o) {
    const guests::Body b = BodyOf(p);
    *o = {};
    o->id = p.id; o->firm = p.state.firm; o->ready = wires::Ready(p.id); o->live = mains::Live(p.id); o->low = b.low; o->high = b.high;
    Three(o->at, p.at); Three(o->up, p.up); Three(o->front, p.front);
    if (const pots::Pot* t = pots::On(p.id); t && t->On()) o->transformer = t->id;
    for (const wires::Span& s : wires::All()) for (int e = 0; e < 2; e++) o->wires += s.end[e] == p.id && s.tied[e];
}
static bool Live(const wires::Span& s) { return s.Up() && mains::Live(s.end[0]); }
static void Fill(const wires::Span& s, PowerWire* o) {
    *o = {};
    o->id = s.id; o->ends[0] = s.end[0]; o->ends[1] = s.end[1]; o->metres = s.metres; o->up = s.Up(); o->live = Live(s);
    double* const at[2] = { o->a, o->b };
    for (int e = 0; e < 2; e++) {
        rope::V p[3];
        if (s.tied[e] && wires::Pins(s.end[e], p)) Three(at[e], p[1]);
        else if (!s.shape.empty()) Three(at[e], e == s.first ? s.shape.front() : s.shape.back());
    }
}
static void Fill(const pots::Pot& p, PowerTransformer* o) {
    *o = {};
    o->id = p.id; o->pole = p.pole; o->joined = p.joined; o->shut = mains::On(p.id); o->live = mains::Live(p.id);
    if (const tags::Thing* t = tags::Of(p.id)) Three(o->at, t->at);
}
static void Fill(const cables::Cable& c, PowerCable* o) {
    *o = {};
    o->id = c.id; o->metres = c.metres;
    cables::Building(c, &o->from, &o->to);
    o->live = mains::Live(o->from);
}
static bool Counts(const poles::Pole&) { return true; }
static bool Counts(const wires::Span&) { return true; }
static bool Counts(const pots::Pot& p) { return p.On(); }
static bool Counts(const cables::Cable& c) { return c.Up(); }
template <class T, class O> static int List(const std::vector<T>& all, O* out, int most) {
    if (Shut()) return 0;
    int n = 0;
    for (const T& t : all) if (Counts(t)) { if (out && n < most) Fill(t, &out[n]); n++; }
    return Yes(n);
}
template <class T, class O> static int One(const std::vector<T>& all, uint32_t id, O* out) {
    if (!out) return No("There is nowhere to write it");
    *out = {};
    if (Shut()) return 0;
    for (const T& t : all) if (id && t.id == id && Counts(t)) { Fill(t, out); return Yes(); }
    return No("There is none with this number");
}
static int Nearest(double x, double z, double within, PowerPole* out) {
    if (!out) return No("There is nowhere to write it");
    *out = {};
    if (Shut()) return 0;
    const poles::Pole* p = poles::Near(x, z, within);
    if (!p) return No("There is no pole near here");
    Fill(*p, out);
    return Yes();
}

// ---- being told
static int Tell(const char* mod, Told told) {
    if (!mod || !*mod || strlen(mod) > 64) return No("It needs the name of your mod, of 1 to 64 letters");
    post.Tell(mod, (news::Post::Fn)(void*)told);
    return Yes();
}
static uint64_t Look() {                                           // all that Changes() speaks of, as one number
    uint64_t h = 14695981039346656037ull;
    const auto add = [&](auto... v) { ((h = (h ^ (uint64_t)v) * 1099511628211ull, h ^= h >> 29), ...); };
    for (const poles::Pole& p : poles::All()) add(1, p.id, p.state.firm, wires::Ready(p.id), mains::Live(p.id));
    for (const wires::Span& s : wires::All()) add(2, s.id, s.end[0], s.end[1], s.tied[0], s.tied[1], Live(s));
    for (const pots::Pot& p : pots::All()) if (p.On()) add(3, p.id, p.pole, p.joined, mains::On(p.id), mains::Live(p.id));
    for (const cables::Cable& c : cables::All()) if (c.Up()) add(4, c.id, c.end[0].id, c.end[1].id);
    for (const tags::Thing& t : tags::All()) if (mains::Own o; mains::Ours(t.item, &o)) add(5, t.id, mains::On(t.id), mains::Live(t.id));
    for (const guests::Thing& g : book.All()) if (g.kind != guests::CLAMP) add(6, g.id, g.here, mains::On(g.id), mains::Live(g.id));
    for (const PowerHookup& k : Ours()) { add(7, k.id, k.set, k.has, k.plan, mains::On(k.id), (int64_t)std::lround(k.at[0] * 10), (int64_t)std::lround(k.at[2] * 10)); for (const char* c = k.why; *c; c++) add((unsigned char)*c); }
    return h;
}
static void Find() {
    std::vector<uint32_t> gone;
    for (const guests::Thing& g : book.All()) {
        if (g.kind == guests::CLAMP) { if (ticks > SETTLES && !poles::Of(g.pole)) gone.push_back(g.id); continue; }
        guests::Thing& t = *book.Of(g.id);
        if (t.kind != guests::BUILDING || !t.here || mains::Has(t.id) == t.told) continue;
        t.told = !t.told;
        post.Add({ t.told ? POWER_ON : POWER_OFF, t.id, t.mod, t.key });
    }
    for (const uint32_t id : gone) {
        const guests::Thing t = *book.Of(id);
        book.Remove(id);
        if (t.here) post.Add({ POWER_CLAMP_GONE, id, t.mod, t.key });
    }
    if (ticks > SETTLES) {
        std::map<uint32_t, bool> stand;
        std::map<uint32_t, news::Watch::Wire> hang;
        for (const poles::Pole& p : poles::All()) stand[p.id] = p.state.firm;
        for (const wires::Span& s : wires::All()) hang[s.id] = { s.Up(), { s.end[0], s.end[1] } };
        watch.Look(stand, hang, { POWER_POLE_FIRM, POWER_POLE_LOOSE, POWER_POLE_GONE, POWER_WIRE_UP, POWER_WIRE_DOWN }, &post);
    }
    if (const uint64_t now = Look(); now != looked) { looked = now; changes++; }
}
void Tick() {
    if (ticks % 10 == 0) Find();
    const uintptr_t s = site;
    post.Deliver([](const news::News& n) { if (n.mod.empty() || n.what == POWER_CLAMP_GONE) return true; const guests::Thing* t = book.Of(n.id); return t && t->here; },
        [s](const std::string& mod, news::Post::Fn fn, const news::News& n) {
            const PowerNews out = { n.what, n.id, n.key.c_str(), { n.ends[0], n.ends[1] } };
            Safely(mod, [&] { ((Told)(void*)fn)(s, &out); });
        });
}

// ---- lamps
static std::map<std::string, std::vector<PowerLamp>> theirs;       // of other mods, those that are on
static std::vector<PowerLamp> Shining() {
    std::vector<PowerLamp> v;
    for (const lamps::Lit& l : lamps::Shining()) {
        const lamps::Sort& s = lamps::What(l.kind);
        PowerLamp o{};
        o.id = l.id; o.reach = (float)s.reach; o.wide = (float)s.wide;
        Copy(o.kind, sizeof o.kind, s.name); Three(o.at, l.beam.at);
        o.to[0] = (float)l.beam.to.x; o.to[1] = (float)l.beam.to.y; o.to[2] = (float)l.beam.to.z;
        v.push_back(o);
    }
    for (const auto& [mod, all] : theirs) v.insert(v.end(), all.begin(), all.end());
    return v;
}
static int Lamps(PowerLamp* out, int most) {
    if (Shut()) return 0;
    const std::vector<PowerLamp> all = Shining();
    for (int i = 0; out && i < std::min(most, (int)all.size()); i++) out[i] = all[(size_t)i];
    return Yes((int)all.size());
}
static int Shine(uintptr_t s, const char* mod, const PowerLamp* in, int count) {
    if (Shut(s)) return 0;
    if (!mod || !*mod || strlen(mod) > 64) return No("It needs the name of your mod, of 1 to 64 letters");
    if (count < 0 || count > 4096 || (count && !in)) return No("It takes 0 to 4096 lamps");
    std::vector<PowerLamp> v(in, in + count);
    for (PowerLamp& l : v) {
        lamps::Beam b{ { l.at[0], l.at[1], l.at[2] }, { l.to[0], l.to[1], l.to[2] } };
        l.kind[sizeof l.kind - 1] = 0;
        if (!*l.kind || !lamps::Good(&b, l.reach, l.wide)) return No("One of the lamps has no kind, no place, no way it shines, or a reach or angle that cannot be");
        l.to[0] = (float)b.to.x; l.to[1] = (float)b.to.y; l.to[2] = (float)b.to.z;
    }
    theirs[mod] = std::move(v);
    return Yes();
}

// ---- over a save
bool Kept(uint32_t id) { const guests::Thing* t = book.Of(id); return t && t->kind != guests::CLAMP && book.Kept(*t, Uses); }
void Save(base::Data* d) { book.Save(d, Uses); }
void Open(const base::Data& d) { book.Open(d); theirs.clear(); post.Drop(); watch.Forget(); opened++; changes++; looked = 0; }

static const PowerApi TABLE = { POWER_API,
    [] { return site ? opened : 0u; }, []() -> int { return site && ticks > SETTLES; }, [] { return changes; }, [] { return why.c_str(); },
    Building, Source, Id, Switch, State, Remove,
    [](PowerPole* o, int n) { return List(poles::All(), o, n); }, [](PowerWire* o, int n) { return List(wires::All(), o, n); },
    [](PowerTransformer* o, int n) { return List(pots::All(), o, n); }, [](PowerCable* o, int n) { return List(cables::All(), o, n); },
    [](uint32_t id, PowerPole* o) { return One(poles::All(), id, o); }, [](uint32_t id, PowerWire* o) { return One(wires::All(), id, o); },
    [](uint32_t id, PowerTransformer* o) { return One(pots::All(), id, o); }, [](uint32_t id, PowerCable* o) { return One(cables::All(), id, o); }, Nearest,
    Room, Clamp, Spot, Tell, Hookups, Lamps, Shine
};
}
extern "C" __declspec(dllexport) const PowerApi* PowerGet(int version) { return version >= 1 && version <= POWER_API && api::offered ? &api::TABLE : nullptr; }
