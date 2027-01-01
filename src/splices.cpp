#include "splices.h"
#include "bucket.h"
#include "mains.h"
#include "reels.h"
#include "work.h"
#include <algorithm>
#include <cmath>
#include <utility>

using namespace host;
using rope::V;
using wires::Span;
namespace splices {
constexpr double REACH = 2.2, AT_HAND = 2.4, JOINS = 5, CUTS = 1.5;      // m to a loose end, and to a kit that lies; seconds

std::vector<double> Shares(const Span& s, int strand) {
    std::vector<double> v;
    for (const double k : s.sleeves) v.push_back(std::clamp(((!s.Up() && s.first ? s.metres - k : k) + (strand - 1) * .5) / std::max(1., s.metres), 0., 1.));
    return v;
}
static splice::Piece Of(const Span& s) { return { s.loose, s.metres, s.first ? splice::Turned(s.sleeves, s.metres) : s.sleeves }; }
static void Set(Span* s, splice::Piece p) {
    s->loose = std::move(p.line); s->metres = p.metres;
    s->sleeves = s->first ? splice::Turned(std::move(p.sleeves), s->metres) : std::move(p.sleeves);
}

// ---- loose ends. One that is tied nowhere has two
struct Tip { Span* s = nullptr; bool start = false; V at{}; };
static std::vector<Tip> Tips() {
    std::vector<Tip> v;
    for (Span& s : wires::All()) {
        if (s.Up() || s.shape.size() < 2) continue;
        if (!s.tied[s.first]) v.push_back({ &s, true, s.shape.front() });
        v.push_back({ &s, false, s.shape.back() });
    }
    return v;
}
static Tip Nearest(const V& to, double within, const Span* but) {
    Tip best;
    for (const Tip& t : Tips()) if (const double d = rope::Flat(t.at, to); t.s != but && d < within) { within = d; best = t; }
    return best;
}
static bool Live(const Span& s) { return s.tied[s.first] && mains::Live(s.At(s.first)); }

// ---- where the kit is that is used up: in the hands, on a hook of the bucket one stands in, or beside one
struct Kit { bool is = false, hands = false; uint32_t truck = 0; int hook = 0; size_t rock = 0; };
static Kit Find() {
    Kit k;
    if (const trucks::Truck* t = bucket::Aboard()) if (const auto r = bucket::Rims().find(t->id); r != bucket::Rims().end())
        for (int i = 0; i < bucket::HOOKS; i++) if (r->second.hook[i].has && r->second.hook[i].t.kind == goods::SPLICE) { k.is = true; k.truck = t->id; k.hook = i; return k; }
    const goods::Thing sort{ goods::SPLICE, 0 };
    goods::Thing t;
    double at[3];
    k.is = goods::Nearest(&sort, 1, AT_HAND, &k.rock, &t, at);
    return k;
}
static void Use(const Kit& k) {
    if (k.hands) goods::UseUp(); else if (k.truck) bucket::Free(k.truck, k.hook); else goods::Take(k.rock);
}

// ---- two ends
static bool Ties(const Span& s, V* at) { V p[3]; return wires::Pins(s.end[s.first], p, at, s.side[s.first]); }
// Why not. Empty: they can be joined
static std::string No(const Span& a, const Span& b, const V* up) {
    if (wires::Heavy(a) != wires::Heavy(b)) return "High-voltage wire and the street's wire do not go together";
    if (Live(a) || Live(b)) return "The line at its other end is live. Switch it off first";
    const bool ta = a.tied[a.first], tb = b.tied[b.first];
    V p, q;
    if (up && tb) { if (Ties(b, &q)) if (const double m = rope::Far(*up, q) * rope::SPARE - b.metres; m > 0) return Says("The other end is %.0f m too short to come up here. Bring the bucket closer to where it is tied, or lower", std::ceil(m)); }
    if (!ta || !tb) return {};
    const uint32_t A = a.end[a.first], B = b.end[b.first];
    if (A == B) return "Both are tied to the same one. That makes no line";
    if (const char* no = wires::No(A, B)) return no;
    for (const Span& s : wires::All()) if (s.id != a.id && s.id != b.id && (s.tied[0] || s.tied[1]) && ((s.end[0] == A && s.end[1] == B) || (s.end[0] == B && s.end[1] == A))) return "There is a wire between the two they are tied to already";
    if (wires::SideTo(A, B) != a.side[a.first] || wires::SideTo(B, A) != b.side[b.first]) return "One of them is tied on the far side there. Tie it on the side that looks here";
    if (!Ties(a, &p) || !Ties(b, &q)) return "What it was tied to is gone";
    if (const double m = splice::Missing(rope::Far(p, q), a.metres + b.metres); m > 0) return Says("They are %.0f m too short together. Splice a piece from a wire trailer on one of them first", std::ceil(m));
    return {};
}
static void Away(uint32_t id) { std::erase_if(wires::All(), [&](const Span& s) { return s.id == id; }); }
static void Join(Tip a, Tip b) {
    const Span* mine = wires::Mine();
    const auto ties = [](const Tip& t) { return t.s->tied[t.s->first]; };
    if (ties(a) == ties(b) ? b.s == mine : ties(b)) std::swap(a, b);      // a stays: what is tied, else what is in the hands
    if (b.s == mine) { wires::LetGo(); goods::UseUp(); }
    Span &s = *a.s, &o = *b.s;
    const uint32_t gone = o.id;
    const double sum = s.metres + o.metres;
    if (s.tied[s.first] && o.tied[o.first]) {
        V p{}, q{};
        Ties(s, &p); Ties(o, &q);
        const double dx = q.x - p.x, dz = q.z - p.z, along = ((me[0] - p.x) * dx + (me[2] - p.z) * dz) / std::max(.01, dx * dx + dz * dz);
        double metres;
        std::vector<double> sleeves;
        if (!splice::Taut(rope::Far(p, q), Of(s), Of(o), along, &metres, &sleeves)) return;
        if (&s == mine) { wires::LetGo(); goods::UseUp(); }
        const uint32_t end[2] = { s.end[s.first], o.end[o.first] };
        const int side[2] = { s.side[s.first], o.side[o.first] };
        for (int e = 0; e < 2; e++) { s.end[e] = end[e]; s.side[e] = side[e]; s.tied[e] = true; }
        s.first = 0; s.loose = {}; s.metres = metres; s.sleeves = std::move(sleeves);
        ml->Log(MOD, "wire %u spliced to %u: it is up from %u to %u, %.1f m", s.id, gone, end[0], end[1], metres);
        ml->Toast("Spliced and drawn tight. The wire is up again");
    } else {
        splice::Piece to = Of(s), more = Of(o);
        more.line.Release();
        if (a.start) { to = splice::Back(std::move(to)); s.first = 1 - s.first; }
        if (!b.start) more = splice::Back(std::move(more));
        splice::Join(&to, std::move(more));
        Set(&s, std::move(to));
        ml->Log(MOD, "wire %u spliced to %u: %.1f m, it lies", s.id, gone, sum);
        ml->Toast(Says("Spliced. It is %.0f m long now", sum).c_str());
    }
    wires::Changed(&s);
    Away(gone);
}
static void Add(const Tip& t, reels::Trailer* from) {
    Span& s = *t.s;
    const double m = std::min(splice::PIECE, from->metres);
    splice::Piece to = Of(s);
    if (t.start) { to = splice::Back(std::move(to)); s.first = 1 - s.first; }
    splice::Join(&to, splice::Coil(to.line.End(), m, yaw));
    Set(&s, std::move(to));
    reels::Use(from->id, m);
    wires::Changed(&s);
    ml->Log(MOD, "wire %u: a piece of %.1f m off trailer %u spliced on, %.1f m now", s.id, m, from->id, s.metres);
    ml->Toast(Says("Spliced: %.0f m more. It is %.0f m long now", m, s.metres).c_str());
}
static reels::Trailer* Trailer(const Span& s) {
    reels::Trailer* t = reels::Near(me, splice::REEL);
    return t && t->metres >= splice::LEAST && t->high == wires::Heavy(s) ? t : nullptr;
}
static const char* Name(const Span& s) { return wires::Heavy(s) ? "High-voltage wire" : "Power wire"; }

// The work itself, whatever is in the hands. other.s null: a new piece from the trailer
static void Work(const char* title, const Tip& mine, const Tip& other, reels::Trailer* from, const V* up, const Kit& kit, bool held) {
    const std::string no = other.s ? No(*mine.s, *other.s, up) : Live(*mine.s) ? "The line at its other end is live. Switch it off first" : "";
    if (!no.empty()) { Card(title, no.c_str()); return; }
    if (!kit.is) { Card(title, other.s ? "The other loose end is within reach" : "It is too short to reach this pole", nullptr, nullptr, bucket::Aboard() ? other.s ? "With a splice kit on a hook of the bucket they can be joined" : "With a splice kit on a hook of the bucket a piece from the wire trailer goes on" : other.s ? "With a splice kit beside you they can be joined" : "With a splice kit beside you a piece from the wire trailer goes on"); return; }
    const bool whole = other.s && mine.s->tied[mine.s->first] && other.s->tied[other.s->first];
    const std::string does = other.s ? "Hold to splice the two ends" : Says("Hold to splice %.0f m off its reel on", std::min(splice::PIECE, from->metres));
    Card(title, work::Share() > 0 ? Says("Pressing the sleeves on, %.0f%%", work::Share() * 100) : other.s ? up ? "The other end can be pulled up here" : "Two loose ends, side by side" : Says("The wire trailer near you has %.0f m", from->metres),
        does.c_str(), nullptr, whole ? "It is drawn tight then, and the wire is up again" : "It takes one splice kit");
    if (!work::Takes(0xF0000 + mine.s->id * 2 + (other.s != nullptr), JOINS, held)) return;
    Use(kit);
    if (other.s) Join(mine, other); else Add(mine, from);
    work::Changed();
}
bool Held(HandHeld* h) {
    V feet = wires::Of(me);
    feet.y -= .9;
    Tip a;
    double d = REACH;
    for (const Tip& t : Tips()) if (const double f = rope::Flat(t.at, feet); f < d && std::fabs(t.at.y - feet.y) < 1.8) { d = f; a = t; }
    if (!a.s) return false;
    const Tip b = Nearest(a.at, splice::BESIDE, a.s);
    reels::Trailer* t = b.s ? nullptr : Trailer(*a.s);
    if (!b.s && !t) { Card("Splice kit", Says("A loose end of %s, %.0f m long", wires::Heavy(*a.s) ? "high-voltage wire" : "power wire", a.s->metres), nullptr, nullptr, "Bring another loose end beside it, or a wire trailer for a new piece"); return true; }
    Kit k;
    k.is = k.hands = true;
    Work("Splice kit", a, b, t, nullptr, k, h->work_held != 0);
    return true;
}
bool End(HandHeld* h, bool needed) {
    Span* s = wires::Mine();
    if (!s) return false;
    const rope::Hold* hand = s->loose.Of(rope::HAND, 0);
    if (!hand) return false;
    const V at = hand->at;
    const bool up = bucket::Aboard() && at.y - wires::High(at.x, at.z) > 2.5;
    const Tip a{ s, false, at }, b = Nearest(at, up ? splice::BELOW : splice::BESIDE, s);
    const Kit k = Find();
    reels::Trailer* t = b.s ? nullptr : Trailer(*s);
    if (!b.s && (!t || (!needed && !k.is))) return false;
    Work(Name(*s), a, b, t, up ? &at : nullptr, k, h->work_held != 0);
    return true;
}
bool Cutters(HandHeld* h) {
    if (bucket::Aboard()) return false;
    Span* best = nullptr;
    int metre = 0;
    double d = 1.4;
    for (Span& s : wires::All()) {
        if (s.Up() || s.shape.size() < 2 || &s == wires::Mine()) continue;
        const int i = s.loose.Near(wires::Of(me), d, s.shape);
        if (i < 0 || i >= (int)s.loose.n.size()) continue;
        best = &s; metre = i; d = rope::Flat(s.shape[(size_t)i], wires::Of(me));
    }
    if (!best) return false;
    splice::Piece p = Of(*best);
    if (Live(*best)) { Card("Wire cutters", "The line at its other end is live", nullptr, nullptr, "Switch it off first"); return true; }
    if (!splice::Cuts(p, metre)) { Card("Wire cutters", "This is the end of it", nullptr, nullptr, "Cut it farther along"); return true; }
    Card("Wire cutters", work::Share() > 0 ? Says("Cutting, %.0f%%", work::Share() * 100) : Says("%s on the ground, %.0f m one way and %.0f m the other", Name(*best), (double)metre, p.metres - metre), "Hold to cut its three strands here", nullptr, "Two cuts take a piece out. A splice kit joins the ends again");
    if (!work::Takes(0xF8000 + best->id, CUTS, h->work_held != 0)) return true;
    Span rest;
    rest.id = wires::Number(); rest.first = best->first;
    for (int e = 0; e < 2; e++) { rest.end[e] = best->end[e]; rest.side[e] = best->side[e]; rest.tied[e] = false; }
    splice::Piece far_ = splice::Cut(&p, metre);
    ml->Log(MOD, "wire %u cut through: %.1f m and, as wire %u, %.1f m", best->id, p.metres, rest.id, far_.metres);
    Set(best, std::move(p)); Set(&rest, std::move(far_));
    wires::Changed(best); wires::Changed(&rest);
    wires::All().push_back(std::move(rest));
    ml->Toast("Cut through");
    return true;
}
}
