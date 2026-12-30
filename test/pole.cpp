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
    {   // into a hole of 1.8 m, filled in bit by bit
        hole = 1.8;
        Pole p;
        for (int i = 0; i < 300; i++) CHECK(!p.Tick(Upright(0, 8.2, 0), At(Upright(0, 8.2, 0), g)));
        CHECK(Is(At(Upright(0, 8.2, 0), g)) == OPEN && Says(At(Upright(0, 8.2, 0), g), false) == "Fill in round it: 1.8 m to go");
        hole = .6; CHECK(Is(At(Upright(0, 8.2, 0), g)) == OPEN);
        hole = .2; CHECK(Is(At(Upright(0, 8.2, 0), g)) == READY);
        CHECK(Is(At(Upright(0, 8.2, 0, 5), g)) == LEANS);
        Lie moves = Upright(0, 8.2, 0); moves.speed = .4;
        for (int i = 0; i < 300; i++) CHECK(!p.Tick(moves, At(moves, g)));
        int at = 0;
        for (int i = 1; i < 300 && !at; i++) if (p.Tick(Upright(0, 8.2, 0), At(Upright(0, 8.2, 0), g))) at = i;
        CHECK(p.firm && at == STILL);
        // a passing bump does nothing, a truck at speed does
        CHECK(!p.Hit(2) && p.firm && p.Hit(6) && !p.firm && !p.Hit(6));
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
        CHECK(!p.Tick(Upright(0, 8.2, 0), At(Upright(0, 8.2, 0), g)) && p.firm);
        hole = 1.2;
        CHECK(p.Tick(Upright(0, 8.2, 0), At(Upright(0, 8.2, 0), g)) && !p.firm);
    }
    {   // beyond the edge of the map: nothing there, and nothing breaks
        const Ground none = [](double, double) { return (double)NAN; };
        Pole p; p.firm = true;
        CHECK(!At(Upright(0, 8, 0), none).in && !p.Tick(Upright(0, 8, 0), At(Upright(0, 8, 0), none)) && p.firm);
    }
    return Done();
}
