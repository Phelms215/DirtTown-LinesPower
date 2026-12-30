#include "power.h"
#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <stdexcept>

namespace net {
static constexpr double SPH = 1000.0 / 3 * 10;                     // kVA per phase that counts as 1
static constexpr double SHUT = 1e-5, SOLID = 1e-4;                 // a closed contact; a dead short
static constexpr double LIVE = .02, DIM = .90, DARK = .60;         // parts of the proper voltage: kills, lights go dim, nothing runs
static constexpr double INSIDE = .08, PUSH = 1.03;                 // a generator's own part lost at full load, and what it is set to
static constexpr double WAITS[] = { 2, 5, 15 };                    // s a recloser waits before each new try
static constexpr double TAP = .00625, SLOW = 5; static constexpr int TAPS = 16;     // a regulator's step, s between two, how many each way
static constexpr double STEP = .8, REACH = 3.2, PI = 3.14159265358979323846;        // m between the feet; a wire on the ground spreads as a half ball of this size
static constexpr double WARM = 600;                                // s a transformer takes to heat through
static double Soon(Sort s) { switch (s) { case Sort::fuse: return .6; case Sort::breaker: return 2; case Sort::main: return 5; case Sort::generator: return 9; default: return 12; } }   // the one nearest the fault goes first
// Ohm metres. Wet ground takes current four times as well.
static double Soil(const std::string& s, double wet) {
    static const std::map<std::string, double> OHM = { { "clay", 40 }, { "topsoil", 80 }, { "duff", 100 }, { "wet_concrete", 30 }, { "concrete", 200 }, { "dirt", 120 }, { "moraine", 300 }, { "sand", 800 },
        { "snow", 2000 }, { "gravel", 2000 }, { "asphalt", 5000 }, { "ice", 5000 }, { "rock", 3000 }, { "quartz", 3000 } };
    const auto i = OHM.find(s);
    return (i == OHM.end() ? 120 : i->second) * (1 - .75 * wet);
}
static double Curve(const std::string& name, double hour) {        // what part of its peak a customer draws
    static const std::map<std::string, std::array<double, 24>> DAY = {
        { "house", { .35, .30, .28, .28, .30, .40, .60, .70, .55, .45, .42, .45, .48, .45, .45, .50, .65, .85, 1.0, .98, .90, .75, .55, .42 } },
        { "shop", { .15, .15, .15, .15, .15, .20, .35, .60, .85, .95, 1.0, 1.0, 1.0, 1.0, 1.0, .98, .95, .85, .60, .40, .30, .20, .15, .15 } },
        { "factory", { .50, .50, .50, .50, .55, .70, .90, 1.0, 1.0, 1.0, 1.0, .90, 1.0, 1.0, 1.0, 1.0, .90, .75, .65, .60, .55, .50, .50, .50 } },
        { "street", { 1, 1, 1, 1, 1, 1, .5, 0, 0, 0, 0, 0, 0, 0, 0, 0, .3, 1, 1, 1, 1, 1, 1, 1 } } };
    const auto i = DAY.find(name);
    if (i == DAY.end()) return 1;
    const double at = std::fmod(std::fmod(hour, 24) + 24, 24); const size_t h = std::min((size_t)at, (size_t)23);
    return i->second[h] + (i->second[(h + 1) % 24] - i->second[h]) * (at - (double)h);
}
static int Ph(char p) { return p == 'A' ? 0 : p == 'B' ? 1 : p == 'C' ? 2 : 3; }
static std::string Say(const char* f, ...) { char b[256]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); return b; }

