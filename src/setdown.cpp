#include "setdown.h"
#include "host.h"
#include <cmath>

using namespace host;
namespace setdown {
struct Quat { double x, y, z, w; };
static Quat Times(const Quat& a, const Quat& b) { return { a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x, a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z }; }
static Quat Back(const Quat& q) { return { -q.x, -q.y, -q.z, q.w }; }
static Quat Of(const double a[3][3]) {                             // a[k]: where the k-th axis of the thing points
    const double t = a[0][0] + a[1][1] + a[2][2];
    Quat q;
    if (t > 0) { const double s = 2 * std::sqrt(1 + t); q = { (a[1][2] - a[2][1]) / s, (a[2][0] - a[0][2]) / s, (a[0][1] - a[1][0]) / s, s / 4 }; }
    else if (a[0][0] > a[1][1] && a[0][0] > a[2][2]) { const double s = 2 * std::sqrt(1 + a[0][0] - a[1][1] - a[2][2]); q = { s / 4, (a[1][0] + a[0][1]) / s, (a[2][0] + a[0][2]) / s, (a[1][2] - a[2][1]) / s }; }
    else if (a[1][1] > a[2][2]) { const double s = 2 * std::sqrt(1 + a[1][1] - a[0][0] - a[2][2]); q = { (a[1][0] + a[0][1]) / s, s / 4, (a[2][1] + a[1][2]) / s, (a[2][0] - a[0][2]) / s }; }
    else { const double s = 2 * std::sqrt(1 + a[2][2] - a[0][0] - a[1][1]); q = { (a[2][0] + a[0][2]) / s, (a[2][1] + a[1][2]) / s, s / 4, (a[0][1] - a[1][0]) / s }; }
    const double l = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
    return { q.x / l, q.y / l, q.z / l, q.w / l };
}

// The physics keeps a body by its middle and a turn of its own. How those lie to the model is seen from how they are now
bool Goal(uintptr_t m, const double mass[3], float kg, float damp, const Place& at, game::Lying* from, game::Lying* to) {
    machine::Part b;
    double mid[3];
    if (!machine::Body(m, "thing", &b)) return false;
    machine::Place(b, mass, mid);
    if (!game::Lies(site, m, mid, kg, damp, from)) return false;
    double is[3][3], c[3] = {};
    for (int k = 0; k < 3; k++) { is[0][k] = b.left[k]; is[1][k] = b.up[k]; is[2][k] = b.forward[k]; }
    for (int a = 0; a < 3; a++) for (int k = 0; k < 3; k++) c[a] += (from->at[k] - b.at[k]) * is[a][k];
    const float* t = from->turned;
    const Quat q = Times(Times(Of(at.axis), Back(Of(is))), { t[0], t[1], t[2], t[3] });
    const double same = q.x * t[0] + q.y * t[1] + q.z * t[2] + q.w * t[3] < 0 ? -1 : 1;
    to->turned[0] = (float)(q.x * same); to->turned[1] = (float)(q.y * same); to->turned[2] = (float)(q.z * same); to->turned[3] = (float)(q.w * same);
    for (int k = 0; k < 3; k++) to->at[k] = at.at[k] + at.axis[0][k] * c[0] + at.axis[1][k] * c[1] + at.axis[2][k] * c[2];
    return true;
}
bool Put(uintptr_t m, const double mass[3], float kg, float damp, const Place& at) {
    game::Lying from, to;
    return Goal(m, mass, kg, damp, at, &from, &to) && game::Lay(site, m, from.at, kg, damp, to) && game::Hold(site, m, to.at, kg, damp);
}
}
