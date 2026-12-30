#include "../src/line/pull.h"
#include "check.h"
#include <algorithm>
#include <cmath>
#include <cstring>
using namespace pull;
#define CHECK(x) Check(#x, x)

constexpr double DT = 1 / 60.;
static V Roller(double x, double z) { return { x, 11.8, z }; }
static World Line_(int n, double apart, double z = 0, uint32_t from = 1) {
    World w;
    for (int i = 0; i < n; i++) w.poles.push_back({ from + (uint32_t)i, Roller(i * apart, z), true });
    w.reels.push_back({ from + 90, { -12, 1.4, z }, 1000 });
    w.winches.push_back({ from + 80, { (n - 1) * apart + 15, 6, z }, 0, true });
    return w;
}
static bool Walk(Job& j, bool heavy, V from, V to) {               // at a walk; up and down as the bucket goes
    const double d = rope::Far(from, to);
    for (double m = 0; m < d + 3; m += .05) {
        const double k = std::min(1., m / d);
        if (j.Hold(heavy, { from.x + (to.x - from.x) * k, from.y + (to.y - from.y) * k, from.z + (to.z - from.z) * k }) == SLIPPED) return false;
    }
    return true;
}
// Everything up to the winch's first pull, as one does it
static bool Lays(Job& j, World& w) {
    const V a = w.poles.front().roller, b = w.poles.back().roller;
    j.Begin(w.poles[0].id, { a.x, 1.25, a.z });
    for (double x = a.x; x < b.x + 30; x += .05) if (!j.Carry(x, a.z + 1)) return false;
    double at = 0;
    for (const Pole& p : w.poles) {
        at = p.roller.x;
        int k = 1;
        for (int i = 1; i < j.guide.Len(); i++) if (std::fabs(j.guide.n[(size_t)i].x - at) < std::fabs(j.guide.n[(size_t)k].x - at)) k = i;
        const V hand{ j.guide.n[(size_t)k].x, 1, j.guide.n[(size_t)k].z };
        if (j.Grab(false, k, hand)) return false;
        if (!Walk(j, false, hand, { p.roller.x, p.roller.y - .6, p.roller.z + .7 }) || j.Lay(p)) return false;
    }
    const V mouth = w.reels[0].mouth, start{ mouth.x + .8, 1, mouth.z };
    if (j.PullOff(w.reels[0], start)) return false;
    if (!Walk(j, true, start, { a.x, 1, a.z + 1 }) || !Walk(j, true, { a.x, 1, a.z + 1 }, { a.x, a.y - .5, a.z + .6 }) || j.Couple(w.poles[0])) return false;
    const int end = j.guide.Len() - 3;
    const V hand{ j.guide.n[(size_t)end].x, 1, j.guide.n[(size_t)end].z };
    if (j.Grab(false, end, hand)) return false;
    return !j.Hook(w.winches[0]);
}
static bool Draws(Job& j, World& w, double lever, int most = 60 * 60 * 10) {      // with the foot off the lever before each roller
    for (int i = 0; i < most && j.stage != SAG; i++) {
        double to = 99;
        if (j.stage == DRAW) for (size_t k = 1; k < j.run.Poles(); k++) if (j.run.To(k) > j.run.front) { to = j.run.To(k) - j.run.front; break; }
        w.winches[0].lever = to < 6 ? .4 : lever;
        const double was = j.paid;
        j.Tick(w, DT);
        w.reels[0].metres -= j.paid - was;
        if (j.stage == DRAW && j.run.stuck >= 0) return false;
    }
    return j.stage == SAG;
}

