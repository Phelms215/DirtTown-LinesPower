#include "../src/line/steady.h"
#include "check.h"
#include <cmath>
#include <cstring>
#include <initializer_list>
using namespace steady;
// A load on a rope: its weight swings like a pendulum, and it turns freely about the upright
struct World { double x = 0, z = 0, vx = 0, vz = 0, yaw = 0, w = 0, kg, half[3], up, rope; bool stands = false; };      // stands: its long axis is upright
static Load See(const World& s) {
    Load l; l.kg = s.kg; memcpy(l.half, s.half, sizeof l.half);
    const double c = std::cos(s.yaw), n = std::sin(s.yaw);
    const double left[3] = { c, 0, -n }, ahead[3] = { n, 0, c }, up[3] = { 0, 1, 0 }, down[3] = { -n, 0, -c };
    memcpy(l.axis[0], left, 24); memcpy(l.axis[1], s.stands ? down : up, 24); memcpy(l.axis[2], s.stands ? up : ahead, 24);
    l.at[0] = l.mass[0] = s.x; l.at[1] = l.mass[1] = s.up; l.at[2] = l.mass[2] = s.z; l.speed[0] = s.vx; l.speed[2] = s.vz; l.spin[1] = s.w;
    return l;
}
static void Step(World& s, const Push& p) {
    const Load l = See(s); double heavy = 0; for (int k = 0; k < 3; k++) heavy += s.kg / 3 * s.half[k] * s.half[k] * (1 - l.axis[k][1] * l.axis[k][1]);
    const double t = (p.spot[2] - s.z) * p.force[0] - (p.spot[0] - s.x) * p.force[2] + p.turn, dt = 1 / 60.;
    s.vx += (p.force[0] / s.kg - 9.81 / s.rope * s.x) * dt; s.vz += (p.force[2] / s.kg - 9.81 / s.rope * s.z) * dt; s.w += t / heavy * dt; s.x += s.vx * dt; s.z += s.vz * dt; s.yaw += s.w * dt;
}
static double Turn(double a, double b) { return std::fabs(std::remainder(a - b, 6.283185307179586)); }
int main() {
    World reel{ .kg = 640, .half = { .62, 1, .95 }, .up = 1.4, .rope = 8 }; double spot[3];
    const double by[3] = { 0, 1.5, -1.7 }, off[3] = { 0, 1.5, -4 };
    Check("the near face", std::fabs(Nearest(See(reel), by, spot) - .75) < 1e-9 && spot[2] == -.95);
    Check("too far off", !Take(See(reel), off, 0).on && Take(See(reel), off, 0, TAG).on);
    { const Load l = See(reel); const double eye[3] = { l.at[0], l.at[1] + l.half[1] + .02, l.at[2] }, over[3] = { eye[0] + .4, eye[1] + 1, eye[2] }, beside[3] = { eye[0] + 2.5, eye[1] + .1, eye[2] }, under[3] = { eye[0] + .3, eye[1] - 2.6, eye[2] };
      Check("the chain's way is free", !Between(l, eye, over) && !Between(l, eye, beside)); Check("the load is in its way", Between(l, eye, under)); }
    // one stands still and turns a quarter: so does the reel
    { World s = reel; Hold h = Take(See(s), by, 0); Check("taken", h.on); Push p; bool kept = true; double most = 0;
      for (int i = 0; i < 900; i++) { const double yaw = std::fmin(1.4, i * .006); kept = kept && Pull(&h, See(s), by, yaw, &p); Step(s, p); most = std::fmax(most, std::hypot(p.force[0], p.force[2])); }
      Check("never let go", kept); Check("turned with the player", Turn(s.yaw, 1.4) < .1); Check("at rest", std::fabs(s.w) < .02 && std::hypot(s.vx, s.vz) < .02); Check("no stronger than one is", most <= PULL + 1e-6); }
    // one walks a quarter round it, facing it all the time
    { World s = reel; Hold h = Take(See(s), by, 0); Push p; bool kept = true;
      for (int i = 0; i < 1200; i++) { const double a = std::fmin(1.57, i * .004), me[3] = { -1.7 * std::sin(a), 1.5, -1.7 * std::cos(a) }; kept = kept && Pull(&h, See(s), me, a, &p); Step(s, p); }
      Check("round it", kept && Turn(s.yaw, 1.57) < .1); }
    // a pole that hangs level, taken by its end: two steps to the side and its end is there
    { World s{ .kg = 450, .half = { .15, .15, 6 }, .up = 1.2, .rope = 6 }; const double from[3] = { 0, 1.5, -6.6 }; Hold h = Take(See(s), from, 0); Push p; bool kept = h.on;
      for (int i = 0; i < 1500; i++) { const double me[3] = { std::fmin(1.6, i * .004), 1.5, -6.6 }; kept = kept && Pull(&h, See(s), me, 0, &p); Step(s, p); }
      Check("a pole's end comes along", kept && std::fabs(s.x - 6 * std::sin(s.yaw) - 1.6) < .15 && s.yaw < -.15); }
    // a bundle taken by its middle turns with the player too, against a chain that twists back
    { World s{ .kg = 2740, .half = { .5, .33, 5.9 }, .up = 1.6, .rope = 5 }; const double me[3] = { -1.4, 1.5, 0 }; Hold h = Take(See(s), me, 1.57); Push p; bool kept = h.on; int when = -1;
      for (int i = 0; i < 1500; i++) { kept = kept && Pull(&h, See(s), me, 1.57 + std::fmin(.8, i * .02), &p); p.turn += -250 * std::tanh(s.w * 200); Step(s, p); if (when < 0 && s.yaw > .7) when = i; }
      Check("a bundle turns in ten seconds", kept && when > 0 && when < 600); Check("and stays there", Turn(s.yaw, .8) < .12 && std::fabs(s.w) < .02); }
    // over the trailer: it is eased into line, whichever way round it hangs
    for (const double from : { .4, .4 + 3.14159 }) { World s = reel; s.yaw = from; s.x = .3; s.vz = .4; Push p; bool kept = true; double most = 0;
      for (int i = 0; i < 480; i++) { const double to[3] = { .1, 0, 0 }; kept = kept && Guide(See(s), to, 1.5708, &p); Step(s, p); most = std::fmax(most, std::hypot(p.force[0], p.force[2])); }
      Check("guided into line", kept && Turn(2 * s.yaw, 0) < .06 && std::hypot(s.x - .06, s.z) < .06 && most <= PULL + 1e-6); }
    // it swings: hands take that out of it
    { World s = reel; s.vx = .5; Hold h = Take(See(s), by, 0); Push p; bool kept = true; for (int i = 0; i < 360; i++) { kept = kept && Pull(&h, See(s), by, 0, &p); Step(s, p); } Check("stops swinging", kept && std::hypot(s.vx, s.vz) < .03);
      World t = reel; t.vx = .5; double most = 0; for (int i = 0; i < 1200; i++) { Step(t, Push{}); if (i > 900) most = std::fmax(most, std::fabs(t.vx)); } Check("alone it does not", most > .4); }
    // it goes off on the truck: nobody can hold that
    { World s = reel; Hold h = Take(See(s), by, 0); Push p; for (int i = 0; i < 300 && h.on; i++) { s.x += .03; Pull(&h, See(s), by, 0, &p); } Check("let go of", !h.on && !Pull(&h, See(s), by, 0, &p)); }
    // light and thin ones do not shiver
    { World s{ .kg = 250, .half = { .3, .6, .3 }, .up = 1, .rope = 3 }; const double me[3] = { 0, 1.5, -.9 }; Hold h = Take(See(s), me, 0); Push p; bool kept = h.on; double fast = 0; for (int i = 0; i < 900; i++) { kept = kept && Pull(&h, See(s), me, std::fmin(1., i * .01), &p); Step(s, p); if (i > 600) fast = std::fmax(fast, std::fabs(s.w)); } Check("a transformer turns and is still", kept && Turn(s.yaw, 1) < .1 && fast < .01); }
    { World s{ .kg = 450, .half = { .15, .15, 6 }, .up = 6.5, .rope = 6, .stands = true }; const double me[3] = { 0, 1.5, -.8 }; Hold h = Take(See(s), me, 0); Push p; bool kept = h.on; double fast = 0; for (int i = 0; i < 900; i++) { kept = kept && Pull(&h, See(s), me, std::fmin(1., i * .01), &p); Step(s, p); if (i > 600) fast = std::fmax(fast, std::fabs(s.w)); } Check("a hanging pole turns and is still", kept && Turn(s.yaw, 1) < .15 && fast < .02); }
    // a pole on the hook, its foot in the hole: hung by an eye at its side it leans 3.6 degrees, helped it stands
    for (const double start : { .0625, .2, -.12 }) { double lean = start, rate = 0, most = 0; bool all = true, fast = false;
      for (int i = 0; i < 900; i++) { Load l{ .axis = { { 1, 0, 0 }, { 0, -lean, std::cos(std::asin(lean)) }, { 0, std::cos(std::asin(lean)), lean } }, .half = { .15, .15, 6 }, .kg = 450 }; l.spin[0] = rate;
        Push p[2]; all = all && Plumb(l, p) && p[0].force[0] == 0 && p[0].force[2] == -p[1].force[2]; most = std::fmax(most, std::fabs(p[0].force[2]));
        rate += (8 * p[0].force[2] - 17600 * (lean - .0625)) / 5400 / 60; lean += rate / 60; if (i > 600) fast = fast || std::fabs(rate) > .003; }
      Check("stands plumb", all && std::fabs(lean) < .018 && !fast && most <= 300.001); }
    { Load l{ .axis = { { 1, 0, 0 }, { 0, -.5, .87 }, { 0, .87, .5 } }, .half = { .15, .15, 6 }, .kg = 450 }; Push p[2]; Check("leans too much for that", !Plumb(l, p)); }
    // a bundle over its trailer
    { const auto over = [](double x, double y, double z, double degrees) { const double off[3] = { x, y, z }; return Over(off, std::cos(degrees / 57.29578)); };
      Check("goes onto the trailer", over(.9, 1, -1.5, 30) == ONTO && over(-.9, .1, 1.5, 200) == ONTO && over(0, .6, 0, 0) == ONTO);
      Check("across the trailer", over(0, 1, 0, 90) == ACROSS && over(0, 0, 0, 90) == ACROSS);
      Check("lies on the trailer", over(.02, .01, 0, 180) == LIES && over(.3, 0, -.4, 5) == LIES);
      Check("beside it on the ground, or away", over(1.2, -.9, 0, 0) == CLEAR && over(3, .5, 0, 0) == CLEAR && over(0, 3, 0, 0) == CLEAR);
      int was = LIES; bool back = false; for (double y = 0; y < 3; y += .01) { const int is = over(0, y, 0, 180); back = back || is > was; was = is; } Check("lifted off, it passes each once", !back && was == CLEAR); }
    return Done();
}
