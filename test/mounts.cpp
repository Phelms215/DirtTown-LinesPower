// Power hookups on walls (src/net/mounts.h) and the three parts of a factory's (src/net/plant.h)
#include "../src/net/hookups.h"
#include "../src/net/mounts.h"
#include "../src/net/plant.h"
#include "check.h"
#include <cmath>
using namespace mounts;
#define CHECK(...) Check(#__VA_ARGS__, (__VA_ARGS__))
constexpr double PI = 3.14159265358979;
static bool Near(double a, double b, double e = .002) { return std::fabs(a - b) < e; }
static bool Near(const V& a, const V& b, double e = .002) { return rope::Far(a, b) < e; }
static V Turned(double x, double y, double z, double yaw) { return { x * std::cos(yaw) + z * std::sin(yaw), y, z * std::cos(yaw) - x * std::sin(yaw) }; }
// A wall of 6 x 2.4 m along x, turned, its foot so high up
static Wall Of(double yaw, double foot = 0, double high = 2.4) { Wall w; w.id = 1; w.a = Turned(-3, foot, 0, yaw); w.b = Turned(3, foot, 0, yaw); w.thick = .15; w.high = high; return w; }
static bool Look(const Wall& w, Sort s, double yaw, double x, double y, double from, Place* p, std::string* why) {      // straight at the wall at x, y, from so far before it
    const V eye = Turned(x, y, from, yaw), way = Turned(0, 0, from > 0 ? -1 : 1, yaw);
    return At(w, s, eye, way, 3, p, why);
}
static void Finish(Mount* m) { for (size_t i = 0; i < Parts(m->sort).size(); i++) m->screws[i] = SCREWS; m->up = true; }

