// Plans of lines: how they hang, what is said about them, what they take, and how the plan follows what is built
#include "../src/base/data.h"
#include "../src/base/file.h"
#include "../src/line/pole.h"
#include "../src/net/hookups.h"
#include "../src/net/layout.h"
#include "check.h"
#include <algorithm>
#include <cmath>
#include <cstring>
using namespace layout;
#define CHECK(x) Check(#x, x)
static base::Figures figures;
static const base::Point& Figure(const char* what, const char* name) { return figures.At(what, name); }
static const char* const FIGURES = R"(
[pole]
butt = { body = "thing", at = [0, 0.165, -5.2] }
insulator_1 = { body = "thing", at = [-1.12, 0.34, 6.41] }
insulator_2 = { body = "thing", at = [0.45, 0.34, 6.41] }
insulator_3 = { body = "thing", at = [1.12, 0.34, 6.41] }
transformer = { body = "thing", at = [0, 0.165, 4.7] }
service = { body = "thing", at = [0, 0.29292, 3.7] }
[transformer]
pole = { body = "thing", at = [0, 0.5, -0.5] }
[supply]
high_1 = { body = "thing", at = [-0.55, 2.78, -0.45] }
high_2 = { body = "thing", at = [-0.55, 2.78, 0] }
high_3 = { body = "thing", at = [-0.55, 2.78, 0.45] }
[tower_base]
foot = { body = "thing", at = [0, 1.29, -2.4] }
head = { body = "thing", at = [0, 1.29, 3.6] }
[tower_middle]
foot = { body = "thing", at = [0, 1.04, -3] }
head = { body = "thing", at = [0, 1.04, 3] }
[tower_top]
foot = { body = "thing", at = [0, 0.78, -2.5] }
head = { body = "thing", at = [0, 0.78, 2.5] }
[tower_arm]
pin_1 = { body = "thing", at = [0, 2.16, -4.5] }
pin_2 = { body = "thing", at = [0, 2.16, 0] }
pin_3 = { body = "thing", at = [0, 2.16, 4.5] }
[hv_source]
a_1 = { body = "thing", at = [-1.6, 3.98, 0] }
a_2 = { body = "thing", at = [0, 3.98, 0] }
a_3 = { body = "thing", at = [1.6, 3.98, 0] }
[hv_switch]
a_1 = { body = "thing", at = [-1.6, 3.76, -0.88] }
a_2 = { body = "thing", at = [0, 3.76, -0.88] }
a_3 = { body = "thing", at = [1.6, 3.76, -0.88] }
b_1 = { body = "thing", at = [-1.6, 3.76, 0.88] }
b_2 = { body = "thing", at = [0, 3.76, 0.88] }
b_3 = { body = "thing", at = [1.6, 3.76, 0.88] }
[hv_breaker]
a_1 = { body = "thing", at = [-1.6, 3.3884, -0.94502] }
a_2 = { body = "thing", at = [0, 3.3884, -0.94502] }
a_3 = { body = "thing", at = [1.6, 3.3884, -0.94502] }
b_1 = { body = "thing", at = [-1.6, 3.3884, 0.94502] }
b_2 = { body = "thing", at = [0, 3.3884, 0.94502] }
b_3 = { body = "thing", at = [1.6, 3.3884, 0.94502] }
[hv_transformer]
a_1 = { body = "thing", at = [-1, 4.075, -0.45] }
a_2 = { body = "thing", at = [0, 4.075, -0.45] }
a_3 = { body = "thing", at = [1, 4.075, -0.45] }
b_1 = { body = "thing", at = [-1, 3.175, 0.52] }
b_2 = { body = "thing", at = [0, 3.175, 0.52] }
b_3 = { body = "thing", at = [1, 3.175, 0.52] }
[hv_frame]
a_1 = { body = "thing", at = [-2.6, 7.62, 0] }
a_2 = { body = "thing", at = [0, 7.62, 0] }
a_3 = { body = "thing", at = [2.6, 7.62, 0] }
[hv_bus]
a_1 = { body = "thing", at = [-1.6, 3.73, -2.95] }
a_2 = { body = "thing", at = [0, 3.73, -2.95] }
a_3 = { body = "thing", at = [1.6, 3.73, -2.95] }
b_1 = { body = "thing", at = [-1.6, 3.73, 2.95] }
b_2 = { body = "thing", at = [0, 3.73, 2.95] }
b_3 = { body = "thing", at = [1.6, 3.73, 2.95] }
[generator]
plug_1 = { body = "thing", at = [0.6, 0.7, 0.62] }
plug_2 = { body = "thing", at = [0.6, 0.7, 0.75] }
plug_3 = { body = "thing", at = [0.6, 0.7, 0.88] }
[house]
service = { body = "thing", at = [4.17, 5.88, 0] }
[workshop]
service = { body = "thing", at = [7.17, 6.51, 0] }
[road_light]
service = { body = "thing", at = [0, 5.9, 0] }
[insulator]
groove = [0, 0.185, 0]
)";
static Sizes sizes;
static bool Near(double a, double b, double by = .01) { return std::fabs(a - b) < by; }
static const double PI = 3.14159265358979;
static double Flat(double, double) { return 0; }

