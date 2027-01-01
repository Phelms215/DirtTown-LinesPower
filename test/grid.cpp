// Who has power: a line, transformers, buildings and a generator, as they are built in the game, and what a save keeps of the switches
#include "../src/net/grid.h"
#include "check.h"
#include <algorithm>
#include <chrono>
using namespace grid;
enum : uint32_t { SUPPLY = 1, P1, P2, P3, POT, HOUSE, SHOP, GEN, SUPPLY2, P4, P5, POT2, PUMP, PLANT };
static Map Whole() {                                               // all of it built and switched on
    Map m;
    m.poles = { P1, P2, P3 };
    m.sources = { { SUPPLY, true, true, "The supply" }, { GEN, false, false } };
    m.wires = { { SUPPLY, P1 }, { P1, P2 }, { P2, P3 } };
    m.pots = { { POT, P3, true } };
    m.users = { { HOUSE }, { SHOP } };
    m.cables = { { POT, HOUSE } };
    return m;
}
template <class F> static Grid With(F change) { Map m = Whole(); change(m); Grid g; g.Set(m); return g; }
static bool Dark(Grid& g, uint32_t id, const char* why) { const std::string is = g.Why(id); if (is != why) printf("     said: %s\n", is.c_str()); return !g.Has(id) && is == why; }

