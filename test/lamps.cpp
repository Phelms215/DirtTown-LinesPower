// The lights: their table against the models, a save of them, where a lantern goes, what each is plugged in to, a row of road lights, and the mast
#include "../src/base/file.h"
#include "../src/net/lamps.h"
#include "check.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#define CHECK(x) Check(#x, x)
using namespace lamps;
static bool Near(double a, double b, double by = 1e-3) { return std::fabs(a - b) < by; }
static bool Near(const V& a, const V& b, double by = 1e-3) { return Near(a.x, b.x, by) && Near(a.y, b.y, by) && Near(a.z, b.z, by); }
static base::Data Again(const base::Data& d) { base::Data out; std::string why; if (!base::Parse(base::Write(d), &out, &why)) Check(why.c_str(), false); return out; }
static base::Figures figures;
static const base::Point& Figure(const char* what, const char* name) { return figures.At(what, name); }

static void Table() {
    for (int k = 0; k < KINDS; k++) {
        const Sort& s = What((Kind)k);
        Kind back = KINDS;
        CHECK(s.kind == k && Named(s.name, &back) && back == k && s.heads >= 1 && s.heads <= HEADS && s.reach > 0 && s.wide > 0 && s.wide < 180);
        const std::vector<base::Point>& row = figures.rows[std::string("lights.") + s.name];
        Check((std::string(s.name) + ": its model shines from as many places").c_str(), row.size() == (size_t)s.heads * 2);
        for (size_t i = 0; i + 1 < row.size() && i / 2 < HEADS; i += 2) {
            const Shine& h = s.head[i / 2];
            CHECK(Near({ row[i].at[0], row[i].at[1], row[i].at[2] }, { h.at[0], h.at[1], h.at[2] }) && Near({ row[i + 1].at[0], row[i + 1].at[1], row[i + 1].at[2] }, { h.to[0], h.to[1], h.to[2] }));
            CHECK(Near(std::hypot(h.to[0], h.to[1], h.to[2]), 1));
        }
        CHECK(Carried((Kind)k) == (s.cord > 0));
    }
    CHECK(Near(figures.Number("light_trailer", "mast_stroke", 0), STROKE));
    std::string file;
    CHECK(base::ReadFile("build/lines_power_items/official/lines_power/lp_road_light.toml", &file) && Near(std::atof(file.substr(file.find("mass = ") + 7, 12).c_str()), ROAD_KG));
    const Beam b = From(What(FLOOD), 0, { 10, 2, 5 }, 3.14159265 / 2);      // its front looks along x
    CHECK(Near(b.at, { 10.11, 3.62, 5 }) && b.to.x > .9 && b.to.y < 0 && Near(b.to.z, 0));
    Beam g{ { 1, 2, 3 }, { 0, -4, 0 } };
    CHECK(Good(&g, 20, 120) && Near(g.to, { 0, -1, 0 }) && !Good(&g, 0, 120) && !Good(&g, 20, 400));
    g.to = {}; CHECK(!Good(&g, 20, 120));
    g = { { NAN, 0, 0 }, { 0, 1, 0 } }; CHECK(!Good(&g, 20, 120));
}

