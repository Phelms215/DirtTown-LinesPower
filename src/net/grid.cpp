#include "grid.h"
#include <algorithm>
#include <utility>

namespace grid {
uint32_t Lines::Of(uint32_t id) {
    auto i = up.find(id);
    if (i == up.end()) return 0;
    while (i->second != i->first) { const auto next = up.find(i->second); i->second = next->second; i = next; }      // each look makes the way shorter
    return i->first;
}
void Lines::Join(uint32_t a, uint32_t b) { const uint32_t x = Of(a), y = Of(b); if (x && y) up[x] = y; }

template <class T> static const T* Find(const std::vector<T>& v, uint32_t id) { for (const T& t : v) if (t.id == id) return &t; return nullptr; }

void Grid::Set(Map m) {
    if (m == map) return;
    map = std::move(m); lines = {}; live.clear(); fed.clear();
    for (const uint32_t p : map.poles) lines.Add(p);
    for (const Source& s : map.sources) if (s.line) lines.Add(s.id);
    for (const Link& l : map.links) { lines.Add(l.a); lines.Add(l.b); if (l.on) lines.Join(l.a, l.b); }
    for (const Step& s : map.steps) { lines.Add(s.high); lines.Add(s.low); }
    for (const Wire& w : map.wires) lines.Join(w.a, w.b);
    std::set<uint32_t> gives;                                      // what a cable takes power from
    for (const Source& s : map.sources) if (s.on) { if (s.line) fed.insert(lines.Of(s.id)); else gives.insert(s.id); }
    for (bool more = true; more;) { more = false; for (const Step& s : map.steps) if (fed.count(lines.Of(s.high))) more |= fed.insert(lines.Of(s.low)).second; }
    for (const Pot& p : map.pots) if (p.on && fed.count(lines.Of(p.pole))) gives.insert(p.id);
    for (const uint32_t p : map.poles) if (fed.count(lines.Of(p))) live.insert(p);
    for (const Source& s : map.sources) if (s.line && fed.count(lines.Of(s.id))) live.insert(s.id);      // also one that is off, when another feeds its line
    for (const Link& l : map.links) for (const uint32_t p : { l.a, l.b }) if (fed.count(lines.Of(p))) live.insert(p);
    for (const Step& s : map.steps) for (const uint32_t p : { s.high, s.low }) if (fed.count(lines.Of(p))) live.insert(p);
    live.insert(gives.begin(), gives.end());
    for (const Cable& c : map.cables) if (gives.count(c.from) && Find(map.users, c.to)) live.insert(c.to);
}
bool Grid::Has(uint32_t id) const { const User* u = Live(id) ? Find(map.users, id) : nullptr; return u && u->on; }
std::string Grid::Dead(const Step& s, std::set<uint32_t>* seen) {
    if (std::none_of(map.wires.begin(), map.wires.end(), [&](const Wire& w) { return w.a == s.high || w.b == s.high; })) return "The substation transformer has no wire on its high side";
    const std::string why = Dead(lines.Of(s.high), seen);
    return why.empty() ? "No off-map power source feeds the substation transformer" : why;
}
std::string Grid::Dead(uint32_t line, std::set<uint32_t>* seen) {
    if (!seen->insert(line).second) return "";
    for (const Source& s : map.sources) if (s.line && !s.on && lines.Of(s.id) == line) return s.title + " is switched off";
    for (const Link& l : map.links) {
        const uint32_t a = lines.Of(l.a), b = lines.Of(l.b);
        if (l.on || a == b || (a != line && b != line)) continue;
        const uint32_t there = a == line ? b : a;
        if (fed.count(there)) return l.title + " is open";
        if (const std::string why = Dead(there, seen); !why.empty()) return why;
    }
    for (const Step& s : map.steps) if (lines.Of(s.low) == line) return Dead(s, seen);
    return "";
}
std::string Grid::Why(uint32_t id) {
    std::set<uint32_t> seen;
    if (const Step* s = Find(map.steps, id)) return Live(s->high) ? "" : Dead(*s, &seen);
    const Pot* pot = Find(map.pots, id);
    if (!pot) {
        const User* u = Find(map.users, id);
        if (u && Live(id)) return u->on ? "" : "Its main breaker is off";
        const Cable* c = nullptr;
        for (const Cable& k : map.cables) if (k.to == id) c = &k;
        if (!c) return NO_CABLE;
        if (const Source* s = Find(map.sources, c->from); s && !s->line) return s->title + " does not run";
        pot = Find(map.pots, c->from);
        if (!pot) return "Its cable leads nowhere";
    }
    const uint32_t line = lines.Of(pot->pole);
    if (!line) return "The transformer is not connected to the line";
    if (!Live(pot->pole)) {
        const std::string why = Dead(line, &seen);
        return why.empty() ? "Its line is not tied to a grid supply" : why;
    }
    return pot->dead ? "The transformer is burned out" : pot->on ? "" : "The transformer's fuse is open";
}

void Switches::Open(const base::Data& d) {
    set.clear();
    for (const base::Table* t : d.All("switch")) if (const double id = t->Number("id"); id >= 1 && id < 4e9) set[(uint32_t)id] = t->Flag("on");
}
void Switches::Save(base::Data* d, const Usual& usual) const {
    for (const auto& [id, on] : set) if (const std::optional<bool> as = usual(id); as && *as != on) d->Add("switch").Set("id", (double)id).Set("on", on);
}
}