int main() {
    // ---- the whole way, and each thing that can be missing on it
    { Grid g = With([](Map&) {});
      Check("the house has power", g.Has(HOUSE) && g.Live(HOUSE) && g.Why(HOUSE).empty());
      Check("so has all before it", g.Live(SUPPLY) && g.Live(P1) && g.Live(P2) && g.Live(P3) && g.Live(POT) && g.Why(POT).empty());
      Check("a building nothing is joined to has none", Dark(g, SHOP, "It has no cable yet") && !g.Live(SHOP));
      Check("a generator that stands still gives none", !g.Live(GEN));
      Check("only a building has power, the rest is live", !g.Has(P1) && !g.Has(POT) && !g.Has(SUPPLY)); }
    { Grid g = With([](Map& m) { m.sources[0].on = false; }); Check("the supply off", Dark(g, HOUSE, "The supply is switched off") && g.Why(POT) == "The supply is switched off" && !g.Live(P1) && !g.Live(SUPPLY)); }
    { Grid g = With([](Map& m) { m.wires.erase(m.wires.begin()); }); Check("no supply on the line", Dark(g, HOUSE, "Its line is not tied to a grid supply") && !g.Live(P1) && g.Live(SUPPLY)); }
    { Grid g = With([](Map& m) { m.pots[0].on = false; }); Check("the fuse open", Dark(g, HOUSE, "The transformer's fuse is open") && g.Live(P3) && !g.Live(POT) && !g.Live(HOUSE)); }
    { Grid g = With([](Map& m) { m.pots[0].on = false; m.pots[0].dead = true; }); Check("burned out", Dark(g, HOUSE, "The transformer is burned out") && g.Live(P3) && !g.Live(HOUSE)); }
    { Grid g = With([](Map& m) { m.pots[0].pole = 0; }); Check("its lead on no wire", Dark(g, HOUSE, "The transformer is not connected to the line") && !g.Live(POT)); }
    { Grid g = With([](Map& m) { m.users[0].on = false; }); Check("the main breaker off: the cable is live, the house is dark", Dark(g, HOUSE, "Its main breaker is off") && g.Live(HOUSE)); }
    { Grid g = With([](Map& m) { m.users[0].on = false; m.pots[0].on = false; }); Check("what is missing outside comes first", Dark(g, HOUSE, "The transformer's fuse is open")); }
    { Grid g = With([](Map& m) { m.cables[0] = { GEN, HOUSE }; }); Check("the generator off", Dark(g, HOUSE, "The generator does not run") && !g.Live(HOUSE)); }
    { Grid g = With([](Map& m) { m.cables[0].from = 77; }); Check("a transformer that is gone", Dark(g, HOUSE, "Its cable leads nowhere")); }

    // ---- lines
    { Grid g = With([](Map& m) { m.wires.erase(m.wires.begin() + 1); });
      Check("a wire down: dark behind it, live before it", g.Live(P1) && !g.Live(P2) && !g.Live(P3) && Dark(g, HOUSE, "Its line is not tied to a grid supply"));
      g.Set(Whole()); Check("and up again", g.Has(HOUSE)); }
    { const auto ring = [](Map& m) { m.wires.push_back({ P3, P1 }); };
      Grid g = With(ring); Check("a ring", g.Has(HOUSE));
      for (size_t i = 1; i < 4; i++) { Grid h = With([&](Map& m) { ring(m); m.wires.erase(m.wires.begin() + (ptrdiff_t)i); }); Check("one wire of a ring down: all of it stays live", h.Live(P1) && h.Live(P2) && h.Live(P3) && h.Has(HOUSE)); }
      Grid h = With([&](Map& m) { ring(m); m.sources[0].on = false; }); Check("a ring does not feed itself", !h.Live(P1) && Dark(h, HOUSE, "The supply is switched off")); }
    { Map m = Whole(); m.sources.push_back({ SUPPLY2, true, true, "The supply" }); m.wires.push_back({ P3, SUPPLY2 });
      Grid g; g.Set(m); Check("two supplies on one line", g.Has(HOUSE));
      m.sources[0].on = false; g.Set(m); Check("one of them off: the other feeds it, and what is tied to the first is live all the same", g.Has(HOUSE) && g.Live(SUPPLY) && g.Live(P1));
      Map cut = m; cut.wires.erase(cut.wires.begin() + 1); g.Set(cut); Check("cut between them: each has its own half", !g.Live(P1) && !g.Live(SUPPLY) && g.Live(P2) && g.Has(HOUSE));
      m.sources.back().on = false; g.Set(m); Check("both off", Dark(g, HOUSE, "The supply is switched off")); }
    { Grid g = With([](Map& m) { m.poles.push_back(P4); m.poles.push_back(P5); m.wires.push_back({ P4, P5 }); m.pots.push_back({ POT2, P5, true }); m.cables.push_back({ POT2, SHOP }); });
      Check("another line beside it is another line", g.Has(HOUSE) && !g.Live(P4) && Dark(g, SHOP, "Its line is not tied to a grid supply")); }
    { Grid g = With([](Map& m) { m.wires.clear(); m.pots[0].pole = P2; }); Check("a pole no wire goes to", Dark(g, HOUSE, "Its line is not tied to a grid supply")); }

    // ---- transformers and generators
    { Grid g = With([](Map& m) { for (uint32_t k = 100; k < 200; k++) { m.users.push_back({ k }); m.cables.push_back({ POT, k }); } });
      bool all = true; for (uint32_t k = 100; k < 200; k++) all = all && g.Has(k);
      Check("a hundred houses on one transformer", all && g.Has(HOUSE)); }
    { Map m = Whole(); m.sources[1].on = true; m.cables.push_back({ GEN, SHOP }); Grid g; g.Set(m); Check("a generator beside a live line", g.Has(SHOP) && g.Has(HOUSE));
      m.sources[0].on = false; g.Set(m); Check("it feeds its own building and not the line", g.Has(SHOP) && !g.Live(P1) && !g.Live(POT) && !g.Has(HOUSE));
      m.sources[0].on = true; m.sources[1].on = false; g.Set(m); Check("nor does the line feed it", g.Has(HOUSE) && !g.Live(GEN) && Dark(g, SHOP, "The generator does not run")); }

    // ---- what other mods bring
    { Map m = Whole(); m.sources[0] = { PLANT, true, false, "Wind park" }; m.wires[0].a = PLANT; m.sources[1].title = "Turbine"; m.users.push_back({ PUMP }); m.cables.push_back({ GEN, PUMP });
      Grid g; g.Set(m); Check("theirs are called by their names", Dark(g, HOUSE, "Wind park is switched off") && Dark(g, PUMP, "Turbine does not run"));
      m.sources[0].on = m.sources[1].on = true; g.Set(m); Check("and give power like ours", g.Has(HOUSE) && g.Has(PUMP));
      m.sources.clear(); g.Set(m); Check("until their mod is taken out", Dark(g, HOUSE, "Its line is not tied to a grid supply") && Dark(g, PUMP, "Its cable leads nowhere")); }

    // ---- nonsense does no harm
    { Grid g; Check("an empty map", !g.Live(3) && !g.Has(3) && g.Why(3) == "It has no cable yet"); }
    { Grid g = With([](Map& m) { m.wires.insert(m.wires.end(), { { 88, 99 }, { P1, 88 }, { P1, P1 }, { 0, P2 } }); m.cables.insert(m.cables.end(), { { P1, SHOP }, { SUPPLY, SHOP }, { POT, 99 }, { POT, P5 } }); m.pots.push_back({ POT2, 99, true }); });
      Check("what is not there is left out", g.Has(HOUSE) && !g.Has(SHOP) && !g.Live(88) && !g.Live(99) && !g.Live(P5) && !g.Live(0) && g.Why(POT2) == "The transformer is not connected to the line"); }

    // ---- a big map, and asked again and again
    { Map m; constexpr uint32_t N = 5000;
      m.sources = { { 1, true, true, "The supply" } }; m.wires = { { 1, 10 } };
      for (uint32_t i = 0; i < N; i++) { m.poles.push_back(10 + i); if (i) m.wires.push_back({ 9 + i, 10 + i }); }
      m.pots = { { 2, 9 + N, true } }; m.users = { { 3 } }; m.cables = { { 2, 3 } };
      Grid g; const auto ms = [](auto f) { const auto t = std::chrono::steady_clock::now(); f(); return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t).count(); };
      const double first = ms([&] { g.Set(m); }), again = ms([&] { for (int i = 0; i < 100; i++) g.Set(m); }) / 100;
      printf("     %u poles in a row: %.2f ms, and %.3f ms when nothing changed\n", N, first, again);
      Check("5000 poles in a row", g.Has(3) && g.Live(10 + N / 2) && again < first); }

    // ---- the switches over a save
    const auto usual = [](uint32_t id) -> std::optional<bool> { if (id == HOUSE || id == SHOP) return true; if (id == SUPPLY || id == GEN || id == POT || id == POT2) return false; return std::nullopt; };
    { Switches s; Check("as they come", s.On(HOUSE, true) && !s.On(SUPPLY, false));
      s.Put(SUPPLY, true); s.Put(HOUSE, false); s.Put(SHOP, true); s.Put(GEN, true); s.Put(GEN, false); s.Put(P1, true);
      base::Data d; s.Save(&d, usual);
      Check("only what is not as usual is written, and only that it is on or off", base::Write(d).find("P") == std::string::npos && d.All("switch").size() == 2 && d.All("switch")[0]->keys.size() == 2);
      Switches t; t.Put(POT, true); t.Open(d); Check("and comes back", t.On(SUPPLY, false) && !t.On(HOUSE, true) && t.On(SHOP, true) && !t.On(GEN, false) && !t.On(POT, false));
      t.Drop(SUPPLY); Check("another thing in its place starts anew", !t.On(SUPPLY, false)); }
    { base::Data d, after; std::string why;                        // as the version before wrote it: all things, with what had tripped, blown and burnt
      Check("an old save can be read", base::Parse("[[switch]]\nid = 1\non = true\nblown = false\nburnt = false\nheat = 0\n[[switch]]\nid = 2\non = false\nblown = false\nburnt = false\nheat = 0\n"
          "[[switch]]\nid = 5\non = true\nblown = false\nburnt = true\nheat = 2.4\n[[switch]]\nid = 12\non = false\nblown = true\nburnt = false\nheat = 1.1\n[[switch]]\nid = 6\non = true\nblown = false\nburnt = false\nheat = 0\n[[switch]]\non = true\n", &d, &why));
      Switches s; s.Open(d);
      Map m = Whole(); m.sources[0].on = s.On(SUPPLY, false); m.pots = { { POT, P3, s.On(POT, false) }, { POT2, P2, s.On(POT2, false) } }; m.users[0].on = s.On(HOUSE, true); m.cables.push_back({ POT2, SHOP });
      Grid g; g.Set(m); Check("a burnt transformer works again, a blown fuse is a good one that is open", g.Has(HOUSE) && Dark(g, SHOP, "The transformer's fuse is open"));
      s.Put(POT2, true); m.pots[1].on = s.On(POT2, false); g.Set(m); Check("until somebody shuts it", g.Has(SHOP));
      s.Save(&after, usual); Check("the rest is not written again", after.All("switch").size() == 3 && base::Write(after).find("blown") == std::string::npos && base::Write(after).find("heat") == std::string::npos); }
    // ---- a substation: from off the map over two towers, through a switch and a breaker, down to the street
    { enum : uint32_t { SRC = 100, T1, T2, SW, BR, BUS, TR, B = 0x80000000 };
      const auto station = [&](auto change) {
          Map m = Whole();
          m.sources[0] = { SRC, true, true, "The off-map power source" };
          m.poles.insert(m.poles.end(), { T1, T2 });
          m.links = { { SW, SW | B, true, "The disconnect switch" }, { BR, BR | B, true, "The circuit breaker" }, { BUS, BUS | B, true, "The bus stand" } };
          m.steps = { { TR, TR, TR | B } };
          m.wires = { { SRC, T1 }, { T1, T2 }, { T2, SW }, { SW | B, BUS }, { BUS | B, BR }, { BR | B, TR }, { TR | B, P1 }, { P1, P2 }, { P2, P3 } };
          change(m);
          Grid g; g.Set(m); return g; };
      { Grid g = station([](Map&) {}); Check("the street has power from off the map", g.Has(HOUSE) && g.Why(HOUSE).empty() && g.Why(TR).empty() && g.Live(T2) && g.Live(BR | B) && g.Live(TR | B) && g.Live(P1)); }
      { Grid g = station([](Map& m) { m.sources[0].on = false; }); Check("the source off", Dark(g, HOUSE, "The off-map power source is switched off") && !g.Live(T1)); }
      { Grid g = station([](Map& m) { m.links[1].on = false; }); Check("the breaker open", Dark(g, HOUSE, "The circuit breaker is open") && g.Live(BR) && !g.Live(BR | B) && !g.Live(TR) && g.Why(TR) == "The circuit breaker is open"); }
      { Grid g = station([](Map& m) { m.links[0].on = m.links[1].on = false; }); Check("both open: the one nearer to the power first", Dark(g, HOUSE, "The disconnect switch is open")); }
      { Grid g = station([](Map& m) { m.links[1].on = false; m.sources[0].on = false; }); Check("open, and nothing behind it", Dark(g, HOUSE, "The off-map power source is switched off")); }
      { Grid g = station([](Map& m) { m.wires.erase(m.wires.begin() + 5); }); Check("no wire on the high side", Dark(g, HOUSE, "The substation transformer has no wire on its high side")); }
      { Grid g = station([](Map& m) { m.wires.erase(m.wires.begin() + 1); }); Check("a span is missing", Dark(g, HOUSE, "No off-map power source feeds the substation transformer")); }
      { Grid g = station([](Map& m) { m.wires.erase(m.wires.begin() + 6); }); Check("nothing to the street", Dark(g, HOUSE, "Its line is not tied to a grid supply") && g.Why(TR).empty()); }
      { Grid g = station([](Map& m) { m.links[1].on = false; m.sources.push_back({ SUPPLY2, true, true, "The supply" }); m.wires.push_back({ SUPPLY2, P1 }); });
        Check("the street's own power does not go up", g.Has(HOUSE) && g.Live(TR | B) && !g.Live(TR) && !g.Live(BR | B) && g.Why(TR) == "The circuit breaker is open"); }
      { Grid g = station([](Map& m) { m.links.push_back({ T1, TR, false, "The bypass" }); m.links[1].on = false; m.links.back().on = true; }); Check("round the open breaker", g.Has(HOUSE)); }
    }
    return Done();
}
