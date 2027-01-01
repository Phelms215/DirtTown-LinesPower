// Cutting wire that lies on the ground and joining ends: nothing is lost, nothing is gained, a tie stays a tie
#include "../src/line/splice.h"
#include "check.h"
#include <string>
using namespace splice;
using rope::V;
static double Flat0(double, double) { return 0; }
static bool Is(double a, double b, double by = 1e-6) { return std::fabs(a - b) < by; }
static double Most(const rope::Line& l) { double m = 0; for (size_t i = 1; i < l.n.size(); i++) m = std::max(m, std::hypot(l.n[i].x - l.n[i - 1].x, l.n[i].z - l.n[i - 1].z)); return m; }
// From x = 0 along x, tied 9 m up when it is
static Piece Down(double metres, bool tied, double z = 0) {
    Piece p; p.metres = metres; const int n = (int)std::ceil(metres); for (int i = 0; i <= n; i++) p.line.n.push_back({ i * .9, z }); p.line.most = n;
    if (tied) p.line.holds = { { 0, rope::TIED, 7, { 0, 9, z } } }; return p;
}
int main() {
    { Piece p = Down(41.5, true); p.sleeves = { 10, 30 }; Check("not at its ends", !Cuts(p, 0) && !Cuts(p, 1) && Cuts(p, 2) && Cuts(p, 39) && !Cuts(p, 41) && !Cuts(p, 42));
      const V there{ p.line.n[20].x, 0, 0 }; Piece r = Cut(&p, 20);
      Check("both make what it was", Is(p.metres + r.metres, 41.5) && p.line.Len() == 20 && r.line.Len() == 22); Check("one is tied, one is free", p.Tied() && !r.Tied() && r.line.holds.empty());
      Check("each has its sleeve", p.sleeves.size() == 1 && Is(p.sleeves[0], 10) && r.sleeves.size() == 1 && Is(r.sleeves[0], 10)); Check("both ends lie there", Is(p.line.End().x, there.x) && Is(r.line.n[0].x, there.x));
      Piece q = p; Join(&q, r); Check("joined it is as long", Is(q.metres, 41.5) && q.line.Len() == 42 && q.Tied()); Check("three sleeves", q.sleeves.size() == 3 && Is(q.sleeves[0], 10) && Is(q.sleeves[1], 20) && Is(q.sleeves[2], 30));
      Check("nobody pulled at it", Most(q.line) <= 1.0001 && q.line.Shape(Flat0).size() == 43); rope::Line l; Check("it can be kept", l.Load(q.line.Save()) && l.Len() == 42);
      // cut out a piece in the middle
      Piece mid = Cut(&q, 12), far_ = Cut(&mid, 6); Check("three pieces", Is(q.metres, 12) && Is(mid.metres, 6) && Is(far_.metres, 23.5)); Join(&q, far_); Check("without the middle", Is(q.metres, 35.5) && Most(q.line) <= 1.0001 && Is(q.line.n[0].x, 0)); }
    { Piece f = Down(10.4, false); f.sleeves = { 3 }; Piece b = Back(f); Check("from its other end", Is(b.line.n[0].x, f.line.End().x) && Is(b.sleeves[0], 7.4) && Is(Back(b).sleeves[0], 3)); }
    { Piece a = Down(20, true), b = Down(9, false, 3.5); const double end = a.line.End().x; Join(&a, b); Check("the free one comes over", Is(a.line.n[20].x, end) && Is(a.line.n[0].x, 0) && Most(a.line) <= 1.0001 && Is(a.metres, 29)); }
    for (double turn : { 0., 1., 2.5, -2. }) { const Piece c = Coil({ 5, 0, 6 }, 30, turn); Check("a coil", c.line.Len() == 30 && Is(c.line.n[0].x, 5, 1e-3) && Is(c.line.n[0].z, 6, 1e-3) && Most(c.line) <= 1); double out = 0; for (const auto& n : c.line.n) out = std::max(out, std::hypot(n.x - 5, n.z - 6)); Check("it lies close by", out < 2.3);
        Piece a = Down(20, true); Join(&a, c); Check("30 m more", Is(a.metres, 50) && a.line.Len() == 50); Check("its end can be picked up", a.line.Grab(a.line.Len(), a.line.End()));
        bool ok = true; for (int i = 0; i < 400; i++) { a.line.Of(rope::HAND, 0)->at = { 18 + i * .05, .5, 0 }; ok = ok && a.line.Settle(); } Check("and walked on", ok && Most(a.line) <= 1.61); }
    { double m = 0; std::vector<double> s; Piece a = Down(25, true), b = Down(22, true); a.sleeves = { 4, 24.9 }; b.sleeves = { 5 };
      Check("too short together", !Taut(47.1, a, b, .5, &m, &s) && Missing(47.1, 47) > .1); Check("long enough", Taut(40, a, b, .5, &m, &s)); Check("drawn tight", m > 40 && m < 40.2);
      Check("its sleeves", s.size() == 3 && Is(s[0], 4) && Is(s[1], m / 2) && Is(s[2], m - 5)); Check("the splice is where both reach", Taut(46, a, b, .1, &m, &s) && std::any_of(s.begin(), s.end(), [&](double k) { return Is(k, m - 22); })); Check("just long enough", Taut(46.9, a, b, .5, &m, &s) && m <= 47); }
    { Check("cut off at its end", Trim({ 5, 28 }, 30, 25, false) == std::vector<double>{ 5 }); Check("cut off at its start", Trim({ 4, 28 }, 30, 25, true) == std::vector<double>{ 23 }); Check("bad numbers are left out", Good({ 12, NAN, -3, 4, 99 }, 20) == (std::vector<double>{ 4, 12 })); Check("not without end", Good(std::vector<double>(500, 3), 20).size() == MOST); }
    { V d; const V p = At({ { 0, 0, 0 }, { 0, 0, 4 }, { 4, 0, 4 } }, .75, &d); Check("so far along", Is(p.x, 2) && Is(p.z, 4) && Is(d.x, 1)); Check("its end", Is(At({ { 0, 0, 0 }, { 0, 0, 4 } }, 1, &d).z, 4)); Check("of nothing", Is(At({}, .5, &d).x, 0) && Is(At({ { 1, 1, 1 }, { 1, 1, 1 } }, .5, &d).x, 1)); }
    return Done();
}
