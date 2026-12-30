#include "steady.h"
#include <algorithm>
#include <cmath>

namespace steady {
constexpr double SPRING = 700, DAMP = 1300, BRISK = 2.5;                // N/m, N for each m/s, and 1/s: how soon it is turned right, when it is light
static double Dot(const double a[3], const double b[3]) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
static void World(const Load& l, const double spot[3], double out[3]) { for (int k = 0; k < 3; k++) out[k] = l.at[k] + spot[0] * l.axis[0][k] + spot[1] * l.axis[1][k] + spot[2] * l.axis[2][k]; }
static double Heading(const Load& l, int by) { return std::atan2(l.axis[by][0], l.axis[by][2]); }
static double Round(double a) { return std::remainder(a, 6.283185307179586); }

double Nearest(const Load& l, const double from[3], double spot[3]) {
    const double d[3] = { from[0] - l.at[0], from[1] - l.at[1], from[2] - l.at[2] };
    double w[3];
    for (int k = 0; k < 3; k++) spot[k] = std::clamp(Dot(d, l.axis[k]), -l.half[k], l.half[k]);
    World(l, spot, w);
    return std::hypot(w[0] - from[0], w[1] - from[1], w[2] - from[2]);
}
Hold Take(const Load& l, const double from[3], double yaw, double line) {
    Hold h;
    if (Nearest(l, from, h.spot) > line) return h;
    double w[3];
    World(l, h.spot, w);
    const double x = w[0] - from[0], z = w[2] - from[2], s = std::sin(yaw), c = std::cos(yaw);
    h.reach[0] = x * c - z * s; h.reach[1] = w[1] - from[1]; h.reach[2] = x * s + z * c;
    for (int k = 1; k < 3; k++) if (std::fabs(l.axis[k][1]) < std::fabs(l.axis[h.by][1])) h.by = k;      // the axis that lies flattest tells how it is turned
    h.turned = Round(Heading(l, h.by) - yaw);
    h.on = true;
    return h;
}
bool Between(const Load& l, const double from[3], const double to[3]) {
    for (int i = 1; i < 60; i++) {
        double p[3] = {};
        for (int k = 0; k < 3; k++) for (int n = 0; n < 3; n++) p[k] += (from[n] + (to[n] - from[n]) * i / 60 - l.at[n]) * l.axis[k][n];
        if (std::fabs(p[0]) < l.half[0] * .85 && std::fabs(p[1]) < l.half[1] * .85 && std::fabs(p[2]) < l.half[2] * .85) return true;
    }
    return false;
}
bool Pull(Hold* h, const Load& l, const double from[3], double yaw, Push* p) {
    if (!h->on) return false;
    *p = {};
    World(l, h->spot, p->spot);
    const double s = std::sin(yaw), c = std::cos(yaw);
    const double off[3] = { from[0] + h->reach[0] * c + h->reach[2] * s - p->spot[0], from[1] + h->reach[1] - p->spot[1], from[2] - h->reach[0] * s + h->reach[2] * c - p->spot[2] };
    if (std::hypot(off[0], off[2]) > LOST || std::fabs(off[1]) > LOST) { h->on = false; return false; }
    const bool far_ = std::hypot(p->spot[0] - l.mass[0], p->spot[2] - l.mass[2]) > LONG;
    if (!far_) for (int k = 0; k < 3; k++) p->spot[k] = l.mass[k];      // pulled at its rim it would turn back against the hands that turn it
    const double r[3] = { p->spot[0] - l.mass[0], p->spot[1] - l.mass[1], p->spot[2] - l.mass[2] };
    const double v[3] = { l.speed[0] + l.spin[1] * r[2] - l.spin[2] * r[1], 0, l.speed[2] + l.spin[0] * r[1] - l.spin[1] * r[0] };
    const double pull = std::min(SPRING, .6 * PULL / std::max(.01, std::hypot(off[0], off[2])));      // some is left to stop it swinging
    for (int k = 0; k < 3; k += 2) p->force[k] = pull * off[k] - DAMP * v[k];
    if (const double f = std::hypot(p->force[0], p->force[2]); f > PULL) { p->force[0] *= PULL / f; p->force[2] *= PULL / f; }
    if (far_) return true;
    double heavy = 0;                                              // how hard it is to turn about the upright
    for (int k = 0; k < 3; k++) heavy += l.kg / 3 * l.half[k] * l.half[k] * (1 - l.axis[k][1] * l.axis[k][1]);
    if (std::fabs(l.axis[h->by][1]) > .95) return true;            // it tipped over: which way it is turned means nothing then
    constexpr double FIRM = 4;                                     // a thin one is light to turn, but it scrapes along the wall of its hole and its chain twists it back
    double arm = 0;                                                // a long one is turned from further out, wherever one took it: by its middle nobody moves a bundle of poles
    for (int k = 0; k < 3; k++) arm = std::max(arm, l.half[k] * std::sqrt(std::max(0., 1 - l.axis[k][1] * l.axis[k][1])));
    const double most = std::max(TURN, arm > 2 ? .6 * arm * PULL : 0);
    p->turn = std::clamp(FIRM * heavy * BRISK * (BRISK * Round(h->turned + yaw - Heading(l, h->by)) - 2 * l.spin[1]), -most, most);
    return true;
}
bool Guide(const Load& l, const double to[3], double along, Push* p) {
    Hold h;
    h.on = true;
    for (int k = 0; k < 3; k++) h.spot[k] = 0;
    double w[3];
    World(l, h.spot, w);
    const double from[3] = { to[0], w[1], to[2] };
    if (std::fabs(Round(along - Heading(l, 0))) > 1.5707963) along += 3.141592653589793;
    return Pull(&h, l, from, along, p);
}
bool Plumb(const Load& l, Push p[2]) {
    constexpr double FAR = 4, STIFF = 60000, STILL = 26000, MOST = 300, TOO_FAR = .25;      // m from its weight, up and down; Nm per 1 and per 1/s; N at each; sine of its lean
    const double *a = l.axis[2], lean = std::hypot(a[0], a[2]);
    if (a[1] <= 0 || lean > TOO_FAR || l.half[2] < FAR) return false;
    const double runs[2] = { l.spin[1] * a[2] - l.spin[2] * a[1], l.spin[0] * a[1] - l.spin[1] * a[0] };      // how its upper end moves
    double f[2] = { -(STIFF * a[0] + STILL * runs[0]) / (2 * FAR), -(STIFF * a[2] + STILL * runs[1]) / (2 * FAR) };
    if (const double n = std::hypot(f[0], f[1]); n > MOST) { f[0] *= MOST / n; f[1] *= MOST / n; }
    for (int e = 0; e < 2; e++) {
        p[e] = {};
        const double way = e ? -1 : 1;
        p[e].force[0] = way * f[0]; p[e].force[2] = way * f[1];
        for (int k = 0; k < 3; k++) p[e].spot[k] = l.mass[k] + way * FAR * a[k];
    }
    return true;
}
Cradle Over(const double off[3], double along) {
    const double x = std::fabs(off[0]), y = off[1], z = std::fabs(off[2]), line = std::fabs(along);
    if (x < .35 && std::fabs(y) < .25 && z < .5 && line > .97) return LIES;
    if (x < 1.3 && y > -.3 && y < 1.8 && z < 2.2) return line > .7 ? ONTO : ACROSS;      // 45 degrees either way
    return x < 1.9 && y > -.6 && y < 2.4 && z < 3 ? BESIDE : CLEAR;
}
}
