#include "host.h"
#include "base/file.h"
#include "company.h"
#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstring>
#include <windows.h>

namespace host {
const char* const MOD = "lines_power";
const MLApi* ml = nullptr;
const HandToolsApi* hands = nullptr;
const PlannerApi* planner = nullptr;
std::string folder;
uintptr_t site = 0;
unsigned ticks = 0;
double me[3] = {}, ahead[2] = { 0, 1 };
float look = 0, yaw = 0;
bool foot = false, work_pressed = false, work_held = false, smooth_pressed = false, smooth_held = false;
int carried = -1;

struct GameLand : base::Land {
    bool Get(double x, double z, base::Layer out[4], float* base_) override {
        game::Layer l[4];
        if (!game::Cell(site, x, z, l, base_)) return false;
        for (int i = 0; i < 4; i++) out[i] = { l[i].material, l[i].extra, l[i].thick };
        return true;
    }
    bool Set(double x, double z, const base::Layer in[4]) override {
        game::Layer l[4];
        for (int i = 0; i < 4; i++) l[i] = { in[i].material, in[i].extra, in[i].thick };
        return game::SetCell(site, x, z, l);
    }
};
static GameLand game_land;
base::Land& land = game_land;

// ---- the figures
static base::Figures figures;
static void ReadFigures() {
    std::string text, why;
    const std::string file = folder + "lines_power_models/figures.toml";
    if (!base::ReadFile(file, &text) || !base::ReadFigures(text, &figures, &why)) ml->Log(MOD, "lines_power_models/figures.toml could not be read. Unpack the mod again. %s", why.c_str());
}
const Point& At(const char* what, const char* name) { return figures.At(what, name); }
const std::vector<Point>& Row(const char* what, const char* name) { static const std::vector<Point> none; const auto i = figures.rows.find(std::string(what) + "." + name); return i == figures.rows.end() ? none : i->second; }
double Number(const char* what, const char* name, double otherwise) { return figures.Number(what, name, otherwise); }
bool World(uintptr_t m, const Point& p, double out[3], machine::Part* part) {
    machine::Part b;
    if (p.body.empty() || !machine::Body(m, p.body.c_str(), &b)) return false;
    machine::Place(b, p.at, out);
    if (part) *part = b;
    return true;
}

bool Join() {
    hands = HandToolsBind();
    planner = PlannerBind();
    ReadFigures();
    return hands != nullptr;
}
bool window = false, slow_pressed = false, stow_pressed = false, unhook_pressed = false;
void Look() {
    static bool worked = false, turned = false;
    ml->PlayerPos(site, me);
    float heading, turn;
    foot = game::Look(site, &heading, &turn, &look);
    if (foot) { yaw = (float)std::remainder(-turn - base::PI, 2 * base::PI); ahead[0] = std::sin(yaw); ahead[1] = std::cos(yaw); }
    carried = foot ? game::Carried(site) : -1;
    work_held = ml->KeyHeld("dirttown_hand_tools", "work") != 0;
    smooth_held = ml->KeyHeld("dirttown_hand_tools", "smooth") != 0;
    work_pressed = work_held && !worked;
    smooth_pressed = smooth_held && !turned;
    worked = work_held; turned = smooth_held;
    slow_pressed = ml->KeyPressed(MOD, "slow and careful") != 0;      // asked always, or one pressed long ago counts when one climbs into a bucket
    stow_pressed = ml->KeyPressed(MOD, "stow everything") != 0;
    unhook_pressed = ml->KeyPressed(MOD, "open the hook") != 0;
    window = (planner && planner->IsOpen()) || company::WindowOpen();
    if (window || !foot) slow_pressed = stow_pressed = unhook_pressed = false;
    if (window || !foot) work_pressed = work_held = smooth_pressed = smooth_held = false;
}

std::string Says(const char* format, ...) {
    char s[256];
    va_list a;
    va_start(a, format);
    vsnprintf(s, sizeof s, format, a);
    va_end(a);
    return s;
}
std::string Key(const char* name) { char s[24] = ""; ml->KeyName(MOD, name, s, sizeof s); return s; }
void Card(const char* title, const std::string& state, const char* work, const char* smooth, const char* hint) { hands->Card(title, state.c_str(), work, smooth, hint); }
void SayNear(const double at[3], const std::string& what, double within) { if (std::hypot(at[0] - me[0], at[2] - me[2]) < within) ml->Toast(what.c_str()); }

int Model(const char* file) {
    const int m = game::LoadModel(site, (folder + "lines_power_models/" + file).c_str());
    if (m < 0) ml->Log(MOD, "the model %s did not load", file);
    return m;
}
Pose Upright(double x, double y, double z, double turn) {
    const float s = (float)std::sin(turn), c = (float)std::cos(turn);
    Pose p{};
    p.x[0] = c; p.x[2] = -s; p.y[1] = 1; p.z[0] = s; p.z[2] = c;
    p.at[0] = x; p.at[1] = y; p.at[2] = p.at[3] = z;
    return p;
}
void DrawBar(int model, const double a[3], const double b[3], double wide) {
    const double dx = b[0] - a[0], dy = b[1] - a[1], dz = b[2] - a[2], flat = std::hypot(dx, dz), l = std::hypot(flat, dy);
    if (l < .001 || model < 0) return;
    const double fx = flat > 1e-6 ? dx / flat : 0, fz = flat > 1e-6 ? dz / flat : 1;
    Pose p{};
    p.x[0] = (float)(fz * wide); p.x[2] = (float)(-fx * wide);
    p.z[0] = (float)dx; p.z[1] = (float)dy; p.z[2] = (float)dz;
    p.y[0] = (float)(-dy * fx / l * wide); p.y[1] = (float)(flat / l * wide); p.y[2] = (float)(-dy * fz / l * wide);
    for (int i = 0; i < 3; i++) p.at[i] = (a[i] + b[i]) / 2;
    p.at[3] = p.at[2];
    game::Draw(site, model, p);
}
}
