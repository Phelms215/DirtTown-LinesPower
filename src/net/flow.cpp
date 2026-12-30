#include "flow.h"
#include <set>
namespace net {
static void Join(std::vector<std::pair<int, double>>& to, int other, double g) {
    for (auto& [n, had] : to) if (n == other) { had += g; return; }
    to.push_back({ other, g });
}
void Flow::Link(int a, int b, double g) { if (a != b) { Join(beside[(size_t)a], b, g); Join(beside[(size_t)b], a, g); } }
std::vector<int> Flow::Reach(const std::vector<int>& from) const {
    std::vector<char> seen(beside.size()); std::vector<int> all;
    for (int n : from) if (!seen[(size_t)n]) { seen[(size_t)n] = 1; all.push_back(n); }
    for (size_t i = 0; i < all.size(); i++) for (const auto& [m, g] : beside[(size_t)all[i]]) if (!seen[(size_t)m]) { seen[(size_t)m] = 1; all.push_back(m); }
    return all;
}
// Takes the places out one by one, those with the fewest neighbours first, then puts them back in turn: a net without
// rings stays quick that way.
std::vector<double> Flow::Solve(const std::vector<int>& places) {
    struct Out { int n; double sum; std::vector<std::pair<int, double>> list; };
    std::vector<Out> out; out.reserve(places.size());
    std::set<std::pair<size_t, int>> left;
    for (int n : places) left.insert({ beside[(size_t)n].size(), n });
    while (!left.empty()) {
        const int n = left.begin()->second; left.erase(left.begin());
        auto list = std::move(beside[(size_t)n]); beside[(size_t)n].clear();
        double sum = own[(size_t)n];
        for (const auto& [m, g] : list) { sum += g; left.erase({ beside[(size_t)m].size(), m }); }
        for (const auto& [m, g] : list) std::erase_if(beside[(size_t)m], [n](const auto& x) { return x.first == n; });
        for (size_t a = 0; a < list.size() && sum > 0; a++) {
            const auto [m, g] = list[a];
            const double share = g / sum;
            own[(size_t)m] += share * own[(size_t)n]; push[(size_t)m] += share * push[(size_t)n];
            for (size_t b = a + 1; b < list.size(); b++) Link(m, list[b].first, share * list[b].second);
        }
        for (const auto& [m, g] : list) left.insert({ beside[(size_t)m].size(), m });
        out.push_back({ n, sum, std::move(list) });
    }
    std::vector<double> level(beside.size());
    for (size_t k = out.size(); k-- > 0;) {
        double s = push[(size_t)out[k].n];
        for (const auto& [m, g] : out[k].list) s += g * level[(size_t)m];
        level[(size_t)out[k].n] = out[k].sum > 0 ? s / out[k].sum : 0;
    }
    return level;
}
}
