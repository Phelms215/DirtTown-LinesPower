#include "hold.h"
#include "inside.h"
#include <cmath>
#include <vector>

// The game's physics is Jolt, in doubles. A body is taken for the right one only when its place, its weight and its damping all fit. It
// then has no inverse mass, no inverse inertia and no gravity, so nothing can push or turn it. What it had is kept, and put back.
namespace game {
constexpr size_t MOTION = 0x58, NUMBERS = 12, HEAVY = 0x58 / 4, DAMP = 0x60 / 4, GRAVITY = 0x6C / 4;      // two speeds and the inverse inertia come first
struct Fixed { uintptr_t site, machine, body; uint64_t i; double at[3]; float was[NUMBERS], heavy, gravity; };
static std::vector<Fixed> fixed;

static const uintptr_t* Bodies(uintptr_t site, uint64_t* n) {
    const uintptr_t sys = At<uintptr_t>(At<uintptr_t>(site + B->physics + 0x28) + 0x38);
    *n = At<uint64_t>(sys + 0x10);
    return At<uintptr_t*>(sys + 0x20);
}
static float* Motion(uintptr_t body) { const uintptr_t m = At<uintptr_t>(body + MOTION); return m ? &At<float>(m) : nullptr; }
static void Fix(float* v) {
    for (size_t k = 0; k < NUMBERS; k++) v[k] = 0;
    v[HEAVY] = 0; v[GRAVITY] = 0;
}
static bool Find(uintptr_t site, const double at[3], float kg, float damp, Fixed* f) {
    __try {
        uint64_t n;
        const uintptr_t* list = Bodies(site, &n);
        if (n > 200000) return false;
        double best = 1.5;
        for (uint64_t i = 0; i < n; i++) {
            const uintptr_t b = list[i];
            if (!b || (b & 1)) continue;
            const double* p = &At<double>(b);
            const double d = std::sqrt((p[0] - at[0]) * (p[0] - at[0]) + (p[1] - at[1]) * (p[1] - at[1]) + (p[2] - at[2]) * (p[2] - at[2]));
            if (!(d < best)) continue;
            const float* v = Motion(b);
            if (!v || std::fabs(v[HEAVY] * kg - 1) > .01f || std::fabs(v[DAMP] - damp) > 1e-3f) continue;
            best = d;
            f->i = i; f->body = b;
            memcpy(f->at, p, sizeof f->at);
            memcpy(f->was, v, sizeof f->was);
            f->heavy = v[HEAVY]; f->gravity = v[GRAVITY];
        }
        if (best >= 1.5) return false;
        for (int k = 0; k < 6; k++) f->was[k] = 0;                 // let go again it does not fly off with a speed it once had
        Fix(Motion(f->body));
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
bool Held(uintptr_t m) { for (const Fixed& f : fixed) if (f.machine == m) return true; return false; }
bool Hold(uintptr_t site, uintptr_t m, const double at[3], float kg, float damp) {
    if (!B || !m || Held(m)) return B && m;
    Fixed f{};
    f.site = site; f.machine = m;
    if (!Find(site, at, kg, damp, &f)) return false;
    fixed.push_back(f);
    return true;
}
static bool Still(const Fixed& f) {                                // that body is there yet
    uint64_t n;
    const uintptr_t* list = Bodies(f.site, &n);
    return f.i < n && list[f.i] == f.body && Motion(f.body);
}
static void Release(const Fixed& f) {
    __try {
        if (!Still(f)) return;
        float* v = Motion(f.body);
        memcpy(v, f.was, sizeof f.was);
        v[HEAVY] = f.heavy; v[GRAVITY] = f.gravity > 0 ? f.gravity : 1;
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
}
void LetGo(uintptr_t m) {
    for (size_t k = 0; k < fixed.size(); k++) if (fixed[k].machine == m) {
        const Fixed f = fixed[k];
        fixed.erase(fixed.begin() + (ptrdiff_t)k);
        Release(f);
        return;
    }
}
static bool Keep(Fixed& f) {
    __try {
        if (!Still(f)) return false;
        float* v = Motion(f.body);
        if (v[HEAVY] == 0 && v[GRAVITY] == 0) return true;
        if (v[GRAVITY] != 0) f.gravity = v[GRAVITY];
        Fix(v);
        memcpy((void*)f.body, f.at, sizeof f.at);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
void KeepHeld(uintptr_t site) {
    if (!B) return;
    for (size_t k = fixed.size(); k-- > 0;) if (fixed[k].site != site || !Keep(fixed[k])) fixed.erase(fixed.begin() + (ptrdiff_t)k);
}
void ForgetHeld() { fixed.clear(); }
}
