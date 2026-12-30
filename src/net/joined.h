// Whether a line runs from one place to another, straight or over other poles. No game calls: test/joined.cpp tries it.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace joined {
struct Post { uint32_t id; double x, z; };                         // a pole or a supply that is fit to carry a line
struct Link { uint32_t a, b; };                                    // wires that hang between two of them
constexpr double NEAR_BY = 5;                                      // m: a new pole counts for the old one when it stands this close

inline bool By(const Post& p, double x, double z) { return std::hypot(p.x - x, p.z - z) <= NEAR_BY; }
inline bool Stands(const std::vector<Post>& posts, double x, double z) { return std::any_of(posts.begin(), posts.end(), [&](const Post& p) { return By(p, x, z); }); }
inline bool Runs(const std::vector<Post>& posts, const std::vector<Link>& links, double x, double z, double x2, double z2) {
    std::vector<uint32_t> been;
    for (const Post& p : posts) if (By(p, x, z)) been.push_back(p.id);
    const auto has = [](const std::vector<uint32_t>& v, uint32_t id) { return std::find(v.begin(), v.end(), id) != v.end(); };
    const auto fit = [&](uint32_t id) { return std::any_of(posts.begin(), posts.end(), [&](const Post& p) { return p.id == id; }); };
    for (size_t i = 0; i < been.size(); i++) {
        for (const Post& p : posts) if (p.id == been[i] && By(p, x2, z2)) return true;
        for (const Link& l : links) for (const auto& [from, to] : { std::pair{ l.a, l.b }, std::pair{ l.b, l.a } }) if (from == been[i] && fit(to) && !has(been, to)) been.push_back(to);
    }
    return false;
}
}
