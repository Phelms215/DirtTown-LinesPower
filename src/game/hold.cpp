#include "hold.h"
#include "inside.h"
#include <cmath>
#include <cstdio>
#include <vector>

// The game's physics is Jolt, in doubles. A body is taken for the right one only when its place, its weight and its damping all fit. It
// then has no inverse mass, no inverse inertia and no gravity, so nothing can push or turn it. What it had is kept, and put back.
namespace game {
constexpr size_t MOTION = 0x58, NUMBERS = 12, HEAVY = 0x58 / 4, DAMP = 0x60 / 4, GRAVITY = 0x6C / 4;      // two speeds and the inverse inertia come first
constexpr float PLAYER_KG = 270;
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
int NearBodies(uintptr_t site, const double at[3], double within, char* out, int n) {      // for finding faults
    int k = 0, len = 0;
    out[0] = 0;
    if (!B) return 0;
    __try {
        uint64_t count;
        const uintptr_t* list = Bodies(site, &count);
        for (uint64_t i = 0; i < count && len < n - 260; i++) {
            const uintptr_t b = list[i];
            if (!b || (b & 1)) continue;
            const double* p = &At<double>(b);
            const double d = std::sqrt((p[0] - at[0]) * (p[0] - at[0]) + (p[1] - at[1]) * (p[1] - at[1]) + (p[2] - at[2]) * (p[2] - at[2]));
            if (!(d < within)) continue;
            const float* v = Motion(b);
            if (!v) continue;
            len += sprintf_s(out + len, (size_t)(n - len), "[%llu %.2f %.2f %.2f kg %.1f lin %.3f ang %.3f v %.2f %.2f %.2f] ", (unsigned long long)i, p[0], p[1], p[2], v[HEAVY] > 0 ? 1 / v[HEAVY] : 0, v[0x5C / 4], v[DAMP], v[0], v[1], v[2]);
            k++;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
    return k;
}
// On foot the player is one body too, its middle a little over chest height.
static uintptr_t Player(uintptr_t site, const double me[3]) {
    static uintptr_t was_site = 0, was = 0;
    static uint64_t was_i = 0;
    const auto fits = [&](uintptr_t b) {
        const double* p = &At<double>(b);
        const float* v = Motion(b);
        return v && std::fabs(v[HEAVY] * PLAYER_KG - 1) < .01f && std::fabs(p[0] - me[0]) < .35 && std::fabs(p[2] - me[2]) < .35 && std::fabs(p[1] - me[1] - .1) < .4;
    };
    uint64_t n;
    const uintptr_t* list = Bodies(site, &n);
    if (n > 200000) return 0;
    if (was && was_site == site && was_i < n && list[was_i] == was && fits(was)) return was;
    for (uint64_t i = 0; i < n; i++) if (list[i] && !(list[i] & 1) && fits(list[i])) { was_site = site; was = list[i]; was_i = i; return was; }
    return 0;
}
bool MovePlayer(uintptr_t site, const double me[3], const double by[3], const double* speed) {
    if (!B) return false;
    __try {
        const uintptr_t b = Player(site, me);
        if (!b) return false;
        double* p = &At<double>(b);
        float* v = Motion(b);
        for (int k = 0; k < 3; k++) p[k] += by[k];
        if (speed) for (int k = 0; k < 3; k++) v[k] = (float)speed[k];
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
}
