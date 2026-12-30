#include "guests.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <utility>

namespace guests {
constexpr double MOST_KW = 100000, MOST_AMPS = 1e6, WORLD = 1e6, REACH = 100, BIG = 500;      // kW, A; m: of the map, from a building's place to its ends, of a building
constexpr size_t NAME = 64;
static const char* const KINDS[] = { "building", "source", "line_source", "clamp" };

V Thing::Point(const double p[3]) const {
    const double s = std::sin(yaw), c = std::cos(yaw);
    return { at[0] + p[0] * c + p[2] * s, at[1] + p[1], at[2] - p[0] * s + p[2] * c };
}
Spot Face(const V& foot, const V& up, const V& front, double high, double turn, double radius) {
    const V left{ up.y * front.z - up.z * front.y, up.z * front.x - up.x * front.z, up.x * front.y - up.y * front.x };
    const double s = std::sin(turn), c = std::cos(turn);
    Spot o;
    o.out = { front.x * c + left.x * s, front.y * c + left.y * s, front.z * c + left.z * s };
    o.at = { foot.x + up.x * high + o.out.x * radius, foot.y + up.y * high + o.out.y * radius, foot.z + up.z * high + o.out.z * radius };
    return o;
}
double Apart(const V& p, const std::vector<V>& line) {
    double best = line.size() == 1 ? rope::Far(p, line[0]) : 1e9;
    for (size_t i = 0; i + 1 < line.size(); i++) {
        const V &a = line[i], &b = line[i + 1];
        const double x = b.x - a.x, y = b.y - a.y, z = b.z - a.z, l = x * x + y * y + z * z;
        const double t = l > 0 ? std::clamp(((p.x - a.x) * x + (p.y - a.y) * y + (p.z - a.z) * z) / l, 0., 1.) : 0;
        best = std::min(best, rope::Far(p, { a.x + x * t, a.y + y * t, a.z + z * t }));
    }
    return best;
}

// ---- what comes from outside is looked at before anything is done with it
static bool In(double v, double least, double most) { return v >= least && v <= most; }      // false for one that is no number
static bool In(const double v[3], double most) { return In(v[0], -most, most) && In(v[1], -most, most) && In(v[2], -most, most); }
static bool Zero(const double v[3]) { return v[0] == 0 && v[1] == 0 && v[2] == 0; }
static bool Name(const std::string& s) { return !s.empty() && s.size() <= NAME && std::none_of(s.begin(), s.end(), [](unsigned char c) { return c < 32 || c == 127; }); }
static std::string Short(std::string s) {
    for (char& c : s) if ((unsigned char)c < 32 || c == 127) c = ' ';
    if (s.size() < NAME) return s;
    size_t n = NAME - 1;
    while (n && ((unsigned char)s[n] & 0xC0) == 0x80) n--;         // not in the middle of a letter
    return s.substr(0, n);
}
static const char* Wrong(Thing& t) {
    if (!Name(t.mod)) return "it needs the name of its mod, of 1 to 64 letters";
    if (!Name(t.key)) return "it needs a key, of 1 to 64 letters";
    t.title = Short(t.title.empty() ? t.key : t.title);
    if (t.kind == CLAMP) {
        if (!In(t.up, 0, 100)) return "how far up it hangs is no proper number";
        if (!In(t.tall, .02, 3)) return "it has to take 0.02 to 3 m of the pole";
        return In(t.turn, -1000, 1000) ? nullptr : "its side of the pole is no proper number";
    }
    if (!In(t.at, WORLD) || !In(t.yaw, -1000, 1000)) return "its place is no proper number";
    if (!In(t.size, BIG) || t.size[0] < 0 || t.size[1] < 0 || t.size[2] < 0) return "its size has to be 0 to 500 m";
    if (t.end_count < 1 || t.end_count > 3 || (t.kind == LINE && t.end_count != 3)) return t.kind == LINE ? "a line has three wires: end_count has to be 3" : "end_count has to be 1 to 3";
    if (t.kind != LINE && t.end_count == 1 && Zero(t.ends[0])) t.ends[0][1] = 3;
    if (Zero(t.hand)) t.hand[1] = 1.3;
    if (!In(t.hand, REACH)) return "the place of its breaker is no proper number, or over 100 m off";
    for (int i = 0; i < t.end_count; i++) {
        if (!In(t.ends[i], REACH)) return "where its cables or wires go is no proper number, or over 100 m off";
        for (int k = 0; k < i; k++) if (std::hypot(t.ends[i][0] - t.ends[k][0], t.ends[i][1] - t.ends[k][1], t.ends[i][2] - t.ends[k][2]) < .05) return "two of its ends are in the same place";
    }
    if (!In(t.kw, 0, MOST_KW)) return "its kW have to be 0 to 100 000";
    return In(t.amps, 0, MOST_AMPS) ? nullptr : "the amps of its breaker are no proper number";
}

const Thing* Book::Of(uint32_t id) const { for (const Thing& t : all) if (id && t.id == id) return &t; return nullptr; }
const Thing* Book::Named(const std::string& mod, const std::string& key) const { for (const Thing& t : all) if (t.key == key && t.mod == mod) return &t; return nullptr; }
uint32_t Book::Put(Thing t, std::string* why, bool* fresh) {
    if (const char* no = Wrong(t)) { *why = no; return 0; }
    Thing* was = const_cast<Thing*>(Named(t.mod, t.key));
    if (was && was->kind != t.kind) { *why = "your key \"" + t.key + "\" is already that of something else. Remove that first"; return 0; }
    if (fresh) *fresh = !was;
    t.here = true;
    if (was) {
        t.id = was->id; t.told = was->told; t.tripped = was->tripped;
        *was = std::move(t);
        return was->id;
    }
    t.id = next++; t.told = t.tripped = false;
    all.push_back(std::move(t));
    return all.back().id;
}
bool Book::Remove(uint32_t id) { return std::erase_if(all, [&](const Thing& t) { return t.id == id; }) != 0; }
bool Book::SetKw(uint32_t id, double kw, std::string* why) {
    Thing* t = Of(id);
    if (!t || t->kind == CLAMP || !t->here) { *why = "there is no such building or source"; return false; }
    if (!In(kw, 0, MOST_KW)) { *why = "its kW have to be 0 to 100 000"; return false; }
    t->kw = kw;
    return true;
}

// ---- on a pole
static std::string M(double v) { char s[24]; snprintf(s, sizeof s, "%.1f m", v); return s; }
std::string Book::Room(uint32_t pole, double up, double tall, uint32_t besides, const Body& b, bool waiting) const {
    if (!In(up, 0, 100) || !In(tall, .02, 3)) return "How far up and how tall it is are no proper numbers";
    const double from = up - tall / 2, to = up + tall / 2;
    if (from < b.low) return "That is too low: " + M(b.low) + " from the pole's foot is the least";
    for (const Part& p : b.parts) if (const double gap = p.live ? GAP : BESIDE; from - gap < p.to && to + gap > p.from) return p.live ? "It has to stay " + M(GAP) + " away from " + p.what : "That is where " + p.what + " is";
    if (to > b.high) return "That is too high: " + M(b.high) + " from the pole's foot is the most";
    for (const Thing& t : all) if (t.kind == CLAMP && t.pole == pole && t.id != besides && (t.here || waiting) && from - BESIDE < t.up + t.tall / 2 && to + BESIDE > t.up - t.tall / 2) return "Something of the mod " + t.mod + " hangs there already";
    return "";
}
void Book::Clear(const Thing& c) {
    const uint32_t id = c.id, pole = c.pole;
    const double from = c.up - c.tall / 2 - BESIDE, to = c.up + c.tall / 2 + BESIDE;
    std::erase_if(all, [&](const Thing& t) { return t.kind == CLAMP && !t.here && t.id != id && t.pole == pole && from < t.up + t.tall / 2 && to > t.up - t.tall / 2; });
}
const Thing* Book::Through(const std::vector<V>& line) const {
    for (const Thing& t : all) {
        if (t.kind == CLAMP || !t.here || !(t.size[0] > 0 && t.size[1] > 0 && t.size[2] > 0)) continue;
        const double s = std::sin(t.yaw), c = std::cos(t.yaw);
        for (size_t i = 0; i + 1 < line.size(); i++) for (int k = 0; k < 8; k++) {
            const double m = k / 8.;
            const V p{ line[i].x + (line[i + 1].x - line[i].x) * m, line[i].y + (line[i + 1].y - line[i].y) * m, line[i].z + (line[i + 1].z - line[i].z) * m };
            const double x = p.x - t.at[0], y = p.y - t.at[1], z = p.z - t.at[2];
            if (std::fabs(x * c - z * s) >= t.size[0] / 2 || std::fabs(x * s + z * c) >= t.size[2] / 2 || y <= 0 || y >= t.size[1]) continue;
            bool tied = false;                                     // right where it is tied it may touch the wall
            for (int e = 0; e < t.end_count; e++) tied = tied || rope::Far(p, t.End(e)) < 1;
            if (!tied) return &t;
        }
    }
    return nullptr;
}

// ---- over a save
void Book::Save(base::Data* d, const std::function<bool(uint32_t)>& tied) const {
    using base::Array;
    for (const Thing& t : all) {
        if (!Kept(t, tied)) continue;
        base::Table& o = d->Add("guest").Set("id", (double)t.id).Set("kind", KINDS[t.kind]).Set("mod", t.mod).Set("key", t.key).Set("title", t.title);
        if (t.kind == CLAMP) { o.Set("pole", (double)t.pole).Set("up", t.up).Set("tall", t.tall).Set("turn", t.turn); continue; }
        Array ends;
        for (int i = 0; i < t.end_count; i++) for (const double v : t.ends[i]) ends.push_back(v);
        o.Set("at", Array{ t.at[0], t.at[1], t.at[2] }).Set("yaw", t.yaw).Set("size", Array{ t.size[0], t.size[1], t.size[2] }).Set("ends", ends).Set("hand", Array{ t.hand[0], t.hand[1], t.hand[2] }).Set("amps", t.amps);
        if (t.no_card) o.Set("no_card", true);
    }
}
void Book::Open(const base::Data& d) {
    all.clear(); next = FIRST;
    for (const base::Table* o : d.All("guest")) {
        Thing t;
        const std::string kind = o->Text("kind");
        int k = 0;
        while (k < 4 && kind != KINDS[k]) k++;
        const double id = o->Number("id"), pole = o->Number("pole");
        if (k == 4 || !In(id, FIRST, 4e9)) continue;
        t.kind = (Kind)k; t.id = (uint32_t)id; t.mod = o->Text("mod"); t.key = o->Text("key"); t.title = o->Text("title");
        t.up = o->Number("up"); t.tall = o->Number("tall"); t.turn = o->Number("turn"); t.yaw = o->Number("yaw"); t.amps = o->Number("amps"); t.no_card = o->Flag("no_card");
        if (t.kind == CLAMP) { if (!In(pole, 1, FIRST - 1)) continue; t.pole = (uint32_t)pole; }
        else {
            const auto at = o->Numbers("at"), size = o->Numbers("size"), ends = o->Numbers("ends"), hand = o->Numbers("hand");
            if (at.size() != 3 || size.size() != 3 || hand.size() != 3 || ends.empty() || ends.size() > 9 || ends.size() % 3) continue;
            t.end_count = (int)ends.size() / 3;
            for (size_t i = 0; i < 3; i++) { t.at[i] = at[i]; t.size[i] = size[i]; t.hand[i] = hand[i]; }
            for (size_t i = 0; i < ends.size(); i++) t.ends[i / 3][i % 3] = ends[i];
        }
        if (Wrong(t) || Of(t.id) || Named(t.mod, t.key)) continue;
        next = std::max(next, t.id + 1);
        all.push_back(std::move(t));
    }
}
}
