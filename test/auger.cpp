#include "../src/line/auger.h"
#include "../src/line/pole.h"
#include "check.h"
#include <map>
#define CHECK(x) Check(#x, x)
struct Field : base::Land {
    struct C { float base; base::Layer in[4]; };
    std::map<base::Key, C> cells;
    int rock_at = 100;                                             // how deep down there is rock, in cm
    C& Of(base::At a) {
        auto [i, made] = cells.try_emplace(base::KeyOf(a));
        if (made) i->second = { 90, { { 3, 0, 10 - (float)rock_at / 100 }, { 1, 0, (float)rock_at / 100 - .1f }, { 2, 0, .1f }, {} } };      // rock, dirt, topsoil
        return i->second;
    }
    bool Get(double x, double z, base::Layer out[4], float* b) override { if (std::fabs(x) > 50) return false; const C& c = Of(Cell(x, z)); std::copy(c.in, c.in + 4, out); *b = c.base; return true; }
    bool Set(double x, double z, const base::Layer in[4]) override { std::copy(in, in + 4, Of(Cell(x, z)).in); return true; }
    double All() const { double v = 0; for (const auto& [k, c] : cells) for (const auto& l : c.in) v += l.thick; return v / 16; }
};
int main() {
    Field f; f.rock_at = 400;
    for (int i = -20; i < 20; i++) for (int k = -20; k < 20; k++) f.Of({ i, k });
    const double all = f.All();
    auger::Hole h; h.x = .1; h.z = -.05; h.level = auger::Level(f, h.x, h.z);
    CHECK(std::fabs(h.level - 100) < 1e-4);
    double tip = 100;
    for (int i = 0; i < 400; i++) { tip = std::max(98.2, tip - .01); auger::Cut(f, h, tip, { 3 }, .05); auger::Throw(f, h, .02); }
    while (h.carries > 1e-9 && auger::Throw(f, h, .02) > 0) {}
    CHECK(std::fabs(base::High(f, f.Cell(h.x, h.z)) - 98.2) < .01);
    CHECK(std::fabs(f.All() - all) < 1e-3);                        // what came out lies beside it, all of it
    CHECK(std::fabs(auger::Level(f, h.x, h.z) - 100) < .02);       // and does not count as the ground
    const pole::Ground g = [&](double x, double z) { return base::High(f, f.Cell(x, z)); };
    const pole::Lie stands{ { h.x, 98.2, h.z }, { 0, 1, 0 }, 0 };
    CHECK(pole::Is(pole::At(stands, g)) == pole::OPEN);
    double moved = 0, m;
    int goes = 0;
    while ((m = auger::Back(f, h, .02)) > 1e-6 && goes++ < 2000) moved += m;
    printf("     %.2f m3 back in %d goes, now %.2f\n", moved, goes, base::High(f, f.Cell(h.x, h.z)));
    CHECK(pole::Is(pole::At(stands, g)) == pole::READY && std::fabs(f.All() - all) < 1e-3);
    {   // round a pole: nothing under it, nothing where it is, and it still counts as filled in. Also when it leans
        for (const double lean : { 0., .05, .12 }) {
            Field q; q.rock_at = 400;
            for (int i = -20; i < 20; i++) for (int k = -20; k < 20; k++) q.Of({ i, k });
            auger::Hole k; k.level = 100;
            for (double t = 100; t > 98; t -= .01) { auger::Cut(q, k, t, { 3 }, .05); auger::Throw(q, k, .02); }
            while (k.carries > 1e-9 && auger::Throw(q, k, .02) > 0) {}
            const auger::Shaft s{ { .05, 98.01, 0 }, { std::sin(lean), std::cos(lean), 0 } };
            int left = 2000;
            while (auger::Back(q, k, .02, &s) > 1e-6 && --left) {}
            const pole::Ground high = [&](double x, double z) { return base::High(q, q.Cell(x, z)); };
            const pole::Look l = pole::At({ { .05, 98.01, 0 }, { s.up[0], s.up[1], 0 }, 0 }, high);
            CHECK(left && std::fabs(base::High(q, q.Cell(.05, 0)) - 98) < .02 && l.open < .13);
            if (l.open >= .13) printf("open %.2f fill %.2f lean %.2f\n", l.open, l.fill, lean);
        }
    }
    {   // rock stops it, and it says which
        Field r; r.rock_at = 60;
        auger::Hole k; k.level = auger::Level(r, 0, 0);
        auger::Hole off; off.x = 500;
        auger::Bite b;
        for (double t = 100; t > 98; t -= .01) b = auger::Cut(r, k, t, { 3 }, .05);
        CHECK(b.hard == 3 && b.m3 == 0 && std::fabs(base::High(r, { 0, 0 }) - 99.4) < .01);
        CHECK(std::isnan(auger::Level(r, 500, 0)) && auger::Cut(r, off, 0, {}, 1).m3 == 0);
    }
    return Done();
}