static void Kept() {
    Book b;
    const uint32_t one = b.Add(FLOOD, { 1, 2, 3 }, .5).id, two = b.Add(LANTERN, { 4, 5, 6 }, 1).id, three = b.Add(PATH, { 7, 8, 9 }, 0).id;
    CHECK(one == FIRST && two == FIRST + 1 && b.Of(one)->on);
    b.Of(two)->on = false;
    base::Data d;
    b.Save(&d);
    Book c;
    c.Open(Again(d));
    CHECK(c.All().size() == 3 && c.Of(one)->kind == FLOOD && c.Of(one)->on && Near(c.Of(one)->at, { 1, 2, 3 }) && Near(c.Of(one)->yaw, .5) && c.Of(two)->kind == LANTERN && !c.Of(two)->on && c.Of(three)->kind == PATH);
    c.Remove(two);
    CHECK(!c.Of(two) && c.Add(POST, {}, 0).id == FIRST + 3);       // no number is given twice
    // broken rows, each costs only itself
    base::Data e, back;
    std::string why;
    CHECK(base::Parse(R"(
[[lamp]]
id = 67108865
kind = "post_lamp"
at = [1, 2, 3]
yaw = 0
on = true
[[lamp]]
id = 67108865
kind = "path_light"
at = [1, 2, 3]
[[lamp]]
id = 67108866
kind = "disco_ball"
at = [1, 2, 3]
[[lamp]]
id = 67108867
kind = "road_light"
at = [1, 2, 3]
[[lamp]]
id = 67108868
kind = "flood_light"
at = [1, 2]
[[lamp]]
id = 12
kind = "flood_light"
at = [1, 2, 3]
[[lamp]]
kind = "flood_light"
[[lamp]]
id = "three"
kind = 4
at = "here"
[[lamp]]
id = 67108875
kind = "flood_light"
at = [4, 5, 6]
yaw = 1
on = false
)", &e, &why));
    Book f;
    f.Open(e);
    CHECK(f.All().size() == 2 && f.Of(67108865)->kind == POST && f.Of(67108865)->on && f.Of(67108875) && !f.Of(67108875)->on && f.Add(PATH, {}, 0).id == 67108876);
    Book old;
    old.Open(base::Data{});                                        // a save from before there were lights
    CHECK(old.All().empty());

    Masts m;
    m.Set(5, true); m.Set(9, true); m.Set(9, false); m.Set(7, true); m.Set(5, true);
    base::Data k;
    m.Save(&k, { 5, 9 });                                          // 7 was sold
    Masts n;
    n.Open(Again(k));
    CHECK(n.Up(5) && !n.Up(9) && !n.Up(7) && k.All("light_mast").size() == 1);
}

static void Walls() {
    mounts::Wall w;
    w.a = { 0, 0, 0 }; w.b = { 6, 0, 0 }; w.thick = .2; w.high = 2.6; w.skin[0] = w.skin[1] = .02; w.holes = { { 2, 3, 0, 2.1 } };
    V at;
    double yaw = 0;
    std::string why;
    CHECK(OnWall(w, { 1, 1.7, 2 }, { 0, 0, -1 }, 3, &at, &yaw, &why) && Near(at, { 1, 1.7, .12 }) && Near(yaw, 0));
    CHECK(OnWall(w, { 1, 1.7, -2 }, { 0, 0, 1 }, 3, &at, &yaw, &why) && Near(at, { 1, 1.7, -.12 }) && Near(std::fabs(yaw), 3.14159265));      // from its other side
    CHECK(OnWall(w, { .02, 2.55, 2 }, { 0, 0, -1 }, 3, &at, &yaw, &why) && at.x > WALL_HALF[0] && at.y < 2.6 - WALL_HALF[1]);      // it stays off the edges
    CHECK(!OnWall(w, { 2.5, 1.7, 2 }, { 0, 0, -1 }, 3, &at, &yaw, &why) && why == "There is a door or a window in the way");
    CHECK(OnWall(w, { 2.5, 2.36, 2 }, { 0, 0, -1 }, 3, &at, &yaw, &why));      // over the door
    CHECK(!OnWall(w, { 1, 1.7, 5 }, { 0, 0, -1 }, 3, &at, &yaw, &why) && why.empty());
    CHECK(!OnWall(w, { 1, 1.7, 2 }, { 0, 0, 1 }, 3, &at, &yaw, &why) && why.empty());
    CHECK(!OnWall(w, { 9, 1.7, 2 }, { 0, 0, -1 }, 3, &at, &yaw, &why) && why.empty());
}

static void Plugs() {
    std::vector<Lamp> v;
    const auto put = [&](Kind k, double x) { Lamp l; l.id = FIRST + (uint32_t)v.size(); l.kind = k; l.at = { x, 0, 0 }; v.push_back(l); return v.size() - 1; };
    const size_t flood = put(FLOOD, 10), away = put(FLOOD, 40), p1 = put(PATH, 28), p2 = put(PATH, 35), p3 = put(PATH, 42), p5 = put(PATH, 60), post = put(POST, 43);
    std::vector<Feeder> f = { { 1, { 0, 0, 0 }, true, "generator", "" }, { 2, { 12, 0, 0 }, false, "outlet", "It is plugged in to an outlet without power" } };
    std::vector<Fed> r = Plug(v, f);
    CHECK(r[flood].live && r[flood].by == 0 && r[flood].why.empty());      // not the nearer one, which is dead
    CHECK(!r[away].live && r[away].by < 0 && r[away].why.find("within 15 m") != std::string::npos);
    CHECK(r[p1].live && !r[p1].over && r[p2].live && r[p2].over == v[p1].id && r[p3].live && r[p3].over == v[p2].id);      // from one to the next
    CHECK(!r[p5].live && r[p5].why.find("another path light within 8 m") != std::string::npos);
    CHECK(!r[post].live);                                          // a path light feeds no post lamp
    CHECK(Bunch(v, v[p2].id).size() == 3 && Bunch(v, v[p5].id).size() == 1 && Bunch(v, v[post].id).size() == 1 && Bunch(v, 5).empty());
    f[0].live = false; f[0].why = "It does not run";
    r = Plug(v, f);
    CHECK(!r[flood].live && r[flood].by == 1 && r[flood].why == f[1].why && !r[p3].live && !r[p3].why.empty());
    CHECK(Plug({}, f).empty() && !Plug(v, {})[flood].live);
}

static bool Same(std::vector<uint32_t> a, std::vector<uint32_t> b) { std::sort(a.begin(), a.end()); std::sort(b.begin(), b.end()); return a == b; }
static void Rows() {
    enum : uint32_t { GEN = 1, POT, POLE, GRID, A = 10, B, C, D, E };
    const std::vector<uint32_t> lights = { A, B, C, D, E };
    std::vector<Pair> cables = { { GEN, A }, { A, B }, { C, B }, { D, E } };
    CHECK(Same(Row(C, lights, cables), { A, B, C }) && Same(Row(D, lights, cables), { D, E }) && Row(GEN, lights, cables).empty());
    const auto net = [&](bool gen, bool off_b, bool grid_on) {
        grid::Map m;
        m.poles = { POLE }; m.sources = { { GEN, false, gen }, { GRID, true, grid_on } }; m.wires = { { GRID, POLE } }; m.pots = { { POT, POLE, true } };
        for (const uint32_t l : lights) m.users.push_back({ l, !(off_b && l == B) });
        m.cables = Through(lights, cables);
        grid::Grid g;
        g.Set(std::move(m));
        return g;
    };
    grid::Grid g = net(true, false, true);
    CHECK(g.Has(A) && g.Has(B) && g.Has(C) && !g.Has(D) && g.Why(D) == grid::NO_CABLE);
    g = net(true, true, true);
    CHECK(g.Has(A) && !g.Has(B) && g.Live(B) && g.Has(C));         // one that is off still hands it on
    g = net(false, false, true);
    CHECK(!g.Has(A) && !g.Has(C) && !g.Why(C).empty() && g.Why(C) != grid::NO_CABLE);
    cables.push_back({ POT, E });
    g = net(false, false, true);
    CHECK(g.Has(D) && g.Has(E) && !g.Has(A));
    cables.push_back({ C, D });                                    // one row now, with two feeds
    g = net(false, false, true);
    CHECK(g.Has(A) && g.Has(C) && g.Has(E));
    cables.push_back({ A, E });                                    // in a ring
    CHECK(Same(Row(A, lights, cables), lights) && Through(lights, cables).size() == 10);
    CHECK(Through({}, cables).empty() && Through(lights, {}).empty());
}

static void Planned() {                                            // a row of them along a road, as Planner draws it: one every 30 m, a cable from each to the next
    using namespace layout;
    const Sizes sizes = Measure(Figure);
    CHECK(sizes.whole && sizes.lamp.y > 5);
    const rope::Ground flat = [](double, double) { return 0.; };
    Plan p;
    const auto put = [&](layout::Kind k, double x, double z) { Thing t; t.id = (uint32_t)(p.things.size() + p.runs.size() + 1); t.kind = k; t.at = t.drawn = { x, 0, z }; Stand(sizes, &t); p.things.push_back(t); return t.id; };
    const auto tie = [&](uint32_t a, uint32_t b) { const std::string no = May(p, CABLE, p.Of(a), *p.Of(b)); if (no.empty()) { Run r; r.id = (uint32_t)(p.things.size() + p.runs.size() + 1); r.kind = CABLE; r.a = a; r.b = b; p.runs.push_back(r); } return no; };
    const auto said = [&](const char* what) { const auto w = Check(p, flat); return std::count_if(w.begin(), w.end(), [&](const Warning& k) { return k.text.find(what) != std::string::npos; }); };
    std::vector<uint32_t> row;
    for (int i = 0; i < 6; i++) { row.push_back(put(LAMP, 0, i * LAMP_STEP)); if (i) CHECK(tie(row[(size_t)i - 1], row[(size_t)i]).empty()); }
    CHECK(said("No cable goes from this row of 6 road lights to a transformer or a generator") == 1 && Check(p, flat).size() == 1);      // once for all of it, and the cables hang high enough
    CHECK(!Net(p).Has(row[3]));
    CHECK(tie(row[0], row[1]) == "There is a cable between these two already" && tie(row[1], row[0]) == "There is a cable between these two already");
    CHECK(tie(row[0], row[5]).find("A reel has 60 m") != std::string::npos);
    const uint32_t gen = put(GENERATOR, 4, -5), house = put(HOUSE, 30, 30), second = put(GENERATOR, 5, 30), third = put(GENERATOR, 5, 35);
    CHECK(tie(gen, row[0]).empty() && Net(p).Has(row[0]) && Net(p).Has(row[5]) && !Net(p).Has(house));
    CHECK(said("row of") == 0);
    CHECK(tie(row[2], house) == "It goes to a transformer, a generator or the next road light" && tie(house, row[2]) == "It goes from a building to a transformer or a generator");
    CHECK(tie(row[1], second).empty() && tie(third, row[1]) == "This road light has three cables already");
    const auto needs = Needs(p, LAMP, nullptr);
    CHECK(needs.size() == 1 && std::string(needs[0].item) == "lp_road_light" && needs[0].amount == 1);
    const uint32_t alone = put(LAMP, 50, 0);
    CHECK(said("No cable goes to this road light") == 1 && !Net(p).Has(alone));
    const Hung h = Look(*p.Of(row[0]), *p.Of(row[1]), 0, flat);
    CHECK(h.low > CABLE_LOW);
    // and as it is built: two of them stand, with their cable
    std::vector<Piece> plan = { { 1, LAMP, PLANNED, { 0, 0, 0 }, 0, {}, "" }, { 2, LAMP, PLANNED, { 0, 0, 30 }, 0, {}, "" }, { 3, CABLE, PLANNED, {}, 0, { 1, 2 }, "" }, { 4, LAMP, PLANNED, { 0, 0, 60 }, 0, {}, "" } };
    std::vector<Real> there = { { 71, LAMP, { .5, 0, 0 }, 0, false }, { 72, LAMP, { 0, 0, 30.4 }, 0, false }, { 73, LAMP, { 0, 0, 64 }, 0, false } };
    const auto steps = Match(there, { { CABLE, 72, 71 } }, plan, false);
    const auto built = [&](uint32_t id) { return std::any_of(steps.begin(), steps.end(), [&](const Step& s) { return s.what == Step::TURN && s.piece.id == id && s.piece.state == BUILT; }); };
    CHECK(built(1) && built(2) && built(3) && !built(4));          // the last stands 4 m off: that is another one
}

static void Cranked() {
    double low = 0, high = 0;
    float ask[2];
    bool first = true;
    int n = 0;
    for (; n < 4000; n++) { Cranks(true, low, high, ask); if (!ask[0] && !ask[1]) break; if (high > .03 && low < STROKE - .03) first = false; low += ask[0] * .22 / 60; high += ask[1] * .22 / 60; }
    CHECK(first && Near(low, STROKE, .011) && Near(high, STROKE, .011) && n < 20 * 60);
    first = true;
    for (n = 0; n < 4000; n++) { Cranks(false, low, high, ask); if (!ask[0] && !ask[1]) break; if (low < STROKE - .03 && high > .03) first = false; low += ask[0] * .22 / 60; high += ask[1] * .22 / 60; }
    CHECK(first && Near(low, 0, .011) && Near(high, 0, .011) && n < 20 * 60);
    Cranks(true, STROKE - .1, STROKE, ask);                        // it sank a little: it goes up again
    CHECK(ask[0] > 0);
}

int main() {
    std::string text, why;
    if (!base::ReadFile("build/lines_power/lines_power_models/figures.toml", &text) || !base::ReadFigures(text, &figures, &why)) { Check("no figures.toml: test/run.sh makes it", false); return Done(); }
    Table(); Kept(); Walls(); Plugs(); Rows(); Planned(); Cranked();
    return Done();
}