int main() {
    std::string why;
    Place p;
    for (const double yaw : { 0., PI / 6, -2.5 }) for (const double foot : { 0., 3. }) {      // straight, turned 30 degrees, and on the second story
        const Wall w = Of(yaw, foot);
        CHECK(Look(w, HOUSE, yaw, 1, foot + 1.43, 1.5, &p, &why) && Near(p.at, Turned(1, foot + 1.2, .075, yaw), .03) && Near(std::remainder(p.yaw - yaw, 2 * PI), 0) && Near(p.over, 1.2, .03));
        CHECK(Look(w, HOUSE, yaw, 1, foot + 1.43, -1.5, &p, &why) && Near(p.at, Turned(1, foot + 1.2, -.075, yaw), .03) && Near(std::fabs(std::remainder(p.yaw - yaw, 2 * PI)), PI));      // from the other side
        CHECK(Behind(w, p) && !Look(w, HOUSE, yaw, 1, foot + 1.43, 4, &p, &why) && why.empty() && !Look(w, HOUSE, yaw, 4, foot + 1.43, 1, &p, &why) && why.empty() && !Look(w, HOUSE, yaw, 1, foot + 4, 1, &p, &why));
        Mount m;
        m.sort = HOUSE; m.on = p; m.top = Top(HOUSE, 0);
        const V at = Planned(HOUSE, p);
        CHECK(Near(Real(HOUSE, at, p.yaw).at, p.at) && Near(std::fabs(Turned(at.x, 0, at.z, -yaw).z), .175));
        // the cable is tied where the plan has it
        const layout::Sizes none{};
        layout::Thing t; t.kind = layout::HOOKUP_HOUSE; t.at = at; t.yaw = p.yaw;
        layout::Stand(none, &t);
        CHECK(Near(t.tie[0], m.Tie()) && Near(m.Tie().y, foot + 1.2 + 2.6, .03));
    }
    {   // where it does not go
        Wall w = Of(0);
        CHECK(Look(w, WAREHOUSE, 0, 2.9, 1, 1, &p, &why) && Near(p.at.x, 3 - .02 - .8));      // it moves in from the end of the wall
        CHECK(Look(w, WAREHOUSE, 0, 0, .1, 1, &p, &why) && Near(p.at.y, .02) && Look(w, WAREHOUSE, 0, 0, 2.4, 1, &p, &why) && Near(p.at.y + 1.65, 2.38));
        w.holes = { { 2.6, 3.5, 0, 2.05 } };                       // a door in the middle
        CHECK(!Look(w, HOUSE, 0, 0, 1.4, 1, &p, &why) && why == "There is a door or a window in the way" && Look(w, HOUSE, 0, 1.5, 1.4, 1, &p, &why));
        w.holes = { { 2.6, 3.5, 1.6, 2.2 } };                      // a window
        CHECK(!Look(w, HOUSE, 0, 0, .5, 1, &p, &why) && why == "Its pipe would go over a door or a window");
        w = Of(0, 0, 1.2);
        CHECK(!Look(w, WAREHOUSE, 0, 0, .8, 1, &p, &why) && why == "This wall is too small for it" && Look(w, HOUSE, 0, 0, .8, 1, &p, &why));
        w = Of(0); w.skin[0] = .1;                                 // brick to its left. The wall runs to +x, so that is -z
        CHECK(Look(w, HOUSE, 0, 0, 1.4, 1, &p, &why) && Near(p.at.z, .075) && Look(w, HOUSE, 0, 0, 1.4, -1, &p, &why) && Near(p.at.z, -.175) && Behind(w, p));
        Place q = p; q.at.z = 1; CHECK(!Behind(w, q)); q = p; q.yaw += PI / 2; CHECK(!Behind(w, q)); q = p; q.at.y = 3; CHECK(!Behind(w, q)); q = p; q.yaw += PI; CHECK(!Behind(w, q));
    }
    {   // put together, step by step
        Book b;
        Mount& m = b.Add(WAREHOUSE, { { 5, .2, 5 }, .5, 2.2 }, 0);
        CHECK(m.id == FIRST && Wants(m) == "The meter cabinet and the main switch and the wire gutter are missing" && After(m).what == Next::PART);
        m.screws[1] = 0;
        CHECK(m.Has(MAIN) && !m.Has(METER) && !m.Has(HOUSE_BOX) && After(m).what == Next::SCREW && After(m).part == MAIN && Wants(m) == "The main switch is not screwed on yet");
        m.screws[1] = 2; m.screws[0] = 2;
        CHECK(After(m).what == Next::PART && After(m).part == GUTTER && Wants(m) == "The wire gutter is missing");
        m.screws[2] = 1; CHECK(After(m).what == Next::SCREW && After(m).screw == 1);
        m.screws[2] = 2; CHECK(After(m).what == Next::PIPE && Wants(m) == "Its pipe is not up yet");
        m.up = true; CHECK(After(m).what == Next::NOTHING && Wants(m).empty());
        b.Add(HOUSE, { { 0, 1, 0 }, 0, 0 }, 3);
        CHECK(b.Near(WAREHOUSE, { { 5.1, .2, 5 }, .5, 0 }) == b.Of(FIRST) && !b.Near(HOUSE, { { 5, .2, 5 }, .5, 0 }) && !b.Near(HOUSE, { { 0, 4, 0 }, 0, 0 }));
        CHECK(Clash(b.All()[0], HOUSE, { { 5, 1, 5 }, .5, 0 }) && !Clash(b.All()[0], HOUSE, { { 5, 3.2, 5 }, .5, 0 }) && !Clash(b.All()[0], HOUSE, { { 5, 1, 5 }, .5 + PI, 0 }));
        CHECK(Near(b.All()[1].top, 3) && Near(Top(WAREHOUSE, 1), 1.95) && Near(Top(HOUSE, 9), 9));
        // over a save
        base::Data d, e;
        b.Save(&d);
        std::string no;
        const std::string text = base::Write(d);
        Book c;
        CHECK(base::Parse(text, &e, &no)); c.Open(e);
        CHECK(c.All().size() == 2 - 1 && c.All()[0].id == FIRST && c.All()[0].up && Near(c.All()[0].on.at, { 5, .2, 5 }) && Near(c.All()[0].on.over, 2.2));      // the second had no part on it
        Finish(b.Of(FIRST + 1)); b.Remove(FIRST); d = {}; b.Save(&d); c.Open(d);
        CHECK(c.All().size() == 1 && c.Of(FIRST + 1)->up && c.Add(SHOP, {}, 0).id == FIRST + 2);      // taken off, its number is not given again
        base::Data bad;
        bad.Add("hookup").Set("id", 5.).Set("sort", 0).Set("at", base::Array{ 0, 0, 0 }); bad.Add("hookup").Set("id", (double)FIRST).Set("sort", 7).Set("at", base::Array{ 0, 0, 0 }); bad.Add("hookup").Set("id", (double)FIRST).Set("sort", 0).Set("at", base::Array{ 0, 0 });
        bad.Add("hookup").Set("id", (double)FIRST + 9).Set("sort", 2).Set("at", base::Array{ 0, 0, 0 }).Set("screws", base::Array{ 2, 9 }).Set("up", true);
        c.Open(bad); CHECK(c.All().size() == 1 && !c.All()[0].up && c.All()[0].screws[1] == 2 && c.All()[0].screws[2] == -1);
        c.Open({}); CHECK(c.All().empty());
    }
    {   // a cable from behind the wall
        Mount m; m.sort = HOUSE; m.on = { { 0, 1.2, 0 }, 0, 4 }; m.top = 2.6;
        CHECK(Through(m, { 0, 8, -10 }) && !Through(m, { 0, 8, 10 })); m.on.over = 1.2; CHECK(!Through(m, { 0, 8, -10 })); m.on.over = 0; CHECK(!Through(m, { 0, 8, -10 }));
    }
    {   // brick on one side of a wall that is turned: that side is thicker, the other is not
        const double s = std::sin(.5236), c = std::cos(.5236);
        Wall w; w.id = 1; w.a = { 3, 0, 4 }; w.b = { 3 + 6 * c, 0, 4 - 6 * s }; w.thick = .15; w.high = 2.4; w.skin[0] = .1;
        int brick = 0, bare = 0;
        for (const double side : { -1., 1. }) {
            Place p; p.at = { 3 + 3 * c + side * s * .075, .2, 4 - 3 * s + side * c * .075 }; p.yaw = side > 0 ? .5236 : .5236 + PI;
            CHECK(Behind(w, p));
            brick += Near(Skin(w, p), .1); bare += Near(Skin(w, p), 0);
        }
        CHECK(brick == 1 && bare == 1);
    }
    for (int s = 0; s < SORTS; s++) {                              // the parts lie within what the plan shows, and beside one another
        const std::vector<Part> all = Parts((Sort)s);
        const looks::Look look = hookups::Look(*hookups::Of(KindOf((Sort)s)), 0);
        looks::Block r{ 9, -9, 9, -9, 9, -9 };
        for (const looks::Block& k : look) { r.x0 = std::min(r.x0, k.x0); r.x1 = std::max(r.x1, k.x1); r.y1 = std::max(r.y1, k.y1); r.z1 = std::max(r.z1, k.z1); }
        for (const Part a : all) {
            const Piece& p1 = What(a);
            bool in = p1.at[0] - p1.half[0] > r.x0 - .01 && p1.at[0] + p1.half[0] < r.x1 + .01 && p1.at[1] + p1.half[1] < r.y1 && p1.at[2] + p1.half[2] < r.z1 + .01 && Near(p1.at[2], p1.half[2]);
            for (const auto& q : p1.screw) in = in && std::fabs(q[0] - p1.at[0]) < p1.half[0] && std::fabs(q[1] - p1.at[1]) < p1.half[1];
            for (const Part b : all) if (a != b) { const Piece& p2 = What(b); in = in && (std::fabs(p1.at[0] - p2.at[0]) > p1.half[0] + p2.half[0] - .001 || std::fabs(p1.at[1] - p2.at[1]) > p1.half[1] + p2.half[1] - .001); }
            Check((std::string(p1.title) + " fits").c_str(), in);
        }
    }
    {   // a factory's
        using namespace plant;
        const auto at = [](uint32_t id, plant::Part q, double x, double z, double yaw, double off = 0) { return Stood{ id, q, { x + std::sin(yaw) * plant::PIECES[q].z + off, 0, z + std::cos(yaw) * plant::PIECES[q].z }, yaw }; };
        std::vector<Stood> all{ at(3, FRAME, 10, 10, .5), at(1, SWITCHGEAR, 10, 10, .5), at(2, TRANSFORMER, 10, 10, .5, .2) };
        auto s = Together(all);
        CHECK(s.size() == 1 && s[0].Whole() && s[0].id[SWITCHGEAR] == 1 && s[0].id[FRAME] == 3 && Near(s[0].at, { 10, 0, 10 }) && Missing(s[0]).empty() && Near(plant::Place(s[0], FRAME), all[0].at));
        all[2].at.x += .5; s = Together(all);
        CHECK(s.size() == 2 && !s[0].Whole() && Missing(s[0]) == "Its transformer is not at its place yet" && s[1].id[TRANSFORMER] == 2 && Missing(s[1]) == "Its switchgear and its line frame are not at its place yet");
        all[2].at.x -= .5; all[0].yaw += PI; CHECK(!Together(all)[0].Whole());
        all[0].yaw -= PI; all.push_back(at(4, SWITCHGEAR, 20, 10, 0)); all.push_back(at(5, TRANSFORMER, 20, 10, 0)); all.push_back(at(6, FRAME, 20, 10, 0)); s = Together(all);
        CHECK(s.size() == 2 && s[0].Whole() && s[1].Whole() && s[1].id[TRANSFORMER] == 5);
        CHECK(Together({}).empty() && plant::Of("lp_plant_frame") == FRAME && plant::Of("lp_pole") == -1);
    }
    return Done();
}