static uint32_t Put(Plan& p, Kind k, double x, double z, double yaw = 0, State s = PLANNED) {
    Thing t;
    t.id = (uint32_t)(p.things.size() + p.runs.size() + 1); t.kind = k; t.state = s; t.at = t.drawn = { x, 0, z }; t.yaw = yaw;
    Stand(sizes, &t);
    p.things.push_back(t);
    return t.id;
}
static uint32_t Tie(Plan& p, Kind k, uint32_t a, uint32_t b, State s = PLANNED) {
    Run r;
    r.id = (uint32_t)(p.things.size() + p.runs.size() + 1); r.kind = k; r.state = s; r.a = a; r.b = b;
    p.runs.push_back(r);
    return r.id;
}
static uint32_t Hang(Plan& p, uint32_t pole, State s = PLANNED) {
    const Thing on = *p.Of(pole);
    const uint32_t id = Put(p, TRANSFORMER, 0, 0, on.yaw, s);
    Thing& t = p.things.back();
    t.at = t.drawn = Out(on, sizes.hung);
    Stand(sizes, &t);
    return id;
}
static std::vector<Warning> Wrong(const Plan& p, const rope::Ground& g = Flat) { return Check(p, g); }
static std::string Lacks(const Plan& p, uint32_t id) { return Net(p).Why(id); }      // to have power, once all of it is built
static bool Says(const std::vector<Warning>& w, uint32_t id, const char* what) { return std::any_of(w.begin(), w.end(), [&](const Warning& k) { return k.id == id && k.text.find(what) != std::string::npos; }); }
static bool Quiet(const std::vector<Warning>& w) { for (const Warning& k : w) printf("     said: %u %s\n", k.id, k.text.c_str()); return w.empty(); }
static double High(const std::vector<V>& v) { double y = -1e9; for (const V& p : v) y = std::max(y, p.y); return y; }
static double Low(const std::vector<V>& v) { double y = 1e9; for (const V& p : v) y = std::min(y, p.y); return y; }

// ---- Planner's side: does what Match asks for
struct Board {
    std::vector<Piece> all;
    uint32_t next = 1;
    int changes = 0;
    Piece* Of(uint32_t id) { for (Piece& p : all) if (p.id == id) return &p; return nullptr; }
    uint32_t Add(Piece p) { p.id = next++; all.push_back(p); return p.id; }
    uint32_t Plan(Kind k, double x, double z) { Piece p; p.kind = k; p.at = { x, 0, z }; return Add(p); }
    uint32_t Line(Kind k, uint32_t a, uint32_t b) { Piece p; p.kind = k; p.ends[0] = a; p.ends[1] = b; return Add(p); }
    void Remove(uint32_t id) { std::erase_if(all, [&](const Piece& p) { return p.id == id || p.ends[0] == id || p.ends[1] == id; }); }
    void Do(const Step& s) {
        changes++;
        const Piece& p = s.piece;
        if (s.what == Step::ADD) { Add(p); return; }
        if (!Of(p.id)) { Check("a step for a piece that is there", false); return; }
        if (s.what == Step::TURN) Of(p.id)->state = p.state;
        else if (s.what == Step::NOTE) Of(p.id)->note = p.note;
        else if (s.what == Step::REMOVE) Remove(p.id);
        else {
            const uint32_t to = Add(p);
            for (Piece& l : all) for (uint32_t& e : l.ends) if (e == p.id) e = to;
            Remove(p.id);
        }
    }
    int Follow(const std::vector<Real>& things, const std::vector<Strung>& runs, bool add = true) {      // returns how often it had to be asked
        for (int n = 0; n < 8; n++) { const auto s = Match(things, runs, all, add); if (s.empty()) return n; for (const Step& k : s) Do(k); }
        Check("it comes to rest", false);
        return 8;
    }
    int Count(Kind k, State s) const { return (int)std::count_if(all.begin(), all.end(), [&](const Piece& p) { return p.kind == k && p.state == s; }); }
    State Is(uint32_t id) { const Piece* p = Of(id); Check("it is still on the plan", p != nullptr); return p ? p->state : PLANNED; }
};