int Power::NodeOf(int bus, char p) const { return bus * 4 + Ph(p); }
int Power::Node(const std::string& bus, char p) const { return NodeOf(bus_at.at(bus), p); }
void Power::AddBus(const std::string& name, double kv, const std::string& phases) {
    if (bus_at.count(name)) throw std::invalid_argument("two buses called " + name);
    const double v = phases == "S" ? kv : kv / std::sqrt(3.0);
    bus_at[name] = (int)buses.size();
    buses.push_back({ name, phases, v, v * v * 1000 / SPH, SPH / v, (int)buses.size() });
}
Part& Power::Add(Part::Kind k, const std::string& name, const std::string& a, const std::string& b) {
    if (parts.count(name)) throw std::invalid_argument("two parts called " + name);
    auto t = std::make_unique<Part>();
    t->kind = k; t->name = name; t->a = bus_at.at(a); t->b = b.empty() ? -1 : bus_at.at(b); t->phases = buses[(size_t)t->a].phases;
    parts[name] = t.get(); order.push_back(std::move(t));
    return *order.back();
}
Part& Power::Source(const std::string& name, const std::string& bus, double kva) {
    Part& t = Add(Part::source, name, bus, ""); t.kva = kva; t.sort = Sort::source;
    t.rated = kva / (double)t.phases.size() / buses[(size_t)t.a].vph;
    return t;
}
Part& Power::Line(const std::string& name, const std::string& a, const std::string& b, double km, double ohm_km, double rated, const std::string& phases) {
    Part& t = Add(Part::line, name, a, b); t.ohm = std::max(km * ohm_km, 1e-6); t.ohm_km = ohm_km; t.rated = rated; if (!phases.empty()) t.phases = phases;
    return t;
}
Part& Power::Switch(const std::string& name, const std::string& a, const std::string& b, Sort sort, double rated, const std::string& phases) {
    Part& t = Add(Part::wire_switch, name, a, b); t.sort = sort; t.rated = rated; if (!phases.empty()) t.phases = phases;
    return t;
}
Part& Power::Transformer(const std::string& name, const std::string& a, const std::string& b, double kva, double z, const std::string& phase) {
    Part& t = Add(Part::transformer, name, a, b); t.kva = kva; t.z = z; t.phases = phase.empty() ? "ABC" : phase;
    return t;
}
Part& Power::Load(const std::string& name, const std::string& bus, double kw, const std::string& curve, bool needs_all) {
    Part& t = Add(Part::load, name, bus, ""); t.kw = kw; t.curve = curve; t.needs_all = needs_all;
    return t;
}
void Power::Remove(const std::string& name) {
    const auto i = parts.find(name); if (i == parts.end()) return;
    Part* t = i->second; parts.erase(i);
    std::replace(led.begin(), led.end(), t, (Part*)nullptr);
    std::erase_if(order, [t](const auto& x) { return x.get() == t; });
}
void Power::Drop(const std::string& line, char p, const std::string& soil, double wet) {
    Part& t = P(line); std::erase(t.phases, p);
    Fault f; if (!soil.empty()) f.ohm = Soil(soil, wet) / (2 * PI * REACH);
    faults[NodeOf(t.a, p)] = f; faults[NodeOf(t.b, p)] = f;
}
void Power::Mend(const std::string& line, char p) {
    Part& t = P(line);
    if (t.phases.find(p) == std::string::npos) { t.phases += p; std::sort(t.phases.begin(), t.phases.end()); }
    faults.erase(NodeOf(t.a, p)); faults.erase(NodeOf(t.b, p));
}
double Power::Underfoot(const std::string& bus, char p, double m) const {
    const auto f = faults.find(Node(bus, p));
    if (f == faults.end() || !f->second.ohm) return 0;
    return Volts(bus, p) * buses[(size_t)bus_at.at(bus)].vph * 1000 * REACH * STEP / ((REACH + m) * (REACH + m + STEP));
}
bool Power::Ground(const std::string& bus, bool on) {
    const bool hot = on && Live(bus);
    for (char p : buses[(size_t)bus_at.at(bus)].phases) if (on) faults[Node(bus, p)] = {}; else faults.erase(Node(bus, p));
    if (hot) Tell("flash", bus, "Arc flash: grounds went onto a live " + bus);
    return !hot;
}
void Power::Station(const std::string& name, const std::vector<std::string>& b, const std::string& soil, double wet, bool grid, bool gravel) { stations[name] = { b, soil, wet, grid, gravel }; }
std::pair<double, double> Power::Fence(const std::string& name) const {
    const StationOf& s = stations.at(name); double most = 0, top = 0;
    for (const std::string& n : s.buses) {
        const Bus& b = buses[(size_t)bus_at.at(n)];
        top = std::max(top, b.vph * 700);                          // it never stands higher than the wire that feeds it
        for (char p : b.phases) if (const auto f = faults.find(NodeOf(b.at, p)); f != faults.end()) most = std::max(most, Volts(n, p) * b.amp * (f->second.ohm ? b.ohm / *f->second.ohm : 1 / SOLID));
    }
    const double rho = Soil(s.soil, s.wet);
    return { std::min(most * (s.grid ? rho / 120 * .15 : rho / 3 * .7), top), s.gravel ? 600 : 150 };
}
void Power::Open(const std::string& name) {
    Part& t = P(name); if (!t.shut) return;
    const double most = *std::max_element(t.amps.begin(), t.amps.end());
    t.shut = false; t.held = 0; t.wait.reset();
    if (t.sort == Sort::disconnect && most > 5 && !simple) Tell("flash", name, Say("Arc flash: %s was opened with %.0f A on it. Open the breaker first", name.c_str(), most));
}
std::pair<Part*, Part*> Power::Sides(const Part& t) const {        // the bigger source, the smaller; none where there is nothing to match
    const size_t a = (size_t)NodeOf(t.a, t.phases.empty() ? 'A' : t.phases[0]), b = (size_t)NodeOf(t.b, t.phases.empty() ? 'A' : t.phases[0]);
    Part* x = a < led.size() ? led[a] : nullptr; Part* y = b < led.size() ? led[b] : nullptr;
    if (!x || !y || x == y) return {};
    return x->kva >= y->kva ? std::pair{ x, y } : std::pair{ y, x };
}
std::optional<double> Power::Apart(const std::string& name) const {
    const Part& t = *parts.at(name); const auto [big, small] = Sides(t);
    if (!big) return {};
    const size_t a = (size_t)NodeOf(t.a, t.phases[0]);
    const double d = (led[a] == big ? 1 : -1) * (big->angle.value_or(0) - small->angle.value_or(0));
    return std::fmod(std::fmod(d + 180, 360) + 360, 360) - 180;
}
bool Power::Close(const std::string& name) {
    Part& t = P(name);
    if (!t.locked.empty()) { Tell("refused", name, name + " is locked out by " + t.locked); return false; }
    if (!t.blown.empty()) { Tell("refused", name, name + " has a blown fuse"); return false; }
    if (!t.wait) t.tries = 0;
    t.held = 0; t.wait.reset();
    if (const auto off = Apart(name); off && !simple) {            // two live halves that do not turn together
        const auto [big, small] = Sides(t);
        if (std::fabs(*off) > 15) {
            t.shut = false; small->on = false; small->hurt = true;
            Tell("flash", name, Say("%s joined two live sides %.0f degrees apart. %s is damaged", name.c_str(), std::fabs(*off), small->name.c_str()));
            return false;
        }
        small->angle = big->angle; small->slip = 0;
    }
    return t.shut = true;
}
bool Power::Start(const std::string& name, double angle, double slip) {
    Part& t = P(name);
    if (t.hurt) { Tell("refused", name, name + " is damaged"); return false; }
    t.angle = angle; t.slip = slip;
    if (!simple && Live(buses[(size_t)t.a].name)) { t.hurt = true; Tell("flash", name, name + " was started onto a live line and is damaged"); return false; }
    t.on = true; t.held = 0;
    return true;
}
bool Power::Lock(const std::string& name, const std::string& who) { Part& t = P(name); if (t.shut) return false; t.locked = who; return true; }
bool Power::Unlock(const std::string& name, const std::string& who) { Part& t = P(name); if (t.locked != who) return false; t.locked.clear(); return true; }

