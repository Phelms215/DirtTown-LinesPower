#include "grid.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <set>

namespace grid {
// Names in the net: a letter for what it is and its number. Places: p a pole, s a source's inside, o its outside, h a transformer's 12 kV
// side behind the fuse, l its 240 V side, c where a building's cable ends, i behind its main breaker. Parts: G source, B its breaker,
// W wire, F fuse, T transformer, C cable, M main breaker, U what a building uses
static std::string N(char k, uint32_t id) { return k + std::to_string(id); }
static const char PHASE[] = "ABC";
template <class T> static const T* Find(const std::vector<T>& v, uint32_t id) { for (const T& t : v) if (t.id == id) return &t; return nullptr; }

const net::Part* Grid::Part(char kind, uint32_t id) const { const std::string n = N(kind, id); return net && net->Has(n) ? &net->P(n) : nullptr; }
const Switch& Grid::Of(uint32_t id) const { static const Switch none; const auto i = switches.find(id); return i == switches.end() ? none : i->second; }

static void Rate(net::Part& breaker, const User& u) { breaker.rated = u.amps > 0 ? u.amps : std::max(100., u.kw / HOUSE_KV * 1.3); }
static void Rate(net::Part& source, net::Part& breaker, const Source& s, bool on) {
    // the grid behind a supply does not give way: its breaker does. A generator has its own
    source.kva = std::max(s.kva, .1);                              // of nothing at all it would be overloaded without anything on it
    source.rated = s.line ? source.kva / 3 / (KV / std::sqrt(3.)) : source.kva / HOUSE_KV;
    source.on = s.kva > 0 && (s.line || on);
    breaker.rated = s.line ? SUPPLY_AMPS * source.kva / SUPPLY_KVA : source.kva / HOUSE_KV;
}

void Grid::Set(const Map& m) {
    std::map<std::string, std::pair<double, double>> warm;         // heat and what a breaker has taken so far go over into the new net
    std::map<std::string, std::string> states;
    if (net) for (const auto& p : net->Parts()) { warm[p->name] = { p->heat, p->held }; states[p->name] = p->state; }
    map = m;
    net = std::make_unique<net::Power>();
    net::Power& g = *net;
    std::set<uint32_t> places;                                     // where a wire can be tied
    for (const uint32_t p : m.poles) if (places.insert(p).second) g.AddBus(N('p', p), KV);
    for (const Source& s : m.sources) {
        const char* phases = s.line ? "ABC" : "S";
        const double kv = s.line ? KV : HOUSE_KV;
        g.AddBus(N('s', s.id), kv, phases);
        g.AddBus(N(s.line ? 'p' : 'l', s.id), kv, phases);
        net::Part& t = g.Source(N('G', s.id), N('s', s.id), s.kva);
        const Switch& w = switches[s.id];
        if (s.line) places.insert(s.id);
        net::Part& b = g.Switch(N('B', s.id), N('s', s.id), N(s.line ? 'p' : 'l', s.id), net::Sort::breaker, 1);
        b.shut = w.on;
        Rate(t, b, s, w.on);
    }
    for (const Wire& w : m.wires) {
        if (!places.count(w.a)) continue;
        if (w.up) { if (places.count(w.b)) g.Line(N('W', w.id), N('p', w.a), N('p', w.b), w.metres / 1000, .35, LINE_AMPS); continue; }
        g.AddBus(N('e', w.id), KV);
        g.Line(N('W', w.id), N('p', w.a), N('e', w.id), w.metres / 1000, .35, LINE_AMPS);
        for (int i = 0; i < 3; i++) g.Drop(N('W', w.id), PHASE[i], w.soil.empty() ? "dirt" : w.soil, w.wet);
    }
    for (const Pot& p : m.pots) {
        g.AddBus(N('l', p.id), HOUSE_KV, "S");
        if (!p.pole || !places.count(p.pole)) continue;
        const std::string phase(1, PHASE[std::clamp(p.wire, 0, 2)]);
        g.AddBus(N('h', p.id), KV, phase);
        const Switch& w = switches[p.id];
        net::Part& f = g.Switch(N('F', p.id), N('p', p.pole), N('h', p.id), net::Sort::fuse, FUSE_AMPS, phase);
        f.shut = w.on && !w.blown;
        net::Part& t = g.Transformer(N('T', p.id), N('h', p.id), N('l', p.id), POT_KVA, .02, phase);
        t.failed = w.burnt; t.heat = w.heat;
    }
    for (const User& u : m.users) {
        g.AddBus(N('c', u.id), HOUSE_KV, "S");
        g.AddBus(N('i', u.id), HOUSE_KV, "S");
        const auto was = switches.find(u.id);
        if (was == switches.end()) switches[u.id].on = true;       // a building comes with its main breaker on
        net::Part& b = g.Switch(N('M', u.id), N('c', u.id), N('i', u.id), net::Sort::main, 1);
        b.shut = switches[u.id].on;
        Rate(b, u);
        g.Load(N('U', u.id), N('i', u.id), u.kw, u.curve);
    }
    for (const Cable& c : m.cables) if ((Find(m.pots, c.from) || Find(m.sources, c.from)) && Find(m.users, c.to))
        g.Line(N('C', c.id), N('l', c.from), N('c', c.to), c.metres / 1000, .2, CABLE_AMPS, "S");
    for (const auto& p : g.Parts()) {
        if (const auto w = warm.find(p->name); w != warm.end() && p->kind != net::Part::transformer) { p->heat = w->second.first; p->held = w->second.second; }
        if (const auto s = states.find(p->name); s != states.end()) p->state = s->second;
    }
    g.Step(0, 0);                                                  // so that what is asked next has an answer
    g.news.clear();
}
std::vector<News> Grid::Step(double dt, double hour) {
    std::vector<News> out;
    if (!net) return out;
    for (const net::News& n : net->Step(dt, hour)) {
        const uint32_t id = (uint32_t)std::strtoul(n.name.c_str() + 1, nullptr, 10);
        const char k = n.name[0];
        const net::Part& p = net->P(n.name);
        double amps = 0;
        for (const double a : p.amps) amps = std::max(amps, a);
        if (n.kind == "trip") {
            if (k == 'B' || k == 'G' || k == 'M') switches[id].on = false;
            if (k == 'G' && net->Has(N('B', id))) net->P(N('B', id)).shut = false;
            out.push_back({ "trip", id, p.last.amps > 0 ? p.last.amps : amps });
        } else if (n.kind == "fuse") { switches[id].blown = true; switches[id].on = false; out.push_back({ "fuse", id, amps }); }
        else if (n.kind == "burnt" && k == 'T') { switches[id].burnt = true; out.push_back({ "burnt", id }); }
        else if (n.kind == "hot" && k == 'T') out.push_back({ "hot", id, p.use * 100 });
        else if (n.kind == "load") out.push_back({ p.state, id });
    }
    for (const Pot& p : map.pots) if (const net::Part* t = Part('T', p.id)) switches[p.id].heat = t->heat;
    return out;
}
void Grid::Wants(uint32_t id, double kw) {
    for (User& u : map.users) if (u.id == id && u.kw != kw) { u.kw = kw; net->P(N('U', id)).kw = kw; Rate(net->P(N('M', id)), u); }
}
void Grid::Gives(uint32_t id, double kva) {
    for (Source& s : map.sources) if (s.id == id && s.kva != kva) { s.kva = kva; Rate(net->P(N('G', id)), net->P(N('B', id)), s, switches[id].on); }
}
const char* Grid::Flip(uint32_t id) {
    if (!net) return "";
    Switch& w = switches[id];
    if (w.blown) return "Its fuse is blown";
    w.on = !w.on;
    for (const char k : { 'B', 'F', 'M' }) if (net->Has(N(k, id))) net->P(N(k, id)).shut = w.on;
    if (const Source* s = Find(map.sources, id); s && !s->line) net->P(N('G', id)).on = w.on && s->kva > 0;
    return nullptr;
}
void Grid::Renew(uint32_t id) {
    switches[id].blown = switches[id].on = false;
    if (net && net->Has(N('F', id))) { net->Renew(N('F', id)); net->P(N('F', id)).shut = false; }
}
bool Grid::LiveBus(const std::string& n) const { return net && net->HasBus(n) && net->Live(n); }
bool Grid::Live(uint32_t id) const { return LiveBus(N('p', id)) || LiveBus(N('l', id)) || LiveBus(N('c', id)); }
double Grid::Volts(uint32_t id) const {
    for (const char k : { 'c', 'l' }) if (LiveBus(N(k, id))) return net->Level(N(k, id)) * HOUSE_KV * 1000;
    return 0;
}
double Grid::LineVolts(uint32_t id) const { return LiveBus(N('p', id)) ? net->Level(N('p', id)) * KV * 1000 : 0; }
bool Grid::Runs(uint32_t id) const { const net::Part* u = Part('U', id); return u && u->state != "dark"; }
double Grid::Amps(char k, uint32_t id) const { const net::Part* p = Part(k, id); return p ? *std::max_element(p->amps.begin(), p->amps.end()) : 0; }
double Grid::WireAmps(uint32_t id) const { return Amps('W', id); }
double Grid::CableAmps(uint32_t id) const { return Amps('C', id); }
double Grid::Kw(uint32_t id) const {
    if (const net::Part* u = Part('U', id)) return u->takes;
    const net::Part* b = Part('B', id);
    return b && b->shut ? net->Read(N('B', id)).kw : 0;
}
double Grid::Use(uint32_t id) const { const net::Part* t = Part('T', id); return t && !t->failed ? t->use : 0; }
double Grid::Underfoot(uint32_t wire, double m) const {
    double v = 0;
    if (const Wire* w = Find(map.wires, wire); w && !w->up && Part('W', wire)) for (int i = 0; i < 3; i++) v = std::max(v, net->Underfoot(N('p', w->a), PHASE[i], m));
    return v;
}
std::string Grid::Why(uint32_t id) {
    const Cable* c = nullptr;
    for (const Cable& k : map.cables) if (k.to == id) c = &k;
    if (!c) return "It has no cable yet";
    if (LiveBus(N('c', id))) return Of(id).on ? "" : "Its main breaker is off";
    if (const Source* s = Find(map.sources, c->from); s && !s->line) return s->title + " does not run";
    const Pot* p = Find(map.pots, c->from);
    if (!p) return "Its cable leads nowhere";
    const Switch& w = Of(p->id);
    if (w.burnt) return "The transformer is burnt out";
    if (!p->pole) return "The transformer is not connected to the line";
    if (!LiveBus(N('p', p->pole))) return "There is no power on the line";
    return w.blown ? "The transformer's fuse is blown" : w.on ? "" : "The transformer's fuse is open";
}
}
