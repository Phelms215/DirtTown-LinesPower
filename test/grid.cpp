// A short line, a transformer, two buildings and a generator, as they are built in the game
#include "../src/net/grid.h"
#include "check.h"
#include <cmath>
using namespace grid;
enum : uint32_t { SUPPLY = 1, P1, P2, P3, POT, HOUSE, SHOP, GEN, W1, W2, W3, CABLE, CABLE2 };
static Map Whole() {
    Map m;
    m.poles = { P1, P2, P3 };
    m.sources = { { SUPPLY, SUPPLY_KVA, true }, { GEN, GENERATOR_KVA, false } };
    m.wires = { { W1, SUPPLY, P1, 15 }, { W2, P1, P2, 50 }, { W3, P2, P3, 60 } };
    m.pots = { { POT, P3, 1 } };
    m.users = { { HOUSE, 8, "house", 100 }, { SHOP, 18, "shop", 200 } };
    m.cables = { { CABLE, POT, HOUSE, 22 } };
    return m;
}
static std::vector<News> all;
static void Run(Grid& g, double s, double hour = 18) { for (double t = 0; t < s; t += .5) for (const News& n : g.Step(.5, hour)) all.push_back(n); }
static bool Said(const char* kind, uint32_t id) { for (const News& n : all) if (n.kind == kind && n.id == id) return true; return false; }
static Grid Up() { Grid g; g.Set(Whole()); g.Flip(SUPPLY); g.Flip(POT); Run(g, 3); return g; }

int main() {
    { Grid g; g.Set(Whole()); Run(g, 2);
      Check("nothing is live before the supply is switched on", !g.Live(P1) && !g.Live(HOUSE) && g.Kw(HOUSE) == 0);
      Check("the card says why", g.Why(HOUSE) == "There is no power on the line");
      g.Flip(SUPPLY); Run(g, 1); Check("the line is live, the house is not", g.Live(P3) && !g.Live(HOUSE) && g.Why(HOUSE) == "The transformer's fuse is open");
      all.clear(); g.Flip(POT); Run(g, 1); Check("the fuse in: the house has power", g.Live(HOUSE) && Said("on", HOUSE) && g.Kw(HOUSE) > 7 && g.Why(HOUSE).empty());
      Check("at about 240 V", g.Volts(HOUSE) > 225 && g.Volts(HOUSE) < 250);
      Check("the supply gives what is used", g.Kw(SUPPLY) > 7 && g.Kw(SUPPLY) < 9);
      g.Flip(HOUSE); Run(g, 1); Check("its main breaker off", g.Kw(HOUSE) == 0 && g.Why(HOUSE) == "Its main breaker is off"); }
    { Grid g = Up(); Map m = Whole(); m.wires[1].b = 0; m.wires[1].up = false; m.wires[1].soil = "dirt"; all.clear(); g.Set(m);
      Check("a live wire on the ground is dangerous", g.Underfoot(W2, 1) > 50 && g.Underfoot(W2, 1) > g.Underfoot(W2, 20));
      Run(g, 5); Check("and trips the supply", Said("trip", SUPPLY) && !g.On(SUPPLY) && !g.Live(P1) && g.Underfoot(W2, 1) == 0);
      g.Flip(SUPPLY); Run(g, 5); Check("again while it is down", !g.On(SUPPLY));
      g.Set(Whole()); g.Flip(SUPPLY); Run(g, 5); Check("mended it stays on", g.On(SUPPLY) && g.Kw(HOUSE) > 7); }
    { Grid g = Up(); Map m = Whole(); m.cables.push_back({ CABLE2, POT, SHOP, 30 }); all.clear(); g.Set(m); Run(g, 7200, 10);
      Check("a house and a workshop on one transformer go", g.Kw(SHOP) > 16 && !Said("burnt", POT) && !Said("fuse", POT));
      for (uint32_t k = 20; k < 22; k++) { m.users.push_back({ k, 18, "shop", 200 }); m.cables.push_back({ k + 10, POT, k, 20 }); }
      g.Set(m); Run(g, 7200, 10); Check("three workshops blow its fuse", Said("fuse", POT) && !g.Live(HOUSE) && g.Of(POT).blown && g.Flip(POT));
      m.users.pop_back(); m.cables.pop_back(); g.Set(m); g.Renew(POT); Check("a new one goes in", !g.Flip(POT));
      all.clear(); Run(g, 7200, 10); Check("two and the house overheat it, then it burns out", Said("hot", POT) && Said("burnt", POT) && g.Of(POT).burnt && g.Why(HOUSE) == "The transformer is burnt out");
      Grid h; h.switches = g.switches; h.Set(m); Run(h, 2); Check("it stays burnt over a save", !h.Live(HOUSE) && h.On(SUPPLY)); }
    { Grid g; Map m = Whole(); m.wires.clear(); m.pots.clear(); m.cables = { { CABLE, GEN, HOUSE, 20 }, { CABLE2, GEN, SHOP, 40 } }; g.Set(m); Run(g, 1);
      Check("a generator that does not run", g.Why(HOUSE) == "The generator does not run"); g.Flip(GEN); Run(g, 3);
      Check("runs both", g.Kw(HOUSE) > 7 && g.Kw(SHOP) > 9 && g.Kw(GEN) > 16);
      for (uint32_t k = 20; k < 24; k++) { m.users.push_back({ k, 18, "shop", 200 }); m.cables.push_back({ k + 10, GEN, k, 20 }); }
      all.clear(); g.Set(m); Run(g, 600, 10); Check("too many trip it", Said("trip", GEN) && !g.On(GEN) && !g.Live(HOUSE)); }
    { Grid g; Map m = Whole(); m.pots[0].pole = 0; g.Set(m); g.Flip(SUPPLY); Run(g, 1); Check("its lead is not on the wire", g.Why(HOUSE) == "The transformer is not connected to the line");
      m.cables[0].from = 77; m.wires.push_back({ 50, 88, 99, 10 }); g.Set(m); Run(g, 1); Check("what is gone does no harm", !g.Live(HOUSE));
      Grid e; Run(e, 1); Check("nor does an empty map", !e.Live(3) && e.Kw(3) == 0 && e.Why(3) == "It has no cable yet"); }
    return Done();
}
