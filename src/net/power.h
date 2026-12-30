// The power system: what is live, how much flows, what trips and what burns. After lineworks/src/power.luau, checked by the
// same tests. Each phase is worked out by itself, with plain resistance for all impedance: no waves, no power factor.
#pragma once
#include "flow.h"
#include <array>
#include <map>
#include <memory>
#include <optional>
#include <string>

namespace net {
struct News { std::string kind, name, text; };                     // kind: trip, fuse, reclose, lockout, hot, burnt, flash, shock, refused, load
enum class Sort { none, fuse, breaker, main, generator, source, disconnect };
struct Bus { std::string name, phases; double vph, ohm, amp; int at; };        // vph in kV
struct Part {
    enum Kind { source, line, wire_switch, transformer, load } kind = line;
    std::string name, phases; int a = -1, b = -1; Sort sort = Sort::none;
    std::array<double, 4> amps{};                                  // by phase: A B C S
    double kva = 0, rated = 1, ohm = 0, ohm_km = 0, z = .05, turns = 1, kw = 0, part = 1, held = 0, heat = 0, use = 0, tapped = 0, calm = 0, takes = 0, level = 0;
    int tap = 0, tries = 0; bool on = false, shut = false, failed = false, hot = false, hurt = false, off = false, needs_all = false, regulates = false, recloses = false;
    std::string locked, blown, curve = "flat", state = "dark";
    std::optional<double> wait, angle; double slip = 0;
    struct Last { char phase = 0; double amps = 0; std::optional<double> km; } last;   // why it tripped
};
class Power {
public:
    explicit Power(bool simple = false) : simple(simple) {}        // simple: joined to a running source is full power, and nothing trips or burns
    void AddBus(const std::string& name, double kv, const std::string& phases = "ABC");        // kv between wires; "S": a house's side, across its two hot legs
    Part& Source(const std::string& name, const std::string& bus, double kva);
    Part& Line(const std::string& name, const std::string& a, const std::string& b, double km, double ohm_km, double rated, const std::string& phases = "");
    Part& Switch(const std::string& name, const std::string& a, const std::string& b, Sort sort, double rated, const std::string& phases = "");
    Part& Transformer(const std::string& name, const std::string& a, const std::string& b, double kva, double z = .05, const std::string& phase = "");
    Part& Load(const std::string& name, const std::string& bus, double kw, const std::string& curve = "flat", bool needs_all = false);
    Part& P(const std::string& name) { return *parts.at(name); }
    bool Has(const std::string& name) const { return parts.count(name) != 0; }
    void Remove(const std::string& name);
    // A wire comes down. soil: what it lies on; "" is steel or another wire, a dead short. On dry sand or rock too little may flow to trip anything.
    void Drop(const std::string& line, char phase, const std::string& soil = "", double wet = 0);
    void Mend(const std::string& line, char phase);
    double Underfoot(const std::string& bus, char phase, double metres) const;     // volts between the feet there. Over 50 is dangerous
    bool Ground(const std::string& bus, bool on);                  // working grounds; false: it was live
    void Short(const std::string& bus, char phase) { faults[Node(bus, phase)] = {}; }
    void Station(const std::string& name, const std::vector<std::string>& buses, const std::string& soil, double wet, bool grid, bool gravel);
    std::pair<double, double> Fence(const std::string& name) const;     // what it stands at in a fault, and what a man can take
    void Open(const std::string& name);
    bool Close(const std::string& name);
    std::optional<double> Apart(const std::string& name) const;    // degrees between two live sides of an open switch
    bool Start(const std::string& name, double angle = 0, double slip = 0);
    void Renew(const std::string& name) { P(name).blown.clear(); }
    bool Lock(const std::string& name, const std::string& who);
    bool Unlock(const std::string& name, const std::string& who);
    double Level(const std::string& bus) const;                    // the worst phase, as a part of its proper voltage
    double Volts(const std::string& bus, char phase) const { const size_t n = (size_t)Node(bus, phase); return n < volts.size() ? volts[n] : 0; }
    bool HasBus(const std::string& bus) const { return bus_at.count(bus) != 0; }
    bool Live(const std::string& bus) const;
    std::vector<News> Step(double dt, double hour);
    struct Panel { double kv = 0, kw = 0; std::string state; };
    Panel Read(const std::string& name) const;
    const std::vector<std::unique_ptr<Part>>& Parts() const { return order; }
    std::vector<News> news;
private:
    struct Fault { std::optional<double> ohm; };
    struct Link { int from, to; double g; Part* part; char phase; double amp, turns, each; };
    struct StationOf { std::vector<std::string> buses; std::string soil; double wet; bool grid, gravel, shock = false; };
    int Node(const std::string& bus, char phase) const;
    int NodeOf(int bus, char phase) const;
    Part& Add(Part::Kind k, const std::string& name, const std::string& a, const std::string& b);
    std::vector<Link> Links();
    std::vector<Link> Solve();
    std::pair<Part*, Part*> Sides(const Part& t) const;
    void Tell(const char* kind, const std::string& name, const std::string& text) { news.push_back({ kind, name, text }); }
    bool simple;
    std::vector<Bus> buses; std::map<std::string, int> bus_at;
    std::vector<std::unique_ptr<Part>> order; std::map<std::string, Part*> parts;
    std::map<int, Fault> faults; std::map<std::string, StationOf> stations;
    std::vector<double> volts; std::vector<Part*> led;
};
}