int main() {
    std::string why, text;
    Check("the figures", base::ReadFigures(FIGURES, &figures, &why));
    sizes = Measure(Figure);
    CHECK(sizes.whole);
    {   // where things are tied. A pole's wires are 10 m up, its first one to the left of where its arm looks
        Plan p;
        const Thing a = *p.Of(Put(p, POLE, 10, 20));
        CHECK(Near(a.tie[0].x, 11.12) && Near(a.tie[0].y, 11.61 + .185 - 1.8) && Near(a.tie[0].z, 20.175) && Near(a.tie[1].x, 9.55) && Near(a.tie[2].x, 8.88));
        const Thing steel = *p.Of(Put(p, TOWER, 40, 20));              // a tower's lie across its line, the first to the right
        CHECK(Near(steel.tie[0].x, 35.5) && Near(steel.tie[2].x, 44.5) && Near(steel.tie[0].z, 20) && Near(steel.tie[1].x, 40));
        CHECK(Near(steel.tie[0].y, 17 + 2.16) && Needs(p, TOWER, nullptr).size() == 4);
        const Thing b = *p.Of(Put(p, POLE, 10, 20, PI / 2));       // it looks along +x: its left is -z
        CHECK(Near(b.tie[0].x, 10.175) && Near(b.tie[0].z, 18.88));
        const Thing t = *p.Of(Hang(p, a.id));
        CHECK(Near(t.at.x, 10) && Near(t.at.y, 9.9 - 1.8 - .5) && Near(t.at.z, 20.5) && Near(t.tie[0].y, 8.9 - 1.8) && Near(t.tie[0].z, 20.128));
        const Thing h = *p.Of(Put(p, HOUSE, 0, 0));
        CHECK(Near(h.tie[0].x, 4.17) && Near(h.tie[0].y, 5.88));
    }
    {   // a span: how much it sags, and over what
        Plan p;
        const uint32_t a = Put(p, POLE, 0, 0), b = Put(p, POLE, 0, 50), c = Put(p, POLE, 0, 100, PI);
        const Hung h = Look(*p.Of(a), *p.Of(b), 0, Flat);
        CHECK(Near(h.metres, 50.3) && Near(h.sag, std::sqrt(3 * 50 * .3 / 8)) && Near(h.low, 9.995 - h.sag, .02));
        for (int n = 0; n < 3; n++) { const auto v = Strand(*p.Of(a), *p.Of(b), 0, n, 16, Flat); CHECK(v.size() == 17 && Near(High(v), 9.995) && Near(Low(v), h.low, .02) && rope::Far(v[0], p.Of(a)->tie[n]) < .001); }
        CHECK(Strand(*p.Of(a), *p.Of(b), 0, 3, 16, Flat).empty());
        const auto v = Strand(*p.Of(b), *p.Of(c), 0, 0, 16, Flat);      // turned half round: the strands do not cross
        CHECK(rope::Far(v.back(), p.Of(c)->tie[2]) < .001);
        const auto hill = [](double, double z) { return z > 15 && z < 35 ? 6. : 0.; };
        CHECK(Near(Look(*p.Of(a), *p.Of(b), 0, hill).low, h.low - 6, .02) && Low(Strand(*p.Of(a), *p.Of(b), 0, 0, 16, [](double, double) { return 9.; })) > 9);
        CHECK(Look(*p.Of(a), *p.Of(b), 0, [](double, double) { return (double)NAN; }).low > 1e8);
    }
    {   // where a line may go
        Plan p;
        const uint32_t a = Put(p, POLE, 0, 0), b = Put(p, POLE, 0, 50), c = Put(p, POLE, 0, 131), d = Put(p, POLE, 0, 134), s = Put(p, SUPPLY, 0, -20), far_ = Put(p, SUPPLY, 0, 170), h = Put(p, HOUSE, 30, 0);
        const auto may = [&](Kind k, uint32_t from, uint32_t to) { return May(p, k, from ? p.Of(from) : nullptr, *p.Of(to)); };
        CHECK(may(LINE, 0, a).empty() && may(LINE, a, b).empty() && may(LINE, s, a).empty() && !may(LINE, 0, h).empty() && !may(LINE, s, far_).empty());
        CHECK(may(LINE, b, c) == "That is 81 m. The most is 80 m. Put a pole between them" || may(LINE, b, c) == "That is 81.0 m. The most is 80 m. Put a pole between them");
        CHECK(may(LINE, c, d) == "That is 3.0 m. The least is 5 m" && may(LINE, d, far_) == "That is 37 m. The supply's wires reach 25 m");
        Tie(p, LINE, b, a); CHECK(!may(LINE, a, b).empty());
        const uint32_t t = Hang(p, a), gen = Put(p, GENERATOR, 30, 20), shop = Put(p, WORKSHOP, 100, 0);
        CHECK(may(CABLE, t, h).empty() && may(CABLE, h, t).empty() && may(CABLE, gen, h).empty() && !may(CABLE, t, gen).empty() && !may(CABLE, h, shop).empty() && !may(CABLE, 0, a).empty());
        CHECK(may(CABLE, t, shop).find("A reel has 60 m") != std::string::npos);
        Tie(p, CABLE, t, h); CHECK(may(CABLE, 0, h) == "This house has a cable already" && may(CABLE, t, h) == "This house has a cable already");
        for (int i = 0; i < 3; i++) Tie(p, CABLE, gen, Put(p, HOUSE, 30. + i * 20, 40));
        CHECK(may(CABLE, 0, gen) == "All three plugs of this generator are taken");
    }
    {   // which way a pole looks
        Plan p;
        double off = 0;
        const uint32_t a = Put(p, POLE, 0, 0), b = Put(p, POLE, 0, 50), c = Put(p, POLE, 50, 50, PI / 2);
        CHECK(!Askew(p, *p.Of(a), &off));
        Tie(p, LINE, a, b); CHECK(Askew(p, *p.Of(b), &off) && Near(off, 0));
        Tie(p, LINE, b, c); CHECK(Askew(p, *p.Of(b), &off) && Near(off, 45));      // a corner of 90 degrees, halved
        CHECK(Askew(p, *p.Of(c), &off) && Near(off, 0));
        CHECK(Says(Wrong(p), b, "Turn this pole 45 degrees to the left"));
        p.things[1].yaw = PI / 4; CHECK(Askew(p, *p.Of(b), &off) && Near(off, 0) && !Says(Wrong(p), b, "Turn this pole"));
    }
    {   // a whole site with nothing wrong, then one thing after the other
        Plan p;
        const uint32_t s = Put(p, SUPPLY, 0, -15, PI / 2), a = Put(p, POLE, 0, 0), b = Put(p, POLE, 0, 50), c = Put(p, POLE, 0, 100);
        const uint32_t l0 = Tie(p, LINE, s, a), l1 = Tie(p, LINE, a, b), l2 = Tie(p, LINE, b, c), t = Hang(p, c), h = Put(p, HOUSE, 25, 100, PI), k = Tie(p, CABLE, t, h);
        CHECK(Quiet(Wrong(p)));
        CHECK(Net(p).Has(h) && Lacks(p, h).empty() && Lacks(p, t).empty());
        const auto hill = [](double, double z) { return z > 15 && z < 35 ? 4.2 : 0.; };
        CHECK(Says(Wrong(p, hill), l1, "Wire too low: 3.4 m over the ground. Keep it 5.5 m up") && !Says(Wrong(p, hill), l0, "low"));
        CHECK(Says(Wrong(p, [](double, double z) { return z > 15 && z < 35 ? 9. : 0.; }), l1, "Wire on the ground here"));
        Plan q = p; for (Thing& x : q.things) x.state = BUILT; for (Run& r : q.runs) r.state = BUILT;
        CHECK(Quiet(Wrong(q, hill)));                              // what stands is not the plan's business
        q = p; q.things[3].at.z = q.things[3].drawn.z = 145; Stand(sizes, &q.things[3]);
        { const auto x = Wrong(q); CHECK(Says(x, l2, "Span too long: 95 m. The most is 80 m") && Says(x, t, "hangs on no pole") && Says(x, l2, "feeds nothing") && Lacks(q, h) == "The transformer is not connected to the line"); }
        q = p; q.runs.erase(q.runs.begin()); { const auto x = Wrong(q); CHECK(Says(x, l2, "no grid supply") && Says(x, s, "No line goes from this supply") && !Says(x, h, "") && Lacks(q, h) == "Its line is not tied to a grid supply" && Lacks(q, t) == Lacks(q, h)); }
        q = p; q.runs.pop_back(); { const auto x = Wrong(q); CHECK(Says(x, h, "No cable goes to this house") && Says(x, t, "No cable goes from this transformer") && !Says(x, k, "") && Lacks(q, h) == "It has no cable yet" && Lacks(q, t).empty()); }
        q = p; Put(q, POLE, 40, 40); CHECK(Says(Wrong(q), q.things.back().id, "No line goes to this pole"));
        q = p; q.things[5].at.x = 90; Stand(sizes, &q.things[5]); CHECK(Says(Wrong(q), k, "Cable too long: 87 m. A reel has 60 m"));
        q = p; q.things[0].at.z = -40; Stand(sizes, &q.things[0]); CHECK(Says(Wrong(q), l0, "Too far from the supply: 40 m. Its wires reach 25 m"));
        q = p; Put(q, GENERATOR, 60, 60); CHECK(Says(Wrong(q), q.things.back().id, "No cable goes from this generator"));
        // as many on one transformer as cables can reach, and three on a generator
        q = p; for (int i = 0; i < 6; i++) { const uint32_t w = Put(q, WORKSHOP, -25, 70. + i * 11); Tie(q, CABLE, i % 2 ? t : w, i % 2 ? w : t); CHECK(Net(q).Has(w)); } CHECK(Quiet(Wrong(q)) && Net(q).Has(h));
        q = {}; const uint32_t gen = Put(q, GENERATOR, 0, 0); for (int i = 0; i < 3; i++) { const uint32_t w = Put(q, WORKSHOP, 20, i * 10.); Tie(q, CABLE, gen, w); CHECK(Net(q).Has(w)); } CHECK(Quiet(Wrong(q)));
        // what other mods brought and is joined to it counts as well: a turbine instead of the supply, a pump on the transformer
        q = p; q.runs.erase(q.runs.begin()); q.things.erase(q.things.begin()); CHECK(Says(Wrong(q), l2, "no grid supply"));
        CHECK(!Net(q).Has(h)); q.guests = { a }; CHECK(Quiet(Wrong(q)) && Net(q).Has(h));
        q = p; q.guests = { t }; CHECK(Quiet(Wrong(q)) && Net(q).Has(h));
        q = p; q.runs.pop_back(); q.guests = { t }; CHECK(!Says(Wrong(q), t, "No cable goes from"));
        q = p; q.guests = { 500 }; CHECK(Quiet(Wrong(q)));
        CHECK(Quiet(Wrong({})) && !Net({}).Has(1));
        q = p; q.runs.push_back({ 77, LINE, PLANNED, 500, 501, 0 }); q.runs.push_back({ 78, CABLE, PLANNED, h, h, 0 }); Wrong(q); CHECK(Net(q).Has(h));      // what is not there does no harm
    }
    {   // from off the map over two towers into a substation, and down to the street
        Plan p;
        const uint32_t src = Put(p, SOURCE, 0, -30), t1 = Put(p, TOWER, 0, 0), t2 = Put(p, TOWER, 0, 110), f = Put(p, FRAME, 0, 135), sw = Put(p, OPENER, 0, 143), bus = Put(p, BUS, 0, 150), br = Put(p, BREAKER, 0, 157), tr = Put(p, STEPDOWN, 0, 165);
        const uint32_t a = Put(p, POLE, 0, 180), b = Put(p, POLE, 0, 230), pot = Hang(p, b), h = Put(p, HOUSE, 25, 230, PI), c0 = Put(p, CONTROL, 12, 150);
        const auto may = [&](Kind k, uint32_t from, uint32_t to) { return May(p, k, from ? p.Of(from) : nullptr, *p.Of(to)); };
        CHECK(may(HIGHLINE, src, t1).empty() && may(HIGHLINE, t1, t2).empty() && may(HIGHLINE, t2, f).empty() && may(HIGHLINE, br, tr).empty() && may(LINE, tr, a).empty() && may(LINE, a, tr).empty());
        CHECK(!may(LINE, 0, t1).empty() && !may(HIGHLINE, 0, a).empty() && !may(HIGHLINE, tr, a).empty() && !may(LINE, 0, br).empty() && !may(HIGHLINE, 0, c0).empty());
        CHECK(may(HIGHLINE, t2, tr).find("These wires reach 40 m") != std::string::npos && may(LINE, tr, b).find("The transformer's wires reach 25 m") != std::string::npos);
        CHECK(Tie(*p.Of(br), *p.Of(bus)) == p.Of(br)->tie && Tie(*p.Of(br), *p.Of(tr)) == p.Of(br)->back && Tie(*p.Of(tr), *p.Of(a)) == p.Of(tr)->back && Tie(*p.Of(tr), *p.Of(br)) == p.Of(tr)->tie);
        CHECK(p.Of(br)->tie[0].z < 157 && p.Of(br)->back[0].z > 157);
        const uint32_t l0 = Tie(p, HIGHLINE, src, t1), l1 = Tie(p, HIGHLINE, t1, t2); Tie(p, HIGHLINE, t2, f); Tie(p, HIGHLINE, f, sw); Tie(p, HIGHLINE, sw, bus); Tie(p, HIGHLINE, bus, br); Tie(p, HIGHLINE, br, tr);
        const uint32_t down = Tie(p, LINE, tr, a); Tie(p, LINE, a, b); Tie(p, CABLE, pot, h);
        CHECK(Quiet(Wrong(p)) && Net(p).Has(h) && Lacks(p, tr).empty());
        CHECK(Needs(p, HIGHLINE, p.runs.data()).empty() && !strcmp(Needs(p, HIGHLINE, &p.runs[1])[0].item, "lp_hv_reel") && Near(Needs(p, HIGHLINE, &p.runs[1])[0].amount, .1107, .0003) && Needs(p, LINE, &p.runs[7]).empty());
        const Hung hangs = Look(*p.Of(t1), *p.Of(t2), 0, Flat); CHECK(Near(hangs.low, 19.16 - hangs.sag, .02) && hangs.low > HIGH_LOW);
        Plan q = p; q.runs.erase(q.runs.begin()); { const auto x = Wrong(q); CHECK(Says(x, l1, "") || Says(x, down, "") || x.size()); CHECK(Says(x, src, "No line goes from this supply") && !Net(q).Has(h) && Lacks(q, h) == "No off-map power source feeds the substation transformer"); }
        q = p; q.runs.erase(q.runs.begin() + 6); { const auto x = Wrong(q); CHECK(Says(x, tr, "No high-voltage line goes to this transformer") && Says(x, br, "Only one of its two sides") && Lacks(q, h) == "The substation transformer has no wire on its high side"); }
        q = p; q.runs.erase(q.runs.begin() + 7); { const auto x = Wrong(q); CHECK(Says(x, tr, "No line goes from this transformer to the street") && Lacks(q, tr).empty() && !Net(q).Has(h)); }
        q = p; q.things[1].yaw = .5; Stand(sizes, &q.things[1]); CHECK(Says(Wrong(q), t1, "Turn this tower 29 degrees to the right"));
        q = p; q.things[0].at.z = -60; Stand(sizes, &q.things[0]); CHECK(Says(Wrong(q), l0, "Span too long"));
        CHECK(Says(Wrong(p, [](double, double z) { return z > 40 && z < 70 ? 9. : 0.; }), l1, "Keep it 7.0 m up"));
    }
    {   // what it takes, by the ids our shop sells
        Plan p;
        const uint32_t s = Put(p, SUPPLY, 0, -15), a = Put(p, POLE, 0, 0), b = Put(p, POLE, 0, 50);
        Tie(p, LINE, s, a); Tie(p, LINE, a, b);
        CHECK(Needs(p, LINE, &p.runs[0]).empty() && Near(Needs(p, LINE, &p.runs[1])[0].amount, .0503, .0001) && Near(Needs(p, POLE, nullptr)[1].amount * 24, 3) && Needs(p, CABLE, nullptr)[0].amount == .5);
        base::Data shop, list;
        Check("the prices can be read", base::ReadFile("mod/lines_power.prices.toml", &text) && base::Parse(text, &shop, &why) && base::ReadFile("mod/lines_power.planner.toml", &text) && base::Parse(text, &list, &why));
        const base::Table *items = list.One("items"), *goods = shop.One("goods"), *names = shop.One("names");
        size_t told = 0;
        for (int k = 0; k < KINDS && items && goods && names; k++) for (const Need& n : Needs(p, (Kind)k, &p.runs[1])) {
            const base::Value* v = items->Find(n.item);
            const base::Array* i = v ? std::get_if<base::Array>(&v->v) : nullptr;
            const bool two = i && i->size() == 2 && std::get_if<std::string>(&(*i)[0].v) && std::get_if<double>(&(*i)[1].v);
            Check((std::string(n.item) + " costs in Planner what it costs in the shop").c_str(), two && std::get<double>((*i)[1].v) == goods->Number(n.item, -1) && std::get<std::string>((*i)[0].v) == names->Text(n.item));
            told++;
        }
        CHECK(items && told == items->keys.size());
    }
    {   // the hookups of buildings that are planned. A service cable goes to the pipe of one on a wall, a power line to the factory's own
        const Sizes s = Measure(Figure);
        Plan p;
        const auto put = [&](Kind k, V at, double yaw, double mast = 0) { Thing t; t.id = (uint32_t)p.things.size() + 1; t.kind = k; t.at = t.drawn = at; t.yaw = yaw; t.mast = mast; Stand(s, &t); p.things.push_back(t); return t.id; };
        const auto tie = [&](Kind k, uint32_t a, uint32_t b) { p.runs.push_back({ 100 + (uint32_t)p.runs.size(), k, PLANNED, a, b, 0 }); };
        const auto flat = [](double, double) { return 0.; };
        const uint32_t supply = put(SUPPLY, { -20, 0, 0 }, 0), one = put(POLE, { 0, 0, 0 }, PI / 2), pot = put(TRANSFORMER, Out(*p.Of(one), s.hung), PI / 2);
        const uint32_t house = put(HOOKUP_HOUSE, { 0, 1.2, 15 }, PI, 3), plant = put(PLANT, { 24, 0, 0 }, -PI / 2), away = put(PLANT, { 40, 0, 0 }, -PI / 2);
        CHECK(Near(p.Of(house)->tie[0].y, 4.2) && p.Of(house)->tie[0].z < 15 && Near(p.Of(plant)->tie[1].y, 7.65) && Near(p.Of(plant)->tie[1].x, 22.5));
        CHECK(May(p, CABLE, p.Of(pot), *p.Of(house)).empty() && May(p, CABLE, p.Of(house), *p.Of(pot)).empty() && May(p, LINE, p.Of(one), *p.Of(plant)).empty() && May(p, LINE, p.Of(plant), *p.Of(one)).empty());
        CHECK(May(p, LINE, p.Of(one), *p.Of(away)).find("The factory's wires reach 25 m. Put a pole nearer to it") != std::string::npos && May(p, LINE, p.Of(plant), *p.Of(away)).find("from a pole") != std::string::npos && Needs(p, PLANT, nullptr).size() == 3);
        p.things.pop_back();
        CHECK(!May(p, CABLE, p.Of(pot), *p.Of(plant)).empty() && !May(p, LINE, p.Of(one), *p.Of(house)).empty() && !May(p, HIGHLINE, nullptr, *p.Of(plant)).empty());
        const auto warned = [&](uint32_t id) { for (const Warning& w : Check(p, flat)) if (w.id == id) return true; return false; };
        CHECK(warned(house) && warned(plant) && !Net(p).Why(Meter(*p.Of(house))).empty() && !Net(p).Why(Meter(*p.Of(plant))).empty());
        tie(LINE, supply, one); tie(CABLE, pot, house); CHECK(Net(p).Why(Meter(*p.Of(house))).empty() && !Net(p).Why(Meter(*p.Of(plant))).empty() && !May(p, CABLE, p.Of(pot), *p.Of(house)).empty());
        tie(LINE, one, plant); CHECK(Net(p).Why(Meter(*p.Of(plant))).empty() && Strands(*p.Of(one), *p.Of(plant)) == 3 && Check(p, flat).empty()); for (const Warning& w : Check(p, flat)) printf("  %s\n", w.text.c_str());
        p.runs.erase(p.runs.begin()); CHECK(!Net(p).Why(Meter(*p.Of(plant))).empty());
        for (const hookups::Hookup& h : hookups::All()) { PlanFace f[256]; const int n = looks::Faces(hookups::Look(h, hookups::MAST), f, 256); CHECK(n > 20 && n < 256 && hookups::Of(h.type) == &h && hookups::Of(h.kind) == &h && strlen(h.type) < 48 && strlen(h.box) < 64); }
    }
    {   // marks
        const Mark m = Read(Write({ 12, -3.25, 100.5, true, false }));
        CHECK(m.tag == 12 && Near(m.x, -3.25) && Near(m.z, 100.5) && m.found && !m.trailer && Read("").tag == 0 && Read("rubbish").tag == 0 && Write({}).empty() && Read(Write({ 3, 1, 1, false, true })).trailer);
    }
    {   // a plan is built, bit by bit
        Board b;
        const uint32_t p1 = b.Plan(POLE, 0, 0), p2 = b.Plan(POLE, 0, 50), l = b.Line(LINE, p1, p2), t = b.Plan(TRANSFORMER, 0, 50.5), h = b.Plan(HOUSE, 25, 50), c = b.Line(CABLE, t, h);
        std::vector<Real> map; std::vector<Strung> up;
        CHECK(b.Follow(map, up) == 0 && b.changes == 0);           // nothing there: nothing changes
        map.push_back({ 7, POLE, { .8, 0, .9 }, 0, false }); b.Follow(map, up);
        CHECK(b.Is(p1) == BUILT && b.Is(p2) == PLANNED && b.all.size() == 6 && b.Follow(map, up) == 0);
        map.push_back({ 8, POLE, { 0, 0, 51 }, 0, false }); up.push_back({ LINE, 8, 7 }); b.Follow(map, up);
        CHECK(b.Is(p2) == BUILT && b.Is(l) == BUILT);
        map.push_back({ 9, TRANSFORMER, { 0, 7, 51.5 }, 0, false }); map.push_back({ 10, HOUSE, { 23, 0, 52 }, 0, false }); up.push_back({ CABLE, 9, 10 }); b.Follow(map, up);
        CHECK(b.Is(t) == BUILT && b.Is(h) == BUILT && b.Is(c) == BUILT && b.all.size() == 6);
        const int had = b.changes; map[0].at.x += .05; b.Follow(map, up); CHECK(b.changes == had);      // it only stirs
        // the cable is taken off and put on again; the pole with the transformer is knocked over
        up.pop_back(); b.Follow(map, up); CHECK(b.Is(c) == DAMAGED); up.push_back({ CABLE, 10, 9 }); b.Follow(map, up); CHECK(b.Is(c) == BUILT);
        const std::vector<Real> whole = map; const std::vector<Strung> strung = up;
        map.erase(map.begin() + 1, map.begin() + 3); up.clear(); b.Follow(map, up);
        CHECK(b.Is(p1) == BUILT && b.Is(p2) == DAMAGED && b.Is(l) == DAMAGED && b.Is(t) == DAMAGED && b.Is(c) == DAMAGED && b.Is(h) == BUILT && b.all.size() == 6);
        map.push_back({ 21, POLE, { 1, 0, 50 }, 0, false }); b.Follow(map, up); CHECK(b.Is(p2) == BUILT && b.Is(l) == DAMAGED);      // a new one goes in its place
        map = whole; up = strung; b.Follow(map, up); CHECK(b.Count(POLE, BUILT) == 2 && b.Is(l) == BUILT && b.Is(c) == BUILT);
        // the game went back to a save from before: Planner has all of it as planned again, the marks are still on it
        for (Piece& p : b.all) p.state = PLANNED; b.Follow({}, {}); CHECK(b.Count(POLE, PLANNED) == 2 && b.all.size() == 6 && b.all[0].note.empty());
        // somebody else's word that it is built is left alone
        b.Of(p1)->state = BUILT; b.Follow({}, {}); CHECK(b.Is(p1) == BUILT);
        // two real poles near one planned: the nearer
        Board two; const uint32_t only = two.Plan(POLE, 0, 0); two.Follow({ { 1, POLE, { 1.5, 0, 0 }, 0, false }, { 2, POLE, { 0, 0, .5 }, 0, false } }, {}, false); CHECK(two.Is(only) == BUILT && Read(two.Of(only)->note).tag == 2 && two.all.size() == 1);
    }
    {   // what stands there and was not planned
        Board b;
        std::vector<Real> map{ { 1, SUPPLY, { 0, 0, -15 }, 0, false }, { 2, POLE, { 0, 0, 0 }, 0, false }, { 3, GENERATOR, { 90, 0, 0 }, 0, true } }; std::vector<Strung> up{ { LINE, 1, 2 } };
        b.Follow(map, up, false); CHECK(b.all.empty());            // only when it is wanted
        b.Follow(map, up); CHECK(b.Count(SUPPLY, BUILT) == 1 && b.Count(POLE, BUILT) == 1 && b.Count(LINE, BUILT) == 1 && b.all.size() == 3);      // a trailer may drive off: it is not put on
        const int had = b.changes; b.Follow(map, up); b.Follow(map, up, false); CHECK(b.changes == had);
        uint32_t pole = 0; for (const Piece& p : b.all) if (p.kind == POLE) pole = p.id;
        const uint32_t next = b.Plan(POLE, 0, 50), line = b.Line(LINE, pole, next);
        // the player pushed it aside on the plan: it goes back, and its lines with it
        b.Of(pole)->at.x = 9; b.Follow(map, up); CHECK(!b.Of(pole) && b.Is(line) == PLANNED && b.Count(LINE, BUILT) == 1 && b.Count(POLE, BUILT) == 1);
        for (const Piece& p : b.all) if (p.kind == POLE && p.state == BUILT) { pole = p.id; CHECK(Near(p.at.x, 0)); }
        // a copy of it is only a plan
        Piece copy = *b.Of(pole); copy.state = PLANNED; copy.at.x = 40; const uint32_t other = b.Add(copy); b.Follow(map, up); CHECK(b.Is(other) == PLANNED && b.Of(other)->note.empty() && b.Is(pole) == BUILT);
        // it falls. A planned line hangs on it, so it stays on the plan, to be put right
        map.erase(map.begin() + 1); up.clear(); b.Follow(map, up); CHECK(b.Is(pole) == DAMAGED && b.Is(line) == PLANNED && b.Count(LINE, BUILT) == 0 && b.Count(SUPPLY, BUILT) == 1);
        map.clear(); b.Follow(map, up); CHECK(b.Count(SUPPLY, BUILT) == 0 && b.Count(SUPPLY, DAMAGED) == 0);      // the supply was carried off: nothing hung on it
        // undo brought a second one of the same thing back
        Board u; map = { { 5, POLE, { 0, 0, 0 }, 0, false } }; u.Follow(map, {}); u.Add(u.all[0]); u.Follow(map, {}); CHECK(u.all.size() == 1 && u.all[0].id == 1);
        // an older save: number 5 is another pole now
        map = { { 5, POLE, { 200, 0, 0 }, 0, false } }; u.Follow(map, {}); CHECK(u.all.size() == 1 && Near(u.all[0].at.x, 200));
        // a trailer stands for a planned generator, and drives off again
        Board g; const uint32_t gen = g.Plan(GENERATOR, 0, 0), h = g.Plan(HOUSE, 20, 0), k = g.Line(CABLE, gen, h);
        g.Follow({ { 3, GENERATOR, { 1, 0, 0 }, 0, true }, { 4, HOUSE, { 20, 0, 0 }, 0, false } }, { { CABLE, 3, 4 } }); CHECK(g.Is(gen) == BUILT && g.Is(k) == BUILT);
        g.Follow({ { 4, HOUSE, { 20, 0, 0 }, 0, false } }, {}); CHECK(g.Is(gen) == PLANNED && g.Is(k) == PLANNED && g.Is(h) == BUILT);
    }
    // the real figures, when they are made
    if (base::ReadFile("build/lines_power/lines_power_models/figures.toml", &text)) {
        base::Figures real;
        CHECK(base::ReadFigures(text, &real, &why));
        figures = real; const Sizes s = Measure(Figure);
        CHECK(s.whole && Near(s.pin[0].x, sizes.pin[0].x) && Near(s.pin[1].y, sizes.pin[1].y) && Near(s.hung.y, sizes.hung.y) && Near(s.mast[1].y, sizes.mast[1].y));
        CHECK(real.Number("plan", "deep", 0) == pole::RIGHT_DEPTH && real.Number("plan", "color", 0) == COLOR);
    }
    return Done();
}
