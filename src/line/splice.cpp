#include "splice.h"
#include <algorithm>
#include <cmath>

namespace splice {
std::vector<double> Good(const std::vector<double>& sleeves, double metres) {
    std::vector<double> v;
    for (const double s : sleeves) if (std::isfinite(s) && s > 0 && s < metres) v.push_back(s);
    std::sort(v.begin(), v.end());
    if (v.size() > MOST) v.resize(MOST);
    return v;
}
std::vector<double> Turned(std::vector<double> sleeves, double metres) {
    for (double& s : sleeves) s = metres - s;
    std::reverse(sleeves.begin(), sleeves.end());
    return sleeves;
}
std::vector<double> Trim(const std::vector<double>& sleeves, double was, double now, bool at_start) {
    std::vector<double> v = sleeves;
    if (at_start) for (double& s : v) s -= was - now;
    return Good(v, now);
}
Piece Back(Piece p) {
    std::reverse(p.line.n.begin(), p.line.n.end());
    for (rope::Hold& h : p.line.holds) h.s = p.line.Len() - h.s;
    std::reverse(p.line.holds.begin(), p.line.holds.end());
    p.sleeves = Turned(std::move(p.sleeves), p.metres);
    return p;
}
bool Cuts(const Piece& p, int metre) { return metre >= ENDS && metre <= p.line.Len() - ENDS && metre <= p.metres - ENDS; }
Piece Cut(Piece* p, int metre) {
    Piece r;
    const double at = metre;
    r.line.n.assign(p->line.n.begin() + metre, p->line.n.end());
    r.line.most = r.line.Len();
    r.metres = p->metres - at;
    for (const double s : p->sleeves) if (s > at) r.sleeves.push_back(s - at);
    std::erase_if(p->sleeves, [&](double s) { return s >= at; });
    p->line.Release(); p->line.Cut(metre); p->line.most = metre; p->metres = at;
    std::erase_if(p->line.holds, [&](const rope::Hold& h) { return h.s > metre; });
    return r;
}
void Join(Piece* to, Piece more) {
    rope::Line& l = to->line;
    const int at = l.Len();
    l.n.insert(l.n.end(), more.line.n.begin() + 1, more.line.n.end());
    l.reel = false; l.most = l.Len();
    l.Drag(at, 1, -1);                                             // the other one comes over to the end
    const double was = to->metres;
    to->sleeves.push_back(was);
    for (const double s : more.sleeves) to->sleeves.push_back(was + s);
    to->metres = was + more.metres;
    to->sleeves = Good(to->sleeves, to->metres);
}
Piece Coil(const V& at, double metres, double turn) {
    Piece p;
    p.metres = metres;
    const int n = std::max(1, (int)std::ceil(metres));
    const double R = .8, x = at.x + std::sin(turn) * R, z = at.z + std::cos(turn) * R;
    double a = turn + 3.14159265358979, r = R;
    for (int i = 0; i <= n; i++) { p.line.n.push_back({ x + std::sin(a) * r, z + std::cos(a) * r }); a += .95 / r; r += .012; }
    p.line.most = n;
    return p;
}
double Missing(double d, double metres) { return std::max(0., d * 1.0005 - metres); }
bool Taut(double d, const Piece& a, const Piece& b, double along, double* metres, std::vector<double>* sleeves) {
    const double all = a.metres + b.metres, c = .00072 * .9;       // as wires::Held draws one tight: pull::SAG_HIGH * .9
    if (Missing(d, all) > 0) return false;
    *metres = std::min(all, d + 8. / 3 * c * c * d * d * d);
    const double lo = std::max(0., *metres - b.metres), hi = std::min(a.metres, *metres), at = std::clamp(along * *metres, lo, hi);
    sleeves->clear();
    for (const double s : a.sleeves) if (s < at) sleeves->push_back(s);
    sleeves->push_back(std::clamp(at, .01, *metres - .01));
    for (const double s : b.sleeves) if (s < *metres - at) sleeves->push_back(*metres - s);
    *sleeves = Good(*sleeves, *metres);
    return true;
}
V At(const std::vector<V>& line, double share, V* along) {
    double all = 0;
    for (size_t i = 0; i + 1 < line.size(); i++) all += rope::Far(line[i], line[i + 1]);
    double to = std::clamp(share, 0., 1.) * all;
    *along = { 0, 0, 1 };
    for (size_t i = 0; i + 1 < line.size(); i++) {
        const V &a = line[i], &b = line[i + 1];
        const double l = rope::Far(a, b);
        if (l > 1e-6 && (to <= l || i + 2 == line.size())) {
            const double k = std::min(1., to / l);
            *along = { (b.x - a.x) / l, (b.y - a.y) / l, (b.z - a.z) / l };
            return { a.x + (b.x - a.x) * k, a.y + (b.y - a.y) * k, a.z + (b.z - a.z) * k };
        }
        to -= l;
    }
    return line.empty() ? V{ 0, 0, 0 } : line.back();
}
}
