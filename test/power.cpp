// The checks of lineworks/test/power.luau: a dam, a big line, a substation and a town.
#include "../src/net/power.h"
#include "check.h"
#include <chrono>
#include <cmath>
using namespace net; using std::string;
static std::vector<News> all;
static const char* ORDER[] = { "generator breaker", "yard breaker", "line switch", "sub breaker", "feeder breaker", "fuse A", "fuse B", "fuse C" };
static string N(int k) { return std::to_string(k); }
static Power Town(bool simple = false) {
    Power g(simple);
    for (auto [b, kv] : std::initializer_list<std::pair<const char*, double>>{ { "dam", 13.8 }, { "dam low", 13.8 }, { "yard", 138 }, { "yard line", 138 }, { "tower end", 138 }, { "sub in", 138 }, { "sub high", 138 }, { "sub low", 12.47 }, { "feeder", 12.47 }, { "main st", 12.47 }, { "far st", 12.47 }, { "factory", 12.47 } }) g.AddBus(b, kv);
    g.Source("dam generator", "dam", 12000); g.Switch("generator breaker", "dam", "dam low", Sort::generator, 700);
    g.Transformer("step up", "dam low", "yard", 15000, .08); g.Switch("yard breaker", "yard", "yard line", Sort::breaker, 80);
    g.Line("big line", "yard line", "tower end", 1.4, .12, 600); g.Switch("line switch", "tower end", "sub in", Sort::disconnect, 600); g.Switch("sub breaker", "sub in", "sub high", Sort::main, 60);
    g.Transformer("sub transformer", "sub high", "sub low", 10000, .08); g.Switch("feeder breaker", "sub low", "feeder", Sort::breaker, 400);
    g.Line("main street", "feeder", "main st", .3, .35, 400); g.Line("far street", "main st", "far st", .4, .7, 200); g.Line("factory line", "main st", "factory", .1, .35, 400); g.Load("factory", "factory", 1500, "factory", true);
    for (string p : { "A", "B", "C" }) {
        const string hv = "fused " + p, lv = "homes " + p;
        g.AddBus(hv, 12.47, p); g.AddBus(lv, .24, "S"); g.Switch("fuse " + p, p == "C" ? "far st" : "main st", hv, Sort::fuse, 12, p); g.Transformer("pole " + p, hv, lv, 50, .02, p);
        for (int k = 1; k <= 5; k++) { const string n = "house " + p + N(k); g.AddBus(n, .24, "S"); g.Line("drop " + p + N(k), lv, n, .03, .5, 200, "S"); g.Load(n, n, 6, "house"); }
    }
    return g;
}
static void Run(Power& g, double s, double hour = 12, double dt = .5) { for (int i = 0; i < std::ceil(s / dt - 1e-9); i++) for (const News& n : g.Step(dt, hour)) all.push_back(n); }
static bool Said(const string& kind, const string& name = "") { for (const News& n : all) if (n.kind == kind && (name.empty() || n.name == name)) return true; return false; }
static Power Up(bool simple = false) { Power g = Town(simple); g.P("dam generator").on = true; for (const char* s : ORDER) g.Close(s); all.clear(); Run(g, 5); return g; }
static bool Is(Power& g, const string& load, const char* state) { return g.P(load).state == state; }
static std::pair<double, double> Made(Power& g) {
    double made = 0, used = 0; int i = 0;
    for (char p : { 'A', 'B', 'C' }) made += g.P("dam generator").amps[(size_t)i++] * g.Volts("dam", p) * 13.8 / std::sqrt(3.0);
    for (const auto& t : g.Parts()) used += t->takes;
    return { made, used };
}
int main() {
    { Power g = Town(); Run(g, 5); Check("nothing is live before the dam runs", !g.Live("dam") && Is(g, "house A1", "dark"));
      g.P("dam generator").on = true; Run(g, 1); Check("the dam is live but the yard is not", g.Live("dam") && !g.Live("yard")); }
    { Power g = Up(); Check("the town has power", Is(g, "house A1", "on") && Is(g, "house C5", "on") && Is(g, "factory", "on")); const auto [m, u] = Made(g); printf("     made %.0f kW, used %.0f kW\n", m, u);
      Check("what the dam makes is used and lost", m > u && u > m * .93); Check("voltage falls along the way", g.Level("yard") > g.Level("sub low") && g.Level("sub low") > g.Level("house C5"));
      all.clear(); for (int h = 0; h < 48; h++) Run(g, 900, h / 2.0, 5); Check("an ordinary day trips nothing", !Said("trip") && !Said("fuse") && !Said("hot") && !Said("burnt")); }
    { Power g = Up(); all.clear(); g.Drop("drop A2", 'S'); Run(g, 60); Check("a house wire down blows its own fuse only", Said("fuse", "fuse A") && !Said("trip") && Is(g, "house A1", "dark") && Is(g, "house B1", "on"));
      Check("a blown fuse will not shut", !g.Close("fuse A")); g.Mend("drop A2", 'S'); g.Renew("fuse A"); Check("a new one does", g.Close("fuse A")); Run(g, 5); Check("the house is back", Is(g, "house A2", "on")); }
    { Power g = Up(); all.clear(); g.Drop("main street", 'B'); Run(g, 60); Check("a street wire down trips the feeder", Said("trip", "feeder breaker") && !Said("trip", "sub breaker") && !Said("trip", "dam generator") && g.Live("sub low"));
      all.clear(); g.Close("feeder breaker"); Run(g, 60); Check("again while it is down", Said("trip", "feeder breaker")); g.Mend("main street", 'B'); g.Close("feeder breaker"); Run(g, 60); Check("and holds once mended", Is(g, "house B1", "on")); }
    { Power g = Up(); all.clear(); g.Drop("big line", 'A'); Run(g, 60); Check("a big wire down trips the yard", Said("trip", "yard breaker") && !Said("trip", "generator breaker") && !Said("trip", "dam generator") && g.Live("yard")); }
    { Power g = Up(); g.P("main street").phases = "AB"; Run(g, 5); Check("with one wire missing the factory stops", Is(g, "factory", "stopped")); Check("and only its homes are dark", Is(g, "house C1", "dark") && Is(g, "house A1", "on")); }
    { Power g = Up(); all.clear(); for (int k = 6; k <= 12; k++) g.Load("more " + N(k), "homes B", 6, "house"); Run(g, 3600, 19, 5); Check("too many homes: hot, or the fuse goes", Said("hot", "pole B") || Said("fuse", "fuse B")); Check("nothing else suffers", Is(g, "house A1", "on")); }
    { Power g = Up(); all.clear(); g.P("fuse B").rated = 40; for (int k = 6; k <= 15; k++) g.Load("more " + N(k), "homes B", 6, "house"); Run(g, 7200, 19, 5); Check("with too big a fuse it burns out", Said("burnt", "pole B") && !Said("fuse")); }
    { Power g = Up(); g.Remove("far street"); g.Line("far street", "main st", "far st", 25, .7, 200); g.Load("mill", "far st", 1200); Run(g, 5, 19); Check("a long thin line leaves the end dim", Is(g, "house C1", "dim") && Is(g, "house A1", "on")); }
    { Power g = Up(); all.clear(); g.Open("line switch"); Run(g, 1); Check("a switch opened under load is an arc flash", Said("flash")); }
    { Power g = Up(); all.clear(); g.Open("feeder breaker"); g.Open("sub breaker"); Run(g, 2); g.Open("line switch"); Run(g, 2); Check("breaker first is safe", !Said("flash"));
      Check("it locks out", g.Lock("line switch", "Pat") && !g.Close("line switch")); Check("only its owner takes the lock off", !g.Unlock("line switch", "Sam") && g.Unlock("line switch", "Pat")); Check("a dead bus tests dead", !g.Live("feeder"));
      Check("and takes grounds", g.Ground("feeder", true)); all.clear(); g.Close("line switch"); g.Close("sub breaker"); Run(g, 2); g.Close("feeder breaker"); Run(g, 30); Check("forgotten grounds trip it", Said("trip", "feeder breaker")); }
    { Power g = Up(); Check("grounds on a live bus are an arc flash", !g.Ground("main st", true)); }
    { Power g; g.AddBus("trailer", .24, "S"); g.Source("generator", "trailer", 30).on = true; for (int k = 1; k <= 3; k++) { const string c = "camp " + N(k); g.AddBus(c, .24, "S"); g.Line("cable " + N(k), "trailer", c, .05, .3, 200, "S"); g.Load(c, c, 8); }
      all.clear(); Run(g, 600); Check("a generator trailer carries three camps", Is(g, "camp 3", "on") && !Said("trip")); for (int k = 4; k <= 6; k++) g.Load("extra " + N(k), "trailer", 8); Run(g, 600); Check("and trips on six", Said("trip", "generator") && Is(g, "camp 1", "dark")); }
    { Power g = Town(); g.Source("home generator", "house A1", 10).on = true; g.Close("fuse A"); g.P("fuse A").rated = 1e9; Run(g, 1); Check("a house generator makes the dead street live", g.Live("main st")); }
    { Power g = Up(); all.clear(); g.Drop("far street", 'C', "clay", 1); Run(g, 120); Check("a wire on wet clay trips the feeder", Said("trip", "feeder breaker")); }
    { Power g = Up(); all.clear(); g.Drop("far street", 'C', "sand"); Run(g, 600); Check("on dry sand it lies there live", !Said("trip") && g.Live("main st") && g.Underfoot("main st", 'C', 1) > 200);
      double safe = 0; while (g.Underfoot("main st", 'C', safe) > 50) safe += .5; Check("the ground is dangerous some way out", safe > 8 && safe < 40); g.Open("feeder breaker"); Run(g, 1); Check("and safe once switched off", g.Underfoot("main st", 'C', 0) == 0); }
    auto yard = [&](bool grid, bool gravel) { Power g = Up(); all.clear(); g.Station("town sub", { "sub high", "sub low" }, "dirt", 0, grid, gravel); Run(g, 2); const bool before = Said("shock"); g.Short("sub low", 'A'); Run(g, 1); return !before && Said("shock"); };
    Check("no copper grid: the fence is deadly", yard(false, true)); Check("a grid without gravel is not enough", yard(true, false)); Check("both keep it safe", !yard(true, true));
    { Power g = Up(); g.P("feeder breaker").recloses = true; all.clear(); g.Drop("main street", 'B'); Run(g, 6); g.Mend("main street", 'B'); Run(g, 60); Check("a recloser brings the street back", Said("trip") && Said("reclose") && !Said("lockout") && Is(g, "house B1", "on")); Run(g, 90);
      all.clear(); g.Drop("main street", 'B'); Run(g, 120); int n = 0; for (const News& x : all) n += x.kind == "reclose"; Check("and gives up after three tries", n == 3 && Said("lockout") && !g.P("feeder breaker").shut);
      g.Mend("main street", 'B'); Check("until someone shuts it", g.Close("feeder breaker")); Run(g, 5); Check("by hand", Is(g, "house B1", "on")); }
    { Power g = Up(); g.P("feeder breaker").recloses = true; g.Drop("main street", 'B'); for (int i = 0; i < 99 && g.P("feeder breaker").shut; i++) Run(g, .5); Check("never onto a lock", g.Lock("feeder breaker", "Pat")); Run(g, 60); Check("it stays open", !g.P("feeder breaker").shut); }
    { Power g = Up(); g.Remove("far street"); g.Line("far street", "main st", "far st", 1.2, .7, 200); g.Drop("far street", 'C'); Run(g, 60); const auto& l = g.P("feeder breaker").last; Check("the panel says which wire and how far", l.phase == 'C' && l.km && *l.km > .2 && *l.km < .5); }
    { Power g = Up(); g.Remove("big line"); g.Line("big line", "yard line", "tower end", 1.4, 26, 600); g.Load("mill", "sub low", 5000); Run(g, 5, 19); const double low = g.Level("sub low"); g.P("sub transformer").regulates = true; Run(g, 300, 19); const double now = g.Level("sub low");
      Check("the regulator lifts the town", low < .95 && now > .985 && now < 1.02); const auto [m, u] = Made(g); Check("and makes no power from nothing", m > u); }
    auto pair = [&](double angle, double slip) { Power g = Up(); all.clear(); g.AddBus("plant", 12.47); g.Source("plant generator", "plant", 2000); g.Switch("tie", "plant", "main st", Sort::breaker, 200); g.Start("plant generator", angle, slip); Run(g, 1); return g; };
    { Power g = pair(120, 0); Check("two live sides out of step", std::fabs(*g.Apart("tie")) > 100); g.Close("tie"); Run(g, 1); Check("joining them wrecks the smaller", Said("flash", "tie") && g.P("plant generator").hurt && Is(g, "house A1", "on")); }
    { Power g = pair(-40, 5); double s = 0; while (std::fabs(*g.Apart("tie")) > 5 && s < 100) { Run(g, .5); s += .5; } Check("they line up", g.Close("tie")); Run(g, 60); Check("and share the load", !Said("flash") && !Said("trip") && g.Read("plant generator").kw > 50 && !g.Apart("tie")); }
    { Power g = Up(); all.clear(); g.Source("home generator", "house A1", 10); g.Start("home generator"); Run(g, 1); Check("a generator started onto a live house is wrecked", Said("flash", "home generator") && g.P("home generator").hurt); }
    { Power g = Up(); const auto r = g.Read("sub breaker"); Check("the panel reads", r.kv > 130 && r.kw > 1000 && r.state == "closed"); }
    { Power g = Up(true); Check("simple mode: full power", Is(g, "house C5", "on") && g.Level("house C5") == 1); all.clear(); for (int k = 1; k <= 90; k++) g.Load("more " + N(k), "homes B", 6, "house"); g.Open("line switch"); g.Close("line switch"); Run(g, 7200, 19, 5); Check("nothing trips or burns", !Said("trip") && !Said("fuse") && !Said("burnt") && !Said("flash")); }
    { Power g = Up(); for (int s = 1; s <= 40; s++) { const string a = "street " + N(s); g.AddBus(a, 12.47); g.Line(a, s % 8 == 1 ? "main st" : "street " + N(s - 1), a, .05, .35, 400); for (int k = 1; k <= 4; k++) { const string n = "h" + N(s) + "." + N(k); g.AddBus(n, .24, "S"); g.Transformer("t" + n, a, n, 25, .02, string(1, "ABC"[s % 3])); g.Load(n, n, 5, "house"); } }
      g.Line("ring", "street 8", "street 40", .1, .35, 400); const auto t = std::chrono::steady_clock::now(); for (int i = 0; i < 100; i++) g.Step(.01, 19); printf("     a town of 175 homes with a ring: %.2f ms a go\n", std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t).count() / 100); Check("a town with a ring", Is(g, "h40.4", "on")); }
    return Done();
}
