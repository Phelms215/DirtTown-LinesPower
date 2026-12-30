#include "auger.h"
#include <algorithm>
#include <cmath>

namespace auger {
using namespace base;
constexpr double WOOD = .24;                                       // m from the middle of the pole to a cell's middle: its radius and a little
static std::vector<At> Round_(Land& land, double x, double z, double from, double to) {
    std::vector<At> v;
    const At mid = land.Cell(x, z);
    const int n = (int)std::ceil(to / land.cell) + 1;
    for (int i = -n; i <= n; i++) for (int k = -n; k <= n; k++) {
        const At a{ mid.x + i, mid.z + k };
        const double d = std::hypot(land.X(a) - x, land.Z(a) - z);
        if (d >= from && d < to) v.push_back(a);
    }
    return v;
}
double Level(Land& land, double x, double z) {
    std::vector<double> h;
    for (const At a : Round_(land, x, z, 1.9, 2.5)) if (const double y = High(land, a); std::isfinite(y)) h.push_back(y);
    if (h.empty()) return NONE;
    std::nth_element(h.begin(), h.begin() + h.size() / 3, h.end());      // rather a low one: heaps do not count
    return h[h.size() / 3];
}
bool Same(const Hole& h, double x, double z) { return std::hypot(h.x - x, h.z - z) < .35; }

Bite Cut(Land& land, Hole& h, double tip, const std::vector<int>& hard, double most) {
    Bite b;
    double low = 1e9;
    for (const At a : Round_(land, h.x, h.z, 0, RADIUS)) {
        Layer in[4];
        float base_ = 0;
        if (!land.Get(land.X(a), land.Z(a), in, &base_)) continue;
        double top = base_, left = most, went = 0;
        for (const Layer& l : in) top += l.thick;
        for (int i = 3; i >= 0 && top > tip + 1e-4 && left > 1e-4; i--) {
            if (in[i].thick <= 0) continue;
            if (std::find(hard.begin(), hard.end(), in[i].material) != hard.end()) { b.hard = in[i].material; break; }
            const double cut = std::min({ (double)in[i].thick, top - tip, left });
            in[i].thick = (float)(in[i].thick - cut);
            if (in[i].thick < 1e-4f) in[i].thick = 0;
            top -= cut; left -= cut; went += cut;
            h.stuff = in[i].material;
        }
        if (went > 0) land.Set(land.X(a), land.Z(a), in);
        else if (top > tip + .02 && b.hard < 0) b.bottom = true;
        b.m3 += went * land.cell * land.cell;
        low = std::min(low, top);
    }
    h.carries += b.m3;
    return b;
}
double Throw(Land& land, Hole& h, double m3) {
    m3 = std::min(m3, h.carries);
    if (m3 <= 0 || h.stuff < 0) return 0;
    auto ring = Round_(land, h.x, h.z, RING, WIDE);
    if (ring.empty()) return 0;
    std::vector<std::pair<double, At>> low;                        // the lowest places first, and rather near than far
    for (const At a : ring) if (const double y = High(land, a); std::isfinite(y)) low.push_back({ std::max(y, h.level - .1) + std::hypot(land.X(a) - h.x, land.Z(a) - h.z) * .35, a });
    std::sort(low.begin(), low.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    const size_t n = std::min<size_t>(low.size(), 12);
    double put = 0;
    for (size_t i = 0; i < n; i++) if (Raise(land, low[i].second, m3 / (double)n / (land.cell * land.cell), h.stuff)) put += m3 / (double)n;
    h.carries -= put;
    return put;
}
double Back(Land& land, const Hole& h, double m3, const Shaft* pole) {
    const auto wood = [&](const At& a) {                           // the pole itself is there, so no dirt gets there. It would push it up and out
        if (!pole) return false;
        const double x = land.X(a) - pole->foot[0], z = land.Z(a) - pole->foot[2], ux = pole->up[0], uz = pole->up[2], up = std::max(.3, pole->up[1]);
        const double top = std::max(0., h.level - pole->foot[1]) / up, flat = ux * ux + uz * uz, along = flat > 1e-9 ? std::clamp((x * ux + z * uz) / flat, 0., top) : 0;
        return std::hypot(x - ux * along, z - uz * along) < WOOD;
    };
    std::vector<std::pair<double, At>> from, to;
    for (const At a : Round_(land, h.x, h.z, RADIUS + .15, WIDE + .6)) if (const double y = High(land, a); y > h.level + .02) from.push_back({ y, a });
    for (const At a : Round_(land, h.x, h.z, 0, RING)) if (const double y = High(land, a); y < h.level + .01 && !wood(a)) to.push_back({ y, a });
    if (from.empty() || to.empty()) return 0;
    std::sort(from.begin(), from.end(), [](const auto& a, const auto& b) { return a.first > b.first; });
    std::sort(to.begin(), to.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    const double area = land.cell * land.cell;
    double moved = 0;
    size_t k = 0;
    for (const auto& [y, a] : from) {
        if (moved >= m3 - 1e-9 || k >= to.size()) break;
        Layer in[4];
        float base_ = 0;
        if (!land.Get(land.X(a), land.Z(a), in, &base_)) continue;
        int t = 3;
        while (t > 0 && in[t].thick <= 0) t--;
        const double take = std::min({ (double)in[t].thick, y - h.level, (m3 - moved) / area, .12, h.level + .03 - to[k].first });
        if (take <= 1e-5) { k += h.level + .03 - to[k].first <= 1e-5; continue; }
        const int what = in[t].material;
        in[t].thick = (float)(in[t].thick - take);
        if (!Raise(land, to[k].second, take, what)) continue;      // first there, then away from here: nothing gets lost
        land.Set(land.X(a), land.Z(a), in);
        moved += take * area;
        k++;
    }
    return moved;
}
}
