// A tower's sections: where they belong, when they go there, and how they lie on the flatbed
#include "../src/line/tower.h"
#include "check.h"
#include <cmath>
#include <cstring>
using namespace tower;
static bool Square(const Place& p) {                               // three axes of length 1, and the third is the first two's, not its mirror
    const auto dot = [&](int a, int b) { return p.axis[a][0] * p.axis[b][0] + p.axis[a][1] * p.axis[b][1] + p.axis[a][2] * p.axis[b][2]; };
    const double x = p.axis[0][1] * p.axis[1][2] - p.axis[0][2] * p.axis[1][1], y = p.axis[0][2] * p.axis[1][0] - p.axis[0][0] * p.axis[1][2], z = p.axis[0][0] * p.axis[1][1] - p.axis[0][1] * p.axis[1][0];
    return std::fabs(dot(0, 0) - 1) + std::fabs(dot(1, 1) - 1) + std::fabs(dot(0, 1)) < 1e-9 && std::fabs(x - p.axis[2][0]) + std::fabs(y - p.axis[2][1]) + std::fabs(z - p.axis[2][2]) < 1e-9;
}
static double Far(const double a[3], const double b[3]) { return std::hypot(a[0] - b[0], a[1] - b[1], a[2] - b[2]); }
int main() {
    { const auto fits = [](double x, double y, double z, double lean) { const double off[3] = { x, y, z }; return Fits(off, std::cos(lean / 57.29578)); };
      Check("goes on", fits(1, 1.2, -.6, 5) == ONTO && fits(0, -.5, 0, 20) == ONTO && fits(0, 0, 0, 0) == ONTO);
      Check("leans too much", fits(.2, .5, 0, 40) == TILTED && fits(0, 0, 0, 90) == TILTED);
      Check("not there", fits(2, .5, 0, 0) == NEARBY && fits(0, 2.5, 0, 0) == NEARBY && fits(4, 0, 0, 0) == AWAY && fits(0, 5, 0, 0) == AWAY); }
    for (const double yaw : { 0., 1.1, -2.5, 3.1 }) {
        const double foot[3] = { 100, 20, -40 }, item[3] = { 0, 1.29, -2.4 }, head[3] = { 0, 1.29, 3.6 }, none[3] = {}, pin[3] = { 0, 2.16, 4.5 };
        double p[3];
        const Place b = Stand(BASE, item, foot, yaw), a = Stand(ARM, none, foot, yaw);
        Out(b, item, p); Check("its foot is there", Far(p, foot) < 1e-9);
        Out(b, head, p); const double top[3] = { 100, 26, -40 }; Check("its head is straight above", Far(p, top) < 1e-9);
        Out(a, pin, p); const double out[3] = { 100 + 4.5 * std::cos(yaw), 22.16, -40 - 4.5 * std::sin(yaw) }; Check("the arm goes across the line", Far(p, out) < 1e-9);
        Check("no mirror", Square(a) && Square(b));
    }
    // the figures of the real sections, as tools/towers.py makes them
    const Shape base{ { 0, 1.29, -.15 }, { { 0, .04, -3.6 }, { 0, .29, 3.6 } }, { { 0, 2.54, -2.4 }, { 0, 2.29, 3.6 } }, false, true };
    const Shape arm{ { 0, .62, .2 }, { { -.47, .62, -1.2 }, { -.47, .62, 1.2 } }, {}, true, false };
    Place bed;
    const double s = std::sin(.7), c = std::cos(.7), A[3][3] = { { c, 0, -s }, { 0, 1, 0 }, { s, 0, c } }, rear[3] = { 0, .99, -4 }, front[3] = { 0, .99, 4 };
    memcpy(bed.axis, A, sizeof A); bed.at[0] = 10; bed.at[1] = 5; bed.at[2] = -3;
    const auto local = [&](const double w[3], double l[3]) { for (int a = 0; a < 3; a++) { l[a] = 0; for (int k = 0; k < 3; k++) l[a] += (w[k] - bed.at[k]) * bed.axis[a][k]; } };
    const Place on = Lay(base, bed, rear, front);
    double p[3], l[3], over[2][3];
    bool flat = true;
    for (int e = 0; e < 2; e++) { Out(on, base.under[e], p); local(p, l); flat = flat && std::fabs(l[1] - .99) < 1e-9 && std::fabs(l[0]) < 1e-9; Out(on, base.over[e], p); local(p, over[e]); }
    Check("the base lies on the deck", flat && Square(on));
    Out(on, base.middle, p); local(p, l); Check("its weight is over the middle", std::fabs(l[2]) < 1e-9 && std::fabs(l[0]) < 1e-9);
    const Place up = Lay(arm, bed, over[0], over[1]);
    Out(up, arm.under[0], p); local(p, l); const double want = over[0][1] + (over[1][1] - over[0][1]) * (l[2] - over[0][2]) / (over[1][2] - over[0][2]);
    Check("the arm lies on the base", std::fabs(l[1] - want) < 1e-9 && Square(up));
    const double pin[3] = { 0, 2.16, 0 }; Out(up, pin, p); local(p, l); Check("on its side", std::fabs(l[0]) > 1.4 && l[1] > 3.2 && l[1] < 4.6);
    Check("knows its place", Lies(on, on, base.middle) && !Lies(up, on, base.middle));
    Check("what goes on what", !Refuses(-1, BASE) && !Refuses(BASE, ARM) && !Refuses(MIDDLE, TOP) && !Refuses(BASE, TOP) && Refuses(BASE, MIDDLE) && Refuses(MIDDLE, BASE) && Refuses(ARM, TOP) && Refuses(TOP, BASE) && !Refuses(TOP, ARM));
    Check("words", Next(1) == "Next: the middle" && Next(3) == "Next: the crossarm");
    return Done();
}
