#include "../src/line/pole.h"
#include "check.h"
#include <cmath>
using namespace pole;

#define CHECK(x) Check(#x, x)
static Lie Upright(double x, double y, double z, double lean = 0) { return { { x, y, z }, { std::sin(lean / 57.29578), std::cos(lean / 57.29578), 0 }, 0 }; }
int main() {
    double hole = 0, wide = .7, heap = 0;                          // how deep the hole still is round it
    const Ground g = [&](double x, double z) {
        const double r = std::hypot(x, z);
        if (r < wide) return 10 - hole;
        return 10 + (x > 1 && x < 3 ? heap : 0);
    };
    {   // lying and hanging
        Lie l{ { 0, 10.2, 0 }, { 1, 0, 0 }, 0 };
        CHECK(Is(At(l, g)) == LIES && Is(At(Upright(0, 11, 0), g)) == HANGS && Is(At(Upright(0, 10, 0), g)) == HANGS);
    }
    {   // into a hole of 1.8 m, filled in bit by bit. The first dirt keeps it where it is
        hole = 1.8;
        const auto now = [&](double lean = 0) { return At(Upright(0, 8.2, 0, lean), g); };
        Pole p;
        for (int i = 0; i < 300; i++) CHECK(p.Tick(Upright(0, 8.2, 0), now()) == SAME);
        CHECK(Is(now()) == OPEN && Says(now(), false) == "Fill in round it: 1.8 m to go" && now().over < .01 && !p.grip);
        CHECK(!p.Grip(now(5)) && !p.grip && p.Grip(now()) && p.grip);
        for (int i = 1; i < WAIT; i++) CHECK(p.Tick(Upright(0, 8.2, 0), now()) == SAME);
        CHECK(p.Tick(Upright(0, 8.2, 0), now()) == SLIPPED && !p.grip);      // and then none came
        hole = 1.5;                                                // a shovel or a machine did it
        CHECK(p.Tick(Upright(0, 8.2, 0, 5), now(5)) == SAME && p.Tick(Upright(0, 8.2, 0), now()) == GRIPPED);
        hole = .6; CHECK(Is(now()) == OPEN && p.Tick(Upright(0, 8.2, 0), now()) == SAME && p.grip);
        hole = .2; CHECK(Is(now()) == READY && Is(now(5)) == LEANS);
        int at = 0;
        for (int i = 1; i < 300 && !at; i++) if (p.Tick(Upright(0, 8.2, 0), now()) == FIRM) at = i;
        CHECK(p.firm && at == STILL);
        // a passing bump does nothing, a truck at speed does
        CHECK(!p.Hit(2) && p.firm && p.Hit(6) && !p.firm && !p.Hit(6));
        // the map is opened with it standing there: at once, before the ground can push it
        Pole old; CHECK(old.Tick(Upright(0, 8.2, 0), now()) == FIRM && old.firm);
        hole = 1.2; Pole half; CHECK(half.Tick(Upright(0, 8.2, 0), now()) == GRIPPED);
        hole = 1.8; CHECK(half.Tick(Upright(0, 8.2, 0), now()) == SLIPPED);      // dug out again
    }
    {   // not deep enough, whatever lies round it
        hole = .1;
        CHECK(Is(At(Upright(0, 9, 0), g)) == SHALLOW && Says(At(Upright(0, 9, 0), g), false) == "1.0 m in the ground. It needs 1.5");
    }
    {   // the heap of spoil beside it does not make it deeper
        hole = 0; heap = .8;
        CHECK(std::fabs(At(Upright(0, 8.2, 0), g).deep - 1.8) < .01);
        heap = 0;
    }
    {   // dug free it is loose again, not from a scrape
        Pole p; p.firm = true;
        wide = 5; hole = .4;
        CHECK(p.Tick(Upright(0, 8.2, 0), At(Upright(0, 8.2, 0), g)) == SAME && p.firm);
        hole = 1.2;
        CHECK(p.Tick(Upright(0, 8.2, 0), At(Upright(0, 8.2, 0), g)) == CAME_LOOSE && !p.firm);
    }
    {   // a crane draws it out, and the dirt it stands in does not hold it again on the way
        wide = .7; hole = .1;
        Lie l = Upright(0, 8.2, 0); const Look k = At(l, g);
        Pole p; p.Tick(l, k); CHECK(p.firm);
        l.drawn = 9000; for (int i = 0; i < 400; i++) CHECK(p.Tick(l, k) == SAME);
        l.drawn = 15000; int at = 0; for (int i = 1; i < 300 && !at; i++) if (p.Tick(l, k) == DRAWN_OUT) at = i;
        CHECK(at == DRAWING + 1 && !p.firm && p.Tick(l, k) == SAME && !p.grip && !p.Grip(k));
        l.drawn = 7000; CHECK(p.Tick(l, k) == SAME && !p.grip);
        l.drawn = 0; CHECK(p.Tick(l, k) == GRIPPED);
    }
    {   // its crossarm goes square to the line, whichever way round
        const double ahead[3] = { 0, 0, 1 }, back[3] = { 0, 0, -1 }, off_[3] = { .863, .047, -.503 };
        double d;
        CHECK(!Askew(ahead, {}, &d));
        CHECK(Askew(ahead, { { 0, 21 } }, &d) && std::fabs(d) < .01 && Askew(back, { { 0, 21 } }, &d) && std::fabs(d) < .01);
        CHECK(Askew(off_, { { -2, 21 }, { 2, -21 }, { -20, 57 } }, &d) && std::fabs(d - 54.8) < 1);
        CHECK(Askew(ahead, { { 20, 0 }, { 0, -30 } }, &d) && std::fabs(std::fabs(d) - 90) < .01);      // a corner of 90 degrees is a new line
        CHECK(Askew(ahead, { { 14, 14 }, { 0, -30 } }, &d) && std::fabs(d - 22.5) < .01);      // a slight one: the middle of both
    }
    {   // beyond the edge of the map: nothing there, and nothing breaks
        const Ground none = [](double, double) { return (double)NAN; };
        Pole p; p.firm = true;
        CHECK(!At(Upright(0, 8, 0), none).in && p.Tick(Upright(0, 8, 0), At(Upright(0, 8, 0), none)) == SAME && p.firm);
    }
    return Done();
}
