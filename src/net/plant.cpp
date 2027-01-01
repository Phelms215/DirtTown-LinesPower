#include "plant.h"
#include <algorithm>
#include <cmath>
#include <set>

namespace plant {
constexpr double PI = 3.14159265358979;
static V Middle(const Stood& s) { return { s.at.x - std::sin(s.yaw) * PIECES[s.part].z, s.at.y, s.at.z - std::cos(s.yaw) * PIECES[s.part].z }; }
V Place(const Set& s, Part p) { return { s.at.x + std::sin(s.yaw) * PIECES[p].z, s.at.y, s.at.z + std::cos(s.yaw) * PIECES[p].z }; }
std::vector<Set> Together(const std::vector<Stood>& all) {
    std::vector<Set> v;
    std::set<uint32_t> used;
    for (int first = 0; first < PARTS; first++) for (const Stood& s : all) {      // around each switchgear, then around whatever is left
        if (s.part != first || used.count(s.id)) continue;
        Set t;
        t.at = Middle(s); t.yaw = s.yaw; t.id[first] = s.id;
        used.insert(s.id);
        for (int p = first + 1; p < PARTS; p++) {
            const Stood* best = nullptr;
            double within = WITHIN;
            for (const Stood& o : all) if (o.part == p && !used.count(o.id) && std::fabs(std::remainder(o.yaw - s.yaw, 2 * PI)) < TURNED && std::fabs(o.at.y - s.at.y) < 1.2)
                if (const double d = rope::Flat(Middle(o), t.at); d < within) { within = d; best = &o; }
            if (best) { t.id[p] = best->id; used.insert(best->id); }
        }
        v.push_back(t);
    }
    return v;
}
std::string Missing(const Set& s) {
    static const char* const WHAT[] = { "switchgear", "transformer", "line frame" };
    std::string w;
    int n = 0;
    for (int p = 0; p < PARTS; p++) if (!s.id[p]) { w += (n++ ? " and its " : "") + std::string(WHAT[p]); }
    return n ? "Its " + w + (n > 1 ? " are" : " is") + " not at its place yet" : "";
}
}