std::vector<Power::Link> Power::Links() {
    std::vector<Link> L;
    for (const auto& u : order) {
        Part& t = *u; const Bus& A = buses[(size_t)t.a];
        for (char p : t.phases) {
            if (t.kind == Part::line) L.push_back({ NodeOf(t.a, p), NodeOf(t.b, p), A.ohm / t.ohm, &t, p, A.amp, 1, 0 });
            else if (t.kind == Part::wire_switch && t.shut && t.blown.find(p) == std::string::npos) L.push_back({ NodeOf(t.a, p), NodeOf(t.b, p), 1 / SHUT, &t, p, A.amp, 1, 0 });
            else if (t.kind == Part::transformer && !t.failed) {
                const double each = t.kva / (double)t.phases.size() / SPH / t.z;
                L.push_back({ NodeOf(t.a, p), NodeOf(t.b, buses[(size_t)t.b].phases == "S" ? 'S' : p), each * t.turns, &t, p, A.amp, t.turns, each });
            }
        }
    }
    return L;
}
std::vector<Power::Link> Power::Solve() {
    const std::vector<Link> L = Links(); const size_t n = buses.size() * 4;
    Flow f(n);
    for (const Link& l : L) {
        f.Link(l.from, l.to, l.g);
        f.own[(size_t)l.from] += l.each * l.turns * (l.turns - 1); f.own[(size_t)l.to] += l.each * (1 - l.turns);
    }
    std::vector<Part*> lead;                                       // the biggest source leads whatever it reaches
    for (const auto& t : order) if (t->kind == Part::source && t->on) lead.push_back(t.get());
    std::stable_sort(lead.begin(), lead.end(), [](Part* a, Part* b) { return a->kva > b->kva; });
    led.assign(n, nullptr); std::vector<int> all;
    for (Part* t : lead) {
        std::vector<int> from; for (char p : t->phases) from.push_back(NodeOf(t->a, p));
        for (int m : f.Reach(from)) if (!led[(size_t)m]) { led[(size_t)m] = t; all.push_back(m); }
    }
    if (simple) {
        volts.assign(n, 0);
        for (int m : all) volts[(size_t)m] = faults.count(m) ? 0 : 1;
        return L;
    }
    for (Part* t : lead) for (char p : t->phases) {
        const size_t m = (size_t)NodeOf(t->a, p); const double g = t->kva / (double)t->phases.size() / SPH / INSIDE;
        f.own[m] += g; f.push[m] += g * PUSH;
    }
    for (const auto& t : order) if (t->kind == Part::load && !t->off) for (char p : t->phases) f.own[(size_t)NodeOf(t->a, p)] += t->kw * t->part / (double)t->phases.size() / SPH;
    for (const auto& [m, x] : faults) f.own[(size_t)m] += x.ohm ? buses[(size_t)m / 4].ohm / *x.ohm : 1 / SOLID;
    volts = f.Solve(all);
    return L;
}
double Power::Level(const std::string& bus) const {
    double low = 9; for (char p : buses[(size_t)bus_at.at(bus)].phases) low = std::min(low, Volts(bus, p));
    return low;
}
bool Power::Live(const std::string& bus) const {
    for (char p : buses[(size_t)bus_at.at(bus)].phases) if (Volts(bus, p) > LIVE) return true;
    return false;
}
static bool Trips(Part& t, double over, double dt) {               // over: how many times its rating it carries. The more, the sooner
    if (over <= 1.15) return false;
    t.held += dt * (over * over - 1);
    if (t.held < Soon(t.sort) * 20) return false;
    t.held = 0;
    return true;
}
std::vector<News> Power::Step(double dt, double hour) {
    for (const auto& t : order) { if (t->kind == Part::load) t->part = Curve(t->curve, hour); t->amps = {}; }
    const std::vector<Link> L = Solve();
    auto at = [&](int bus, char p) { return volts[(size_t)NodeOf(bus, p)]; };
    for (const Link& l : L) l.part->amps[(size_t)Ph(l.phase)] = std::fabs(volts[(size_t)l.from] * l.turns - volts[(size_t)l.to]) * (l.each > 0 ? l.each : l.g) * l.amp;
    for (const auto& t : order) if (t->kind == Part::source && t->on) for (char p : t->phases)
        t->amps[(size_t)Ph(p)] = std::max(0.0, PUSH - at(t->a, p)) * (t->kva / (double)t->phases.size() / SPH / INSIDE) * buses[(size_t)t->a].amp;
    Part* soonest = nullptr; char worst_of = 'A'; double most_of = 0, left = 1e300;
    for (const auto& u : order) {
        Part& t = *u; double most = 0; char worst = 'A';
        for (char p : { 'A', 'B', 'C', 'S' }) if (t.amps[(size_t)Ph(p)] > most) { most = t.amps[(size_t)Ph(p)]; worst = p; }
        if (t.kind == Part::source && t.on && t.angle) {
            Part* first = led[(size_t)NodeOf(t.a, t.phases[0])];
            if (first && first != &t) t.angle = first->angle.value_or(0); else t.angle = std::fmod(std::fmod(*t.angle + t.slip * dt, 360) + 360, 360);
        }
        if (simple) {
        } else if (t.sort != Sort::none && t.sort != Sort::disconnect && (t.on || t.shut)) {
            const double over = most / t.rated;
            if (over <= 1) t.held = std::max(0.0, t.held - dt);
            t.calm += dt;
            if (t.tries > 0 && t.calm > 60) t.tries = 0;
            if (Trips(t, over, dt) && Soon(t.sort) < left) { soonest = &t; worst_of = worst; most_of = most; left = Soon(t.sort); }
        } else if (t.kind == Part::transformer && !t.failed) {
            t.use = most * buses[(size_t)t.a].vph * (double)t.phases.size() / t.kva;
            if (t.regulates) {                                     // holds the town's side steady, a small step at a time
                t.tapped += dt; const double low = Level(buses[(size_t)t.b].name);
                if (t.tapped >= SLOW && low > DARK) {
                    const int tap = std::clamp(t.tap + (low < .99 ? 1 : low > 1.015 ? -1 : 0), -TAPS, TAPS);
                    if (tap != t.tap) { t.tap = tap; t.turns = 1 + tap * TAP; t.tapped = 0; }
                }
            }
            t.heat += (t.use * t.use - t.heat) * (1 - std::exp(-dt / WARM));
            if (t.heat > 1.3 && !t.hot) { t.hot = true; Tell("hot", t.name, Say("%s is overloaded, %.0f%% of what it is made for", t.name.c_str(), t.use * 100)); }
            if (t.heat < 1.1) t.hot = false;
            if (t.heat > 2) { t.failed = true; t.hot = false; Tell("burnt", t.name, t.name + " has burnt out"); }
        } else if (t.kind == Part::line && most > 0) {
            t.heat += (most / t.rated * (most / t.rated) - t.heat) * (1 - std::exp(-dt / 60));
            if (t.heat > 1.3 && !t.hot) { t.hot = true; Tell("hot", t.name, t.name + " sags from too much current"); }
            if (t.heat < 1.1) t.hot = false;
        }
        if (t.kind == Part::load) {
            size_t lost = 0; double low = 9, sum = 0; const size_t n = t.phases.size();
            for (char p : t.phases) { const double v = at(t.a, p); lost += v < DARK; low = std::min(low, v); sum += v * v; }
            const std::string was = t.state;
            t.state = t.off || lost == n ? "dark" : lost && t.needs_all ? "stopped" : lost ? "part" : low < DIM ? "dim" : "on";
            t.takes = t.state == "dark" ? 0 : t.kw * t.part * sum / (double)n; t.level = low;
            if (was != t.state) Tell("load", t.name, t.name + ": " + t.state);
        }
    }
    if (soonest) {                                                 // one opens at a time; the rest see what is left on the next go
        Part& t = *soonest;
        if (t.sort == Sort::fuse) { t.blown += worst_of; Tell("fuse", t.name, Say("%s blew on phase %c at %.0f A", t.name.c_str(), worst_of, most_of)); }
        else if (t.kind == Part::source) { t.on = false; Tell("trip", t.name, Say("%s tripped at %.0f A", t.name.c_str(), most_of)); }
        else {                                                     // the panel shows the wire, the current, and how far off by the ohms it saw
            const Bus& B = buses[(size_t)t.b]; const double ohm = at(t.b, worst_of) * B.vph * 1000 / most_of;
            t.last = { worst_of, most_of, {} };
            for (const auto& l : order) if (l->kind == Part::line && (l->a == t.b || l->b == t.b)) t.last.km = ohm / l->ohm_km;
            t.shut = false; t.calm = 0;
            Tell("trip", t.name, Say("%s tripped on phase %c at %.0f A", t.name.c_str(), worst_of, most_of));
            if (t.recloses) {
                if (t.tries < 3) t.wait = WAITS[t.tries]; else Tell("lockout", t.name, t.name + " gave up after 3 tries");
                t.tries++;
            }
        }
    }
    for (const auto& t : order) if (t->wait && (*t->wait -= dt) <= 0 && t->locked.empty()) { t->shut = true; t->held = 0; t->calm = 0; t->wait.reset(); Tell("reclose", t->name, t->name + " tries again"); }
    if (!simple) for (auto& [name, s] : stations) {
        const auto [v, most] = Fence(name);
        if (v > most && !s.shock) Tell("shock", name, Say("The fence of %s stands at %.0f V", name.c_str(), v));
        s.shock = v > most;
    }
    return std::exchange(news, {});
}
Power::Panel Power::Read(const std::string& name) const {
    const Part& t = *parts.at(name); const Bus& B = buses[(size_t)t.a]; Panel r;
    r.kv = Level(B.name) * B.vph * (B.phases == "S" ? 1 : std::sqrt(3.0));
    for (char p : B.phases) r.kw += t.amps[(size_t)Ph(p)] * Volts(B.name, p) * B.vph;
    r.state = t.hurt ? "damaged" : t.failed ? "burnt out" : !t.locked.empty() ? "locked out by " + t.locked : t.kind == Part::wire_switch ? (t.shut ? "closed" : t.wait ? "waiting to try again" : "open") : t.kind == Part::source ? (t.on ? "running" : "stopped") : "in service";
    return r;
}
}
