// What other mods bring: right and wrong input, clamps on a pole, a save and what comes back after it, and the news that goes out
#include "../src/net/guests.h"
#include "../src/net/news.h"
#include "check.h"
#include <cmath>
#include <limits>
using namespace guests;
static const double NONE = std::numeric_limits<double>::quiet_NaN();
static Thing House(const char* mod, const char* key) {
    Thing t;
    t.mod = mod; t.key = key; t.title = "Pump house"; t.at[0] = 100; t.at[1] = 5; t.at[2] = 50; t.size[0] = 4; t.size[1] = 3; t.size[2] = 6; t.kw = 5;
    t.ends[0][0] = 2; t.ends[0][1] = 2.8;
    return t;
}
static Thing On(const char* mod, const char* key, uint32_t pole, double up) { Thing t; t.kind = CLAMP; t.mod = mod; t.key = key; t.pole = pole; t.up = up; t.tall = .2; return t; }
static Body Pole() { return { 2, 11.9, { { 5.1, 5.3, "the pole's middle ring" }, { 8.9, 12, "the transformer and the wires", true } } }; }
static bool Is(double a, double b) { return std::fabs(a - b) < 1e-9; }
static base::Data Saved(const Book& b, std::initializer_list<uint32_t> tied = {}) {      // through the text, as in the file
    base::Data d, back;
    std::string why;
    b.Save(&d, [&](uint32_t id) { return std::find(tied.begin(), tied.end(), id) != tied.end(); });
    Check("what was saved can be read", base::Parse(base::Write(d), &back, &why));
    return back;
}

static std::vector<std::string> heard;
static news::Post* post;
static void A() {}
static void B() { heard.push_back("b really"); }

