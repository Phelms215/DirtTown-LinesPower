#include "pull.h"
#include <algorithm>
#include <cmath>
#include <sstream>

namespace pull {
using rope::Through;
template <class T> static const T* Of(const std::vector<T>& v, uint32_t id) {
    const auto i = std::find_if(v.begin(), v.end(), [&](const T& t) { return t.id == id; });
    return id && i != v.end() ? &*i : nullptr;
}
const Pole* World::PoleOf(uint32_t id) const { return Of(poles, id); }
const Reel* World::ReelOf(uint32_t id) const { return Of(reels, id); }
const Winch* World::WinchOf(uint32_t id) const { return Of(winches, id); }

static std::string Say(const char* f, double a, double b = 0, double c = 0, double d = 0) {
    char s[160];
    snprintf(s, sizeof s, f, a, b, c, d);
    return s;
}

// ---- by hand
void Job::Begin(uint32_t pole, const V& knot) {
    guide = {}; guide.most = GUIDE;
    guide.Start(pole, knot);
}
bool Job::Held() const {
    const auto hand = [](const rope::Hold& h) { return h.kind == rope::HAND; };
    return std::any_of(guide.holds.begin(), guide.holds.end(), hand) || std::any_of(wire.holds.begin(), wire.holds.end(), hand);
}
int Job::Rollers() const { return (int)std::count_if(guide.holds.begin(), guide.holds.end(), [](const rope::Hold& h) { return h.kind == rope::ROLLER; }); }
uint32_t Job::First() const {
    for (const rope::Hold& h : guide.holds) if (h.kind == rope::ROLLER) return h.id;
    return 0;
}
const char* Job::Grab(bool heavy, int metre, const V& hand) {
    if (stage != LAY) return "It is being drawn through";
    if (Held()) return "Somebody has it in the hands";
    good = hand;
    return (heavy ? wire : guide).Grab(metre, hand) ? nullptr : "It is too tight to lift here";
}
Grip Job::Hold(bool heavy, const V& goal) {
    const Grip g = Follow(heavy ? wire : guide, goal, &good);
    if (g == SLIPPED) LetGo();
    return g;
}
Grip Follow(rope::Line& l, const V& goal, V* good) {
    rope::Hold* h = l.Of(rope::HAND, 0);
    if (!h) return SLIPPED;
    const V was = h->at;
    const double d = rope::Far(goal, was), k = d > .3 ? .3 / d : 1;      // it comes along, it does not jump
    h->at = { was.x + (goal.x - was.x) * k, was.y + (goal.y - was.y) * k, was.z + (goal.z - was.z) * k };
    if (l.Settle()) { *good = goal; return HOLDS; }
    l.Of(rope::HAND, 0)->at = was;
    if (rope::Flat(goal, *good) <= 1.5 && std::fabs(goal.y - good->y) <= 2) return TIGHT;
    l.Release();
    return SLIPPED;
}
const char* Job::Lay(const Pole& p) {
    if (!p.ready) return "This pole has to stand firm and have its three insulators first";
    if (guide.Of(rope::ROLLER, p.id)) return "It lies in this roller already";
    return guide.Hang(p.id, p.roller) ? nullptr : "It is too tight to reach the roller";
}
const char* Job::PullOff(const Reel& r, const V& hand) {
    if (out) return "The wire is off its reel already";
    if (r.metres < 30) return "There is hardly any wire left on this reel";
    reel = r.id; out = true;
    wire = {};
    wire.most = (int)std::min(r.metres, (double)COUPLED);
    wire.reel = true;
    wire.n = { { r.mouth.x, r.mouth.z }, { r.mouth.x, r.mouth.z } };
    good = hand;
    if (wire.Grab(0, hand)) return nullptr;
    out = false; wire = {}; reel = 0;
    return "It does not come off the reel";
}
const char* Job::Couple(const Pole& p) {
    if (p.id != First()) return "It goes to the pole where the guide line has its first roller";
    if (!wire.Hang(p.id, p.roller)) return "There is not enough wire to reach";
    coupled = true;
    return nullptr;
}
const char* Job::Hook(const Winch& w) {
    rope::Hold* h = guide.Of(rope::HAND, 0);
    if (!h || guide.holds.back().kind != rope::HAND) return "Bring the other end: this is not past the last roller";
    const int s = h->s;
    LetGo();
    guide.Cut(s);
    winch = w.id;
    guide.reel = true;                                             // the winch has rope of its own on its drum, and lets that out
    guide.most = guide.Len() + 400;
    return nullptr;
}
const char* Job::Clamp(size_t i, bool* all) {
    *all = false;
    if (stage != SAG || i >= clamped.size()) return "There is nothing to clamp here";
    if (sag > SAG_HIGH) return "It hangs too low. The winch has to set the sag before it is clamped";
    if (sag < SAG_LOW) return "It is too tight. The winch has to set the sag before it is clamped";
    clamped[i] = 1;
    *all = std::count(clamped.begin(), clamped.end(), 0) == 0;
    return nullptr;
}
const char* Job::SetRight(size_t i) {
    if (stage != DRAW || run.stuck != (int)i) return "Nothing is stuck here";
    run.stuck = -1;
    run.front += Through::CATCH * 1.5;
    return nullptr;
}
std::vector<Strung> Job::Spans() const {
    std::vector<Strung> v;
    for (size_t i = 1; i < poles.size(); i++) v.push_back({ poles[i - 1], poles[i], run.len[i - 1], sag });
    return v;
}

// ---- by itself
const char* Job::Missing(const World& w) const {
    if (Rollers() < 2) return "Lay the line in a roller on each pole first";
    if (!coupled) return "Couple the power wire to it at the first pole first";
    if (wire.holds.empty() || wire.holds[0].id != First()) return "The wire is not at the first roller";
    if (Held()) return "Somebody has the line in the hands";
    const Reel* r = w.ReelOf(reel);
    if (!r) return "The wire trailer is gone";
    double need = 0;
    const rope::Hold* was = nullptr;
    for (const rope::Hold& h : guide.holds) if (h.kind == rope::ROLLER) {
        if (was) need += rope::Far(was->at, h.at) * 1.01;
        was = &h;
    }
    return r->metres < need ? "There is not enough wire on the trailer for this" : nullptr;
}
const char* Job::Drop(size_t i) {
    if (i >= poles.size()) return nullptr;
    const char* told = "A pole of the line is gone. There it lies on the ground";
    if (poles.size() > 2 && !(stage == DRAW && run.stuck == (int)i) && i > 0 && i + 1 < poles.size()) {      // the poles on both sides still hold it
        run.len[i - 1] += run.len[i];
        run.len.erase(run.len.begin() + (ptrdiff_t)i);
        run.at.erase(run.at.begin() + (ptrdiff_t)i);
        poles.erase(poles.begin() + (ptrdiff_t)i); clamped.erase(clamped.begin() + (ptrdiff_t)i);
        if (run.stuck > (int)i) run.stuck--;
        return told;
    }
    // otherwise the wire goes back to its trailer, and the guide line lies where it hung, over the poles that are left
    rope::Line l;
    std::vector<rope::Hold> holds;
    for (size_t k = 0; k < run.len.size(); k++) {
        const V &a = run.at[k], &b = run.at[k + 1];
        const int n = std::max(1, (int)std::ceil(run.len[k]));
        if (k < poles.size() && k != i) holds.push_back({ (int)l.n.size(), rope::ROLLER, poles[k], a });
        for (int m = 0; m < n; m++) l.n.push_back({ a.x + (b.x - a.x) * m / n, a.z + (b.z - a.z) * m / n });
    }
    l.n.push_back({ run.at.back().x, run.at.back().z });
    l.holds = holds; l.reel = winch != 0; l.most = l.Len() + 400;
    guide = l;
    stage = LAY; out = coupled = false; wire = {}; reel = 0; run = {}; poles.clear(); clamped.clear();
    sag = Through::RUN; speed = 0; paid = 0;
    return told;
}
const char* Job::Tick(const World& w, double dt) {
    const char* told = nullptr;
    // what is not there any more. A line drops, but none of it is lost
    if (stage == LAY) {
        for (size_t i = guide.holds.size(); i-- > 0;) {
            const rope::Hold h = guide.holds[i];
            if (h.kind == rope::HAND || w.PoleOf(h.id)) continue;
            if (coupled && h.kind == rope::ROLLER && h.id == First()) { coupled = false; std::erase_if(wire.holds, [&](const rope::Hold& k) { return k.kind == rope::ROLLER; }); }
            guide.holds.erase(guide.holds.begin() + (ptrdiff_t)i);
            told = "A pole is gone. The guide line lies on the ground there";
        }
        if (out) {
            if (const Reel* r = w.ReelOf(reel)) wire.n.back() = { r->mouth.x, r->mouth.z };
            else { out = coupled = false; wire = {}; reel = 0; told = "The wire trailer is gone, and the wire's end with it"; }
        }
    } else for (size_t i = 0; i < poles.size(); i++) if (!w.PoleOf(poles[i])) {
        told = Drop(i);
        break;
    }
    says.clear(); hint.clear();
    if (!winch) return told;
    const Winch* k = w.WinchOf(winch);
    if (!k) {
        winch = 0; speed = 0;
        if (stage == LAY) guide.reel = false;
        return "The winch is gone. The line lies where it was";
    }
    if (stage == LAY) guide.n.back() = { k->tip.x, k->tip.z }; else run.at.back() = k->tip;

    // it takes some seconds to get going, and stops sooner
    const double want = k->steady ? k->lever * FULL : 0;
    speed += std::clamp(want - speed, -1.2 * dt, want != 0 && speed * want >= 0 ? .48 * dt : 1.2 * dt);
    if (std::fabs(speed) < .004 && want == 0) speed = 0;

    if (stage == LAY) {
        guide.Settle();
        const char* no = Missing(w);
        says = no ? no : "Ready to draw";
        if (k->lever <= 0 || no) { if (no) speed = 0; return told; }
        std::vector<V> at;
        std::vector<double> len;
        int was = 0;
        poles.clear();
        for (const rope::Hold& h : guide.holds) if (h.kind == rope::ROLLER) {
            if (!at.empty()) len.push_back(h.s - was);
            at.push_back(h.at); poles.push_back(h.id); was = h.s;
        }
        len.push_back(guide.Len() - was);
        at.push_back(k->tip);
        run.Begin(at, len);
        clamped.assign(poles.size(), 0);
        stage = DRAW; paid = 0; sag = Through::RUN;
        return told;
    }
    const size_t last = run.len.size() - 1;
    run.len[last] = std::max(run.len[last], Through::Tight(run.at[last], run.at[last + 1], Through::RUN));
    if (stage == DRAW) {
        const double was = run.front;
        const Reel* r = w.ReelOf(reel);
        if (speed < 0) speed = 0;
        if (!r) { speed = 0; says = "The wire trailer is gone"; hint = "Bring it back: the wire is still on its reel"; return told; }
        const int did = speed > 0 ? run.Draw(speed * dt, dt) : 0;
        paid += run.front - was;
        if (did == 3) { speed = 0; told = "Too fast: the coupling jumped out of a roller"; }
        if (run.There() && run.Slack() < 1e-6) { stage = SAG; sag = Through::RUN; speed = 0; says = "The wire is through"; return "The wire is through. Now set its sag"; }
        size_t next = 1;
        while (next < run.Poles() - 1 && run.To(next) - Through::CATCH <= run.front) next++;
        const double to = run.To(next) - run.front;
        if (run.stuck >= 0) { says = Say("The coupling is stuck at pole %.0f", run.stuck + 1); hint = "Somebody has to go up there and set it right"; }
        else if (run.Slack() > .5) says = Say("%.0f m of slack to take in, %.1f m/s", run.Slack(), speed);
        else {
            says = Say("Pole %.0f of %.0f in %.0f m", (double)next + 1, (double)run.Poles(), std::max(0., to)) + Say(", %.1f m/s, %.1f kN", speed, run.Pull(speed));
            hint = to < 8 && speed > Through::FAST * .9 ? Say("SLOW DOWN: under %.1f m/s over a roller", Through::FAST) : Say("Over a roller no faster than %.1f m/s", Through::FAST);
        }
        return told;
    }
    // the sag: the winch takes wire in or lets it out, the same share in every span
    const bool held = std::count(clamped.begin(), clamped.end(), 1) > 0;
    double longest = 0, more = 0;
    for (size_t i = 0; i < last; i++) {
        const double d = rope::Flat(run.at[i], run.at[i + 1]);
        longest = std::max(longest, d);
        more += 16. / 3 * d * d * d * sag;
    }
    if (held) speed = 0;
    else if (speed != 0) {
        const double was = sag;
        // in a short span millimetres of wire are all there is between too tight and too low: so near the right sag it takes some seconds to pass it
        const double wide = SAG_HIGH - SAG_LOW, off = std::max(0., std::fabs(sag - (SAG_LOW + SAG_HIGH) / 2) - wide / 2);
        const double by_wire = std::min(std::fabs(speed), .045) / std::max(more, 1.), by_eye = std::min(std::fabs(speed) / .3, 1.) * (wide / 3 + .5 * off);
        sag = std::clamp(sag - std::copysign(std::min(by_wire, by_eye), speed) * dt, SAG_LEAST, SAG_MOST);
        if (sag <= SAG_LEAST && was > sag) told = "It will not go any tighter";
    }
    for (size_t i = 0; i < last; i++) run.len[i] = Through::Tight(run.at[i], run.at[i + 1], sag);
    const double q = longest * longest;
    says = Say("Sag %.2f m", sag * q) + (sag > SAG_HIGH ? ": too low" : sag < SAG_LOW ? ": too tight" : ": right");
    hint = held ? "It is being clamped: the winch holds" : Say("Between %.2f and %.2f m on the longest span. Then clamp it on every pole", SAG_LOW * q, SAG_HIGH * q);
    return told;
}

// ---- kept with the save: one line of text for each part
std::string Job::Save() const {
    std::ostringstream o;
    o.precision(8);
    o << "job " << id << ' ' << stage << ' ' << out << ' ' << coupled << ' ' << reel << ' ' << winch << ' ' << sag << ' ' << paid << ' ' << run.front << ' ' << run.stuck << ' ' << poles.size() << '\n';
    for (size_t i = 0; i < poles.size(); i++) o << poles[i] << ' ' << (int)clamped[i] << ' ' << run.at[i].x << ' ' << run.at[i].y << ' ' << run.at[i].z << ' ' << run.len[i] << '\n';
    if (!poles.empty()) o << run.at.back().x << ' ' << run.at.back().y << ' ' << run.at.back().z << '\n';
    rope::Line g = guide, w = wire;                                // what somebody holds is put down
    g.Release(); w.Release();
    o << (stage == LAY ? g.Save() : "-") << '\n' << (out ? w.Save() : "-") << '\n';
    return o.str();
}
bool Job::Load(const std::string& text) {
    std::istringstream in(text);
    Job j;
    std::string word, line;
    int st = 0;
    size_t n = 0;
    if (!(in >> word >> j.id >> st >> j.out >> j.coupled >> j.reel >> j.winch >> j.sag >> j.paid >> j.run.front >> j.run.stuck >> n) || word != "job" || st < 0 || st > SAG || n > 500) return false;
    j.stage = (Stage)st;
    if ((j.stage == LAY) != (n == 0) || n == 1) return false;
    for (size_t i = 0; i < n; i++) {
        uint32_t p; int c; V v; double l;
        if (!(in >> p >> c >> v.x >> v.y >> v.z >> l) || !(l > 0)) return false;
        j.poles.push_back(p); j.clamped.push_back((char)(c != 0)); j.run.at.push_back(v); j.run.len.push_back(l);
    }
    if (V v; n) { if (!(in >> v.x >> v.y >> v.z)) return false; j.run.at.push_back(v); }
    if (j.run.stuck >= (int)n || !std::isfinite(j.sag + j.paid + j.run.front)) return false;
    std::getline(in, line);
    std::getline(in, line);
    if (j.stage == LAY && !j.guide.Load(line)) return false;
    std::getline(in, line);
    if (j.out && !j.wire.Load(line)) return false;
    *this = j;
    return true;
}
}