int main() {
    {   // one line of four poles, all the way
        World w = Line_(4, 50);
        Job j; j.id = 7;
        CHECK(Lays(j, w) && j.Rollers() == 4 && j.coupled);
        CHECK(!j.Missing(w));
        CHECK(Draws(j, w, 1));
        CHECK(std::fabs(j.paid - j.run.To(3)) < .2 && std::fabs(1000 - w.reels[0].metres - j.paid) < 1e-6);
        bool all;
        CHECK(j.Clamp(0, &all) && !all);                           // it hangs too low as it was drawn
        w.winches[0].lever = 1;
        for (int i = 0; i < 60 * 300 && j.sag > (SAG_LOW + SAG_HIGH) / 2; i++) j.Tick(w, DT);
        w.winches[0].lever = 0; for (int i = 0; i < 300; i++) j.Tick(w, DT);
        CHECK(j.says.find("right") != std::string::npos);
        for (size_t i = 0; i < 4; i++) CHECK(!j.Clamp(i, &all) && all == (i == 3));
        const auto s = j.Spans();
        CHECK(s.size() == 3 && s[0].a == 1 && s[2].b == 4 && std::fabs(s[1].metres - 50) < .3);
        w.winches[0].lever = 1; const double was = j.sag; for (int i = 0; i < 300; i++) j.Tick(w, DT);
        CHECK(j.sag == was);                                       // clamped, the winch holds
    }
    {   // a short span: a tap on the lever stays within the right sag, and it does not take all day from far too low
        World w = Line_(2, 17); Job j;
        CHECK(Lays(j, w)); CHECK(Draws(j, w, 1));
        j.sag = (SAG_LOW + SAG_HIGH) / 2;
        w.winches[0].lever = -1; for (int i = 0; i < 18; i++) j.Tick(w, DT);
        w.winches[0].lever = 0; for (int i = 0; i < 120; i++) j.Tick(w, DT);
        CHECK(j.sag > (SAG_LOW + SAG_HIGH) / 2 && j.sag < SAG_HIGH);
        j.sag = SAG_HIGH * 6; w.winches[0].lever = 1;
        int n = 0; while (j.sag > SAG_HIGH && n < 6000) { j.Tick(w, DT); n++; }
        CHECK(n < 60 * 20);
    }
    {   // the winch says what is missing, and does not draw
        World w = Line_(3, 40);
        Job j; j.id = 1;
        j.Begin(1, { 0, 1.25, 0 });
        for (double x = 0; x < 110; x += .05) j.Carry(x, 1);
        CHECK(!strcmp(j.Missing(w), "Lay the line in a roller on each pole first"));
        const V hand{ j.guide.n[60].x, 1, 1 };
        CHECK(!j.Grab(false, 60, hand) && !strcmp(j.Grab(false, 80, hand), "Somebody has it in the hands"));
        w.poles[1].ready = false;
        CHECK(j.Lay(w.poles[1]));
        j.LetGo(); CHECK(!j.Held());
    }
    {   // too fast over a roller, and set right by hand
        World w = Line_(3, 40);
        Job j; CHECK(Lays(j, w));
        w.winches[0].lever = 1;
        const char* told = nullptr;
        for (int i = 0; i < 60 * 300 && j.run.stuck < 0; i++) if (const char* t = j.Tick(w, DT)) told = t;
        CHECK(j.run.stuck == 1 && told && strstr(told, "jumped"));
        const double at = j.run.front; for (int i = 0; i < 600; i++) j.Tick(w, DT);
        CHECK(j.run.front == at && j.SetRight(0) && !j.SetRight(1) && j.run.stuck < 0);
        CHECK(Draws(j, w, .4));
    }
    {   // a truck that is not steady does not draw
        World w = Line_(3, 40);
        Job j; CHECK(Lays(j, w));
        w.winches[0].lever = 1; w.winches[0].steady = false;
        for (int i = 0; i < 600; i++) j.Tick(w, DT);
        CHECK(j.speed == 0 && j.run.front == 0);
    }
    {   // two lines at once, each with its own reel and winch, and neither knows of the other
        World a = Line_(3, 50, 0, 1), b = Line_(4, 40, 60, 201), w = a;
        w.poles.insert(w.poles.end(), b.poles.begin(), b.poles.end());
        w.reels.push_back(b.reels[0]); w.winches.push_back(b.winches[0]);
        Job j, k; CHECK(Lays(j, a) && Lays(k, b));
        w.winches[0].lever = .4; w.winches[1].lever = 0;
        for (int i = 0; i < 60 * 60; i++) { j.Tick(w, DT); k.Tick(w, DT); }
        CHECK(j.stage != LAY && j.run.Slack() + 1 > 0 && k.stage == LAY);
        w.winches[1].lever = .4;
        for (int i = 0; i < 60 * 600; i++) { j.Tick(w, DT); k.Tick(w, DT); }
        CHECK(j.stage == SAG && k.stage == SAG && std::fabs(j.paid - j.run.To(2)) < 1 && std::fabs(k.paid - k.run.To(3)) < 1);      // the winches went on, and drew the sag tight
    }
    {   // a pole goes away while the line is laid out: the line drops, all of it is there still, and it can be hung again
        World w = Line_(4, 50);
        Job j; CHECK(Lays(j, w));
        const int len = j.guide.Len();
        const Pole gone = w.poles[1];
        w.poles.erase(w.poles.begin() + 1);
        CHECK(j.Tick(w, DT) && j.Rollers() == 3 && j.guide.Len() >= len && j.coupled && !j.Tick(w, DT));
        // the first one with the wire on it
        w.poles.erase(w.poles.begin());
        CHECK(j.Tick(w, DT) && j.Rollers() == 2 && !j.coupled && j.out);
        (void)gone;
    }
    {   // one in the middle goes while it is drawn: the wire hangs from its neighbours, longer. Then one at the end: it starts again from the guide line
        World w = Line_(4, 50);
        Job j; CHECK(Lays(j, w));
        w.winches[0].lever = .4;
        for (int i = 0; i < 60 * 300 && j.run.front < 30; i++) j.Tick(w, DT);
        const double all = j.run.To(3);
        w.poles.erase(w.poles.begin() + 2);
        CHECK(j.Tick(w, DT) && j.poles.size() == 3 && std::fabs(j.run.To(2) - all) < 1 && j.stage == DRAW);
        const double back = j.Back();
        CHECK(back >= 30);
        w.poles.erase(w.poles.begin());
        CHECK(j.Tick(w, DT) && j.stage == LAY && j.Rollers() == 2 && !j.out && j.guide.Len() > 150);
        for (int i = 0; i < 60; i++) j.Tick(w, DT);
        CHECK(!strcmp(j.says.c_str(), "Couple the power wire to it at the first pole first"));
    }
    {   // the trailer is towed off while it is drawn, and comes back; the winch truck leaves
        World w = Line_(3, 40);
        Job j; CHECK(Lays(j, w));
        w.winches[0].lever = .4;
        for (int i = 0; i < 60 * 300 && j.run.front < 20; i++) j.Tick(w, DT);
        const Reel r = w.reels[0]; w.reels.clear();
        const double at = j.run.front; for (int i = 0; i < 300; i++) j.Tick(w, DT);
        CHECK(j.run.front == at && j.stage == DRAW);
        w.reels.push_back(r); for (int i = 0; i < 600; i++) j.Tick(w, DT);
        CHECK(j.run.front > at);
        w.winches.clear();
        CHECK(j.Tick(w, DT) && !j.winch && !j.Tick(w, DT));
    }
    {   // over a save, at each stage
        World w = Line_(3, 40);
        Job j; j.id = 9; CHECK(Lays(j, w));
        Job k; CHECK(k.Load(j.Save()) && k.Rollers() == 3 && k.coupled && k.out && k.winch == j.winch && k.Save() == j.Save());
        CHECK(Draws(k, w, .4));
        Job l; CHECK(l.Load(k.Save()) && l.stage == SAG && l.Save() == k.Save());
        bool all; l.sag = .0005; CHECK(!l.Clamp(0, &all));
        Job m; CHECK(m.Load(l.Save()) && m.clamped[0] && !m.clamped[1]);
        const std::string t = l.Save();
        for (size_t cut = 0; cut + 2 < t.size(); cut += 3) { Job x; x.Load(t.substr(0, cut)); Check("a torn file breaks nothing", x.poles.size() == x.clamped.size()); }
        CHECK(!Job().Load("") && !Job().Load("job 1 5 0 0 0 0 0 0 0 0 0") && !Job().Load("nonsense"));
    }
    return Done();
}