int main() {
    std::string why;
    // ---- adding, in place of, and what is wrong
    { Book b; bool fresh = false;
      const uint32_t id = b.Put(House("water", "p1"), &why, &fresh);
      Check("a building gets a number of its own", id >= FIRST && fresh && b.Of(id) && b.Of(id)->here);
      const uint32_t other = b.Put(House("oil", "p1"), &why, &fresh);
      Check("two mods may use the same key", other && other != id && b.All().size() == 2 && b.Named("oil", "p1")->id == other && b.Named("water", "p1")->id == id);
      Thing t = House("water", "p1"); t.at[0] = 200; t.title = "Moved"; b.Of(id)->told = true;
      Check("the same key again replaces it", b.Put(t, &why, &fresh) == id && !fresh && b.All().size() == 2 && b.Of(id)->at[0] == 200 && b.Of(id)->title == "Moved" && b.Of(id)->told);
      t.kind = LOW; Check("but not with something else", !b.Put(t, &why) && why.find("already") != why.npos && b.Of(id)->kind == BUILDING);
      Check("kW change", b.SetKw(id, 9, &why) && b.Of(id)->kw == 9 && b.SetKw(id, 0, &why));
      Check("not to nonsense", !b.SetKw(id, NONE, &why) && !b.SetKw(id, -1, &why) && !b.SetKw(id, INFINITY, &why) && !b.SetKw(77, 1, &why) && !b.SetKw(0, 1, &why) && b.Of(id)->kw == 0);
      Check("gone is gone", b.Remove(id) && !b.Remove(id) && !b.Of(id) && !b.Of(0) && !b.Named("water", "p1"));
      Check("its number is not used again", b.Put(House("water", "p1"), &why) > other); }
    { Book b;
      const auto no = [&](const char* what, auto change) { Thing t = House("m", "k"); change(t); why.clear(); Check(what, !b.Put(t, &why) && !why.empty() && b.All().empty()); };
      no("no mod", [](Thing& t) { t.mod.clear(); });
      no("no key", [](Thing& t) { t.key.clear(); });
      no("a key that is too long", [](Thing& t) { t.key.assign(65, 'x'); });
      no("a key over two lines", [](Thing& t) { t.key = "a\nb"; });
      no("a place that is no number", [](Thing& t) { t.at[1] = NONE; });
      no("a place without end", [](Thing& t) { t.at[2] = INFINITY; });
      no("a yaw that is no number", [](Thing& t) { t.yaw = NONE; });
      no("a cable that goes nowhere", [](Thing& t) { t.ends[0][2] = NONE; });
      no("a cable tied a kilometre off", [](Thing& t) { t.ends[0][2] = 1000; });
      no("a meter that is nowhere", [](Thing& t) { t.hand[0] = NONE; });
      no("a size below nothing", [](Thing& t) { t.size[0] = -1; });
      no("a size that is no number", [](Thing& t) { t.size[1] = NONE; });
      no("kW that are no number", [](Thing& t) { t.kw = NONE; });
      no("kW below nothing", [](Thing& t) { t.kw = -5; });
      no("amps that are no number", [](Thing& t) { t.amps = NONE; });
      no("four plugs", [](Thing& t) { t.kind = LOW; t.end_count = 4; });
      no("no plug", [](Thing& t) { t.kind = LOW; t.end_count = 0; });
      no("a line with two wires", [](Thing& t) { t.kind = LINE; t.end_count = 2; t.ends[1][0] = 1; });
      no("a line with its wires in one place", [](Thing& t) { t.kind = LINE; t.end_count = 3; });
      no("a clamp at no height", [](Thing& t) { t = On("m", "k", 3, NONE); });
      no("a clamp of no height", [](Thing& t) { t = On("m", "k", 3, 5); t.tall = 0; });
      no("a clamp on no side", [](Thing& t) { t = On("m", "k", 3, 5); t.turn = NONE; });
      Thing t = House("m", "k"); t.title = std::string(62, 'x') + "\xC3\xA9\xC3\xA9"; t.kw = 0; const uint32_t id = b.Put(t, &why);
      Check("a long title is cut between two letters", id && b.Of(id)->title == std::string(62, 'x'));
      t = House("m", "k"); t.title.clear(); t.ends[0][0] = t.ends[0][1] = 0; b.Put(t, &why);
      Check("what is left out", b.Of(id)->title == "k" && b.Of(id)->ends[0][1] == 3 && b.Of(id)->hand[1] == 1.3); }
    // ---- where it is
    { Thing t = House("m", "k"); V e = t.End(0); Check("its end, looking along z: left is +x", Is(e.x, 102) && Is(e.y, 7.8) && Is(e.z, 50));
      t.yaw = 3.14159265358979 / 2; e = t.End(5); Check("turned to +x: left is -z", Is(e.x, 100) && Is(e.z, 48)); t.end_count = 1; Check("there is no end below the first", Is(t.End(-3).z, 48)); }
    { Book b; Thing t = House("m", "k"); b.Put(t, &why);
      const std::vector<V> over{ { 90, 9, 50 }, { 110, 9, 50 } }, in{ { 90, 6, 50 }, { 110, 6, 50 } }, to{ { 120, 12, 50 }, t.End(0) }, back{ { 80, 6.5, 50 }, t.End(0) };
      Check("a cable over it, and one through it", !b.Through(over) && b.Through(in));
      Check("one to its own mast, and one through the house to it", !b.Through(to) && b.Through(back));
      b.Remove(b.All()[0].id); t.size[1] = 0; b.Put(t, &why); Check("one without a size is in nobody's way", !b.Through(in) && !b.Through({}) && !b.Through({ { 1, 2, 3 } })); }
    // ---- on a pole
    { const Spot f = Face({ 10, 0, 20 }, { 0, 1, 0 }, { 0, 0, 1 }, 7, 0, .15), l = Face({ 10, 0, 20 }, { 0, 1, 0 }, { 0, 0, 1 }, 7, 3.14159265358979 / 2, .15);
      Check("a spot on its front", Is(f.at.x, 10) && Is(f.at.y, 7) && Is(f.at.z, 20.15) && Is(f.out.z, 1)); Check("and to the left of that", Is(l.at.x, 10.15) && Is(l.at.z, 20) && Is(l.out.x, 1)); }
    { const std::vector<V> line{ { 0, 10, 0 }, { 10, 8, 0 }, { 20, 10, 0 } };
      Check("how far a wire is", Is(Apart({ 10, 5, 0 }, line), 3) && Is(Apart({ -3, 10, 4 }, line), 5) && Apart({ 0, 0, 0 }, {}) > 1e6 && Is(Apart({ 1, 1, 1 }, { { 1, 1, 3 } }), 2) && Is(Apart({ 1, 1, 1 }, { { 1, 1, 3 }, { 1, 1, 3 } }), 2)); }
    { Book b; const Body p = Pole();
      Check("there is room at 7 m", b.Room(3, 7, .2, 0, p, false).empty());
      Check("not in the ground", b.Room(3, 1, .2, 0, p, false).find("too low") != std::string::npos);
      Check("not on its ring", b.Room(3, 5.4, .2, 0, p, false).find("ring") != std::string::npos);
      Check("a metre under what is live", b.Room(3, 7.75, .2, 0, p, false).empty() && b.Room(3, 7.85, .2, 0, p, false).find("1.0 m away") != std::string::npos && !b.Room(3, 11, .2, 0, p, false).empty());
      Check("nor at no place", !b.Room(3, NONE, .2, 0, p, false).empty() && !b.Room(3, 7, NONE, 0, p, false).empty() && !b.Room(3, 7, -1, 0, p, false).empty());
      const uint32_t a = b.Put(On("data", "f1", 3, 7), &why);
      Check("the place is taken now", b.Room(3, 7.1, .2, 0, p, false).find("data") != std::string::npos && b.Room(3, 7.1, .2, a, p, false).empty() && b.Room(4, 7, .2, 0, p, false).empty() && b.Room(3, 7.3, .2, 0, p, false).empty());
      Book c; c.Open(Saved(b)); Check("after loading it keeps its place", c.All().size() == 1 && !c.All()[0].here && !c.Room(3, 7, .2, 0, p, true).empty());
      Check("not for ever", c.Room(3, 7, .2, 0, p, false).empty());
      const uint32_t d = c.Put(On("tv", "x", 3, 7.1), &why); c.Clear(*c.Of(d)); Check("who comes then has it", c.All().size() == 1 && c.Of(d) && !c.Of(a)); }
    // ---- over a save
    { Book b; Thing g = House("wind", "t1"); g.kind = LINE; g.end_count = 3; g.ends[1][0] = 1; g.ends[2][0] = -1; g.no_card = true; g.title = "A \"mill\"\\";
      const uint32_t h = b.Put(House("water", "p1"), &why), s = b.Put(g, &why), k = b.Put(On("data", "f1", 3, 7), &why), alone = b.Put(House("water", "p2"), &why);
      Book c; c.Open(Saved(b));
      Check("all of it waits", c.All().size() == 4 && c.Of(h) && !c.Of(h)->here && c.Of(s)->kind == LINE && c.Of(s)->end_count == 3 && c.Of(s)->no_card && c.Of(s)->title == "A \"mill\"\\" && c.Of(k)->pole == 3 && c.Of(k)->up == 7);
      Check("where it was", Is(c.Of(h)->End(0).x, b.Of(h)->End(0).x) && Is(c.Of(s)->End(2).x, b.Of(s)->End(2).x) && !c.SetKw(h, 3, &why));
      bool fresh = true; Check("its mod comes back: the same number", c.Put(House("water", "p1"), &why, &fresh) == h && !fresh && c.Of(h)->here);
      Book e; e.Open(Saved(c, { s })); Check("without its mod it is kept as long as something is tied to it", e.All().size() == 3 && e.Of(h) && e.Of(s) && e.Of(k) && !e.Of(alone));
      Book f; f.Open(Saved(e, { s })); f.Open(Saved(f, { s })); Check("however often it is saved", f.All().size() == 2 && f.Of(s));
      Check("a new one gets a new number", f.Put(House("new", "n"), &why) > s);
      Book none; none.Open({}); Check("an old save has none", none.All().empty()); }
    { base::Data d; std::string e;                                 // a file somebody has been at
      Check("it is read", base::Parse("[[guest]]\nid = 5\nkind = \"building\"\n[[guest]]\nid = 268435456\nkind = \"tree\"\n[[guest]]\nid = 268435457\nkind = \"building\"\nmod = \"m\"\nkey = \"k\"\nat = [1, 2]\n"
          "[[guest]]\nid = 268435458\nkind = \"clamp\"\nmod = \"m\"\nkey = \"c\"\npole = -4\nup = 7\ntall = 0.2\n[[guest]]\nid = 268435459\nkind = \"clamp\"\nmod = \"m\"\nkey = \"c\"\npole = 4\nup = 7\ntall = 0.2\n"
          "[[guest]]\nid = 268435460\nkind = \"clamp\"\nmod = \"m\"\nkey = \"c\"\npole = 5\nup = 7\ntall = 0.2\n[[guest]]\nid = 1e300\nkind = \"clamp\"\nmod = \"m\"\nkey = \"d\"\npole = 5\nup = 7\ntall = 0.2\n", &d, &e));
      Book b; b.Open(d); Check("and only what is right is taken", b.All().size() == 1 && b.All()[0].pole == 4); }
    // ---- news
    { news::Post p; post = &p; p.Tell("a", A); p.Tell("b", B);
      const auto yes = [](const news::News&) { return true; };
      const auto hear = [](const std::string& mod, news::Post::Fn fn, const news::News& n) { heard.push_back(mod + std::to_string(n.what) + ":" + std::to_string(n.id)); if (fn == B) fn(); };
      p.Add({ 1, 7, "a", "k" }); p.Add({ 10, 3 }); p.Deliver(yes, hear);
      Check("one's own news to one, the rest to all", heard == std::vector<std::string>{ "a1:7", "a10:3", "b10:3", "b really" });
      heard.clear(); p.Deliver(yes, hear); Check("once", heard.empty());
      p.Add({ 10, 3 }); p.Add({ 10, 4 });
      p.Deliver(yes, [](const std::string& mod, news::Post::Fn, const news::News& n) { heard.push_back(mod + std::to_string(n.id)); post->Tell("b", nullptr); post->Tell("c", A); post->Add({ 1, 9 }); });
      Check("one may go and one may come while it is told", heard == std::vector<std::string>{ "a3", "a4", "c4" });
      heard.clear(); p.Deliver(yes, hear); Check("news from in there comes the next time", heard.size() == 6 && heard[0] == "a1:9" && heard[1] == "c1:9");
      heard.clear(); p.Add({ 1, 5, "a", "k" }); p.Deliver([](const news::News&) { return false; }, hear); Check("nothing about what is gone", heard.empty());
      p.Add({ 1, 5 }); p.Drop(); p.Deliver(yes, hear); Check("nor from another map", heard.empty()); }
    { news::Post p; news::Watch w; const news::Watch::Words say{ 10, 11, 12, 20, 21 }; p.Tell("a", A);
      const auto told = [&] { heard.clear(); p.Deliver([](const news::News&) { return true; }, [](const std::string&, news::Post::Fn, const news::News& n) { heard.push_back(std::to_string(n.what) + ":" + std::to_string(n.id)); }); return heard; };
      using L = std::vector<std::string>;
      w.Look({ { 1, true }, { 2, false } }, { { 5, { true, { 1, 2 } } } }, say, &p); Check("the first look tells nothing", told().empty());
      w.Look({ { 1, true }, { 2, true }, { 3, false }, { 4, true } }, { { 5, { true, { 1, 2 } } }, { 6, { true, { 2, 4 } } }, { 7, { false, { 2, 4 } } } }, say, &p); Check("poles that stand and a wire that is up", told() == L{ "10:2", "10:4", "20:6" });
      w.Look({ { 2, false }, { 3, false }, { 4, true } }, { { 5, { false, { 1, 2 } } }, { 7, { true, { 2, 4 } } } }, say, &p); Check("one gone, one loose, two wires down and one up", told() == L{ "21:5", "21:6", "12:1", "11:2", "20:7" });
      w.Forget(); w.Look({}, {}, say, &p); Check("another map is no news", told().empty()); }
    return Done();
}
